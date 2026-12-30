// Network for the port's own requests (update check, RetroAchievements): sockets and the console's
// ssl service, which carries the system's root certificates, shared by reference count so the
// network log (nx_init.c) and every user can come and go in any order.
#define _GNU_SOURCE // strcasestr
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

#include <switch.h>

#include "nx_platform.h"

static pthread_mutex_t s_netLock = PTHREAD_MUTEX_INITIALIZER;
static int s_netUsers;
static bool s_ownSockets;

int mp4_switch_net_acquire(void)
{
    int ok = 1;
    pthread_mutex_lock(&s_netLock);
    if (s_netUsers == 0)
    {
        // Sockets are already up when the log goes over the network.
        s_ownSockets = !mp4_switch_sockets_up();
        if (s_ownSockets && R_FAILED(socketInitializeDefault()))
            ok = 0;
        else if (R_FAILED(sslInitialize(3)))
        {
            if (s_ownSockets)
                socketExit();
            ok = 0;
        }
    }
    if (ok)
        s_netUsers++;
    pthread_mutex_unlock(&s_netLock);
    return ok;
}

void mp4_switch_net_release(void)
{
    pthread_mutex_lock(&s_netLock);
    if (s_netUsers > 0 && --s_netUsers == 0)
    {
        sslExit();
        if (s_ownSockets)
            socketExit();
    }
    pthread_mutex_unlock(&s_netLock);
}

static int connect_tcp(const char *host, int timeoutSeconds)
{
    struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM};
    struct addrinfo *addr = NULL;
    const int gai = getaddrinfo(host, "443", &hints, &addr);
    if (gai != 0 || addr == NULL)
    {
        fprintf(stderr, "[net] %s: getaddrinfo failed (%d)\n", host, gai);
        return -1;
    }
    const int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        fprintf(stderr, "[net] %s: socket failed (errno %d)\n", host, errno);
        freeaddrinfo(addr);
        return -1;
    }
    struct timeval timeout = {.tv_sec = timeoutSeconds};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
    const bool connected = connect(sock, addr->ai_addr, addr->ai_addrlen) == 0;
    freeaddrinfo(addr);
    if (!connected)
    {
        fprintf(stderr, "[net] %s: connect failed (errno %d)\n", host, errno);
        close(sock);
        return -1;
    }
    return sock;
}

static bool write_all(SslConnection *connection, const char *data, size_t length)
{
    while (length > 0)
    {
        u32 written = 0;
        if (R_FAILED(sslConnectionWrite(connection, data, (u32)length, &written)) || written == 0)
            return false;
        data += written;
        length -= written;
    }
    return true;
}

