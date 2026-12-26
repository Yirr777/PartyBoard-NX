// Update check: once per launch, on a background thread, asks GitHub for the newest release of
// the Switch port and shows a notice when it is newer than this build (MP4_SWITCH_VERSION).
// HTTPS goes through the console's own ssl service, which carries the system's root
// certificates, so nothing extra is linked. Off with - menu > Interface > Check for Updates.
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <switch.h>

#include "nx_platform.h"
#include "port/ui.h"

#define UPDATE_HOST "api.github.com"
#define UPDATE_PATH "/repos/Yirr777/PartyBoard-NX/releases/latest"

static char s_newVersion[32];
static volatile int s_updateState; // 0 nothing yet, 1 newer version in s_newVersion, 2 shown

// "v0.3.10" -> {0, 3, 10}; returns how many numbers were read.
static int parse_version(const char *text, int out[3])
{
    out[0] = out[1] = out[2] = 0;
    if (*text == 'v' || *text == 'V')
        text++;
    return sscanf(text, "%d.%d.%d", &out[0], &out[1], &out[2]);
}

static bool is_newer(const char *tag)
{
    int theirs[3], ours[3];
    if (parse_version(tag, theirs) < 2 || parse_version(MP4_SWITCH_VERSION, ours) < 2)
        return false;
    for (int i = 0; i < 3; i++)
    {
        if (theirs[i] != ours[i])
            return theirs[i] > ours[i];
    }
    return false;
}

// Reads the release's "tag_name" into tag. Returns false on any failure (no network, timeout, ...).
static bool fetch_latest_tag(char *tag, size_t tagSize)
{
    bool ok = false;
    struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM};
    struct addrinfo *addr = NULL;
    if (getaddrinfo(UPDATE_HOST, "443", &hints, &addr) != 0 || addr == NULL)
        return false;
    const int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        freeaddrinfo(addr);
        return false;
    }
    struct timeval timeout = {.tv_sec = 10};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
    const bool connected = connect(sock, addr->ai_addr, addr->ai_addrlen) == 0;
    freeaddrinfo(addr);
    if (!connected)
    {
        close(sock);
        return false;
    }

    SslContext context;
    SslConnection connection;
    if (R_FAILED(sslCreateContext(&context, SslVersion_Auto)))
    {
        close(sock);
        return false;
    }
    if (R_SUCCEEDED(sslContextCreateConnection(&context, &connection)))
    {
        // The ssl service takes the socket over.
        if (socketSslConnectionSetSocketDescriptor(&connection, sock) >= 0
            && R_SUCCEEDED(sslConnectionSetHostName(&connection, UPDATE_HOST, sizeof UPDATE_HOST))
            && R_SUCCEEDED(sslConnectionSetIoMode(&connection, SslIoMode_Blocking))
            && R_SUCCEEDED(sslConnectionDoHandshake(&connection, NULL, NULL, NULL, 0)))
        {
            static const char request[] = "GET " UPDATE_PATH " HTTP/1.1\r\n"
                                          "Host: " UPDATE_HOST "\r\n"
                                          "User-Agent: PartyBoard-NX\r\n"
                                          "Accept: application/vnd.github+json\r\n"
                                          "Connection: close\r\n\r\n";
            u32 written = 0;
            if (R_SUCCEEDED(sslConnectionWrite(&connection, request, sizeof request - 1, &written)))
            {
                // The tag is near the top of the release JSON: 16 KiB is plenty.
                static char response[16 * 1024];
                size_t total = 0;
                u32 got = 0;
                while (total < sizeof response - 1
                       && R_SUCCEEDED(sslConnectionRead(&connection, response + total, sizeof response - 1 - total, &got))
                       && got > 0)
                {
                    total += got;
                    response[total] = '\0';
                    if (strstr(response, "\"tag_name\"") != NULL && strstr(strstr(response, "\"tag_name\""), "\",") != NULL)
                        break;
                }
                response[total] = '\0';
                const char *key = strstr(response, "\"tag_name\"");
                if (strncmp(response, "HTTP/1.1 200", 12) == 0 && key != NULL)
                {
                    const char *start = strchr(key + 10, '"');
                    const char *end = start != NULL ? strchr(start + 1, '"') : NULL;
                    if (end != NULL && (size_t)(end - start - 1) < tagSize)
                    {
                        memcpy(tag, start + 1, (size_t)(end - start - 1));
                        tag[end - start - 1] = '\0';
                        ok = true;
                    }
                }
            }
        }
        sslConnectionClose(&connection);
    }
    else
        close(sock);
    sslContextClose(&context);
    return ok;
}

static void *update_thread(void *arg)
{
    (void)arg;
    // Sockets are only kept up when the log goes over the network (nx_init.c).
    const bool ownSockets = !mp4_switch_sockets_up();
    if (ownSockets && R_FAILED(socketInitializeDefault()))
        return NULL;
    if (R_SUCCEEDED(sslInitialize(1)))
    {
        char tag[sizeof s_newVersion];
        if (fetch_latest_tag(tag, sizeof tag))
        {
            fprintf(stderr, "[nx] update check: newest release %s, this build %s\n", tag, MP4_SWITCH_VERSION);
            if (is_newer(tag))
            {
                memcpy(s_newVersion, tag, sizeof tag);
                s_updateState = 1;
            }
        }
        else
            fprintf(stderr, "[nx] update check: no answer\n");
        sslExit();
    }
    if (ownSockets)
        socketExit();
    return NULL;
}

void mp4_switch_start_update_check(void)
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, update_thread, NULL) == 0)
        pthread_detach(thread);
}

// Called every frame from the main thread, which owns the UI.
void mp4_switch_update_notice(void)
{
    if (s_updateState != 1)
        return;
    s_updateState = 2;
    char content[160];
    snprintf(content, sizeof content, "Party Board %s is out: github.com/Yirr777/PartyBoard-NX/releases", s_newVersion);
    ui_push_toast("", "Update available", content, 8000);
}