// HTTP/1.0, so the server answers with a plain body and closes the connection (no chunks).
int mp4_switch_https_request(const char *url, const char *postData, const char *contentType, const char *userAgent,
    char **outBody, size_t *outLength, int *outStatus)
{
    *outBody = NULL;
    *outLength = 0;
    *outStatus = 0;
    if (strncmp(url, "https://", 8) != 0)
        return 0;
    const char *hostStart = url + 8;
    const char *pathStart = strchr(hostStart, '/');
    char host[128];
    const size_t hostLength = pathStart != NULL ? (size_t)(pathStart - hostStart) : strlen(hostStart);
    if (hostLength == 0 || hostLength >= sizeof host)
        return 0;
    memcpy(host, hostStart, hostLength);
    host[hostLength] = '\0';
    const char *path = pathStart != NULL ? pathStart : "/";

    const int sock = connect_tcp(host, 15);
    if (sock < 0)
        return 0;

    int ok = 0;
    SslContext context;
    SslConnection connection;
    Result rc = sslCreateContext(&context, SslVersion_Auto);
    if (R_FAILED(rc))
    {
        fprintf(stderr, "[net] %s: sslCreateContext failed (0x%x)\n", host, rc);
        close(sock);
        return 0;
    }
    if (R_SUCCEEDED(rc = sslContextCreateConnection(&context, &connection)))
    {
        // The ssl service takes the socket over.
        // The ssl service hands back a socket descriptor of its own: it has to be closed with the
        // connection, or each request leaks a socket's buffers and, after about 40 requests, every
        // new socket fails with ENOBUFS (badges stopped at the 22nd).
        int step = 0;
        int sslFd = -1;
        if (++step && ((sslFd = socketSslConnectionSetSocketDescriptor(&connection, sock)) >= 0 || errno == ENOENT)
            && ++step && R_SUCCEEDED(rc = sslConnectionSetHostName(&connection, host, (u32)hostLength + 1))
            && ++step && R_SUCCEEDED(rc = sslConnectionSetIoMode(&connection, SslIoMode_Blocking))
            && ++step && R_SUCCEEDED(rc = sslConnectionDoHandshake(&connection, NULL, NULL, NULL, 0)) && ++step)
        {
            const size_t postLength = postData != NULL ? strlen(postData) : 0;
            char header[1024];
            int headerLength;
            if (postData != NULL)
                headerLength = snprintf(header, sizeof header,
                    "POST %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
                    "Connection: close\r\n\r\n",
                    path, host, userAgent, contentType != NULL ? contentType : "application/x-www-form-urlencoded",
                    postLength);
            else
                headerLength = snprintf(header, sizeof header,
                    "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: %s\r\nConnection: close\r\n\r\n", path, host,
                    userAgent);
            if (headerLength > 0 && (size_t)headerLength < sizeof header && write_all(&connection, header, (size_t)headerLength)
                && (postLength == 0 || write_all(&connection, postData, postLength)))
            {
                size_t capacity = 64 * 1024, total = 0;
                size_t expected = 0; // header + Content-Length, once the header has arrived
                char *response = malloc(capacity + 1);
                u32 got = 0;
                while (response != NULL)
                {
                    // Stop as soon as the whole body is here instead of waiting for the server to close
                    // the connection, and never block forever on a read: a stuck request used to stall
                    // every later download (badges stopped at the 22nd).
                    if (expected == 0)
                    {
                        response[total] = '\0';
                        const char *end = strstr(response, "\r\n\r\n");
                        if (end != NULL)
                        {
                            const char *field = strcasestr(response, "\r\nContent-Length:");
                            if (field != NULL && field < end)
                                expected = (size_t)(end + 4 - response) + strtoul(field + 17, NULL, 10);
                        }
                    }
                    if (expected != 0 && total >= expected)
                        break;
                    u32 events = 0;
                    if (R_FAILED(sslConnectionPoll(&connection, SslPollEvent_Read, &events, 15000)) || (events & SslPollEvent_Read) == 0)
                        break;
                    if (total == capacity)
                    {
                        if (capacity >= 16u * 1024 * 1024)
                            break;
                        char *bigger = realloc(response, capacity * 2 + 1);
                        if (bigger == NULL)
                            break;
                        response = bigger;
                        capacity *= 2;
                    }
                    if (R_FAILED(sslConnectionRead(&connection, response + total, (u32)(capacity - total), &got)) || got == 0)
                        break;
                    total += got;
                }
                if (response != NULL)
                {
                    response[total] = '\0';
                    char *bodyStart = strstr(response, "\r\n\r\n");
                    int status = 0;
                    if (bodyStart != NULL && sscanf(response, "HTTP/%*d.%*d %d", &status) == 1)
                    {
                        bodyStart += 4;
                        const size_t bodyLength = total - (size_t)(bodyStart - response);
                        memmove(response, bodyStart, bodyLength);
                        response[bodyLength] = '\0';
                        *outBody = response;
                        *outLength = bodyLength;
                        *outStatus = status;
                        response = NULL;
                        ok = 1;
                    }
                    free(response);
                }
            }
        }
        if (step < 5)
            fprintf(stderr, "[net] %s: ssl setup failed at step %d (0x%x, errno %d)\n", host, step, rc, errno);
        sslConnectionClose(&connection);
        if (sslFd >= 0)
            close(sslFd);
        // Our own socket too, if handing it over left it open.
        static bool s_reported;
        const bool stillOpen = sock != sslFd && fcntl(sock, F_GETFL) != -1;
        if (!s_reported)
        {
            fprintf(stderr, "[net] ssl socket handoff: returned fd %d, own socket %s\n", sslFd, stillOpen ? "still open, closed" : "already closed");
            s_reported = true;
        }
        if (stillOpen)
            close(sock);
    }
    else
    {
        fprintf(stderr, "[net] %s: sslContextCreateConnection failed (0x%x)\n", host, rc);
        close(sock);
    }
    sslContextClose(&context);
    return ok;
}
