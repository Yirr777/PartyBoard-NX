// The menu's text in the console's language: German, French, Spanish or Italian when the console
// uses one of them (the languages Mario Party 4 has), English otherwise. Texts are looked up by
// their English wording where the menu draws them (escape, Pane::add_rml, modals, toasts), so a
// text missing here simply stays in English.
#include "i18n.hpp"

#include <array>
#include <string>
#include <unordered_map>

#ifdef __SWITCH__
#include "nx_platform.h"
#endif

namespace partyboard::ui {
namespace {

struct Entry {
    const char *en;
    std::array<const char *, 4> tr; // German, French, Spanish, Italian
};

// clang-format off
const Entry kEntries[] = {
    // Tabs and sections
    {"Settings", {"Einstellungen", "Paramètres", "Ajustes", "Impostazioni"}},
    {"Quit", {"Beenden", "Quitter", "Salir", "Esci"}},
    {"Quit Party Board", {"Party Board beenden", "Quitter Party Board", "Salir de Party Board", "Esci da Party Board"}},
    {"Unsaved progress will be lost.", {"Nicht gespeicherter Fortschritt geht verloren.", "Toute progression non sauvegardée sera perdue.",
        "Se perderá el progreso no guardado.", "I progressi non salvati andranno persi."}},
    {"Cancel", {"Abbrechen", "Annuler", "Cancelar", "Annulla"}},
    {"Video", {"Video", "Vidéo", "Vídeo", "Video"}},
    {"Display", {"Anzeige", "Affichage", "Pantalla", "Schermo"}},
    {"Resolution", {"Auflösung", "Résolution", "Resolución", "Risoluzione"}},
    {"Input", {"Eingabe", "Commandes", "Controles", "Comandi"}},
    {"Controller", {"Controller", "Manette", "Mando", "Controller"}},
    {"Audio", {"Audio", "Audio", "Audio", "Audio"}},
    {"Volume", {"Lautstärke", "Volume", "Volumen", "Volume"}},
    {"Gameplay", {"Spiel", "Jeu", "Juego", "Gioco"}},
    {"Speedrunning", {"Speedrun", "Speedrun", "Speedrun", "Speedrun"}},
    {"Cheats", {"Cheats", "Codes de triche", "Trucos", "Trucchi"}},
    {"Minigames", {"Minispiele", "Mini-jeux", "Minijuegos", "Minigiochi"}},
    {"Boards", {"Spielbretter", "Plateaux", "Tableros", "Tabelloni"}},
    {"Achievements", {"Erfolge", "Succès", "Logros", "Obiettivi"}},
    {"Interface", {"Oberfläche", "Interface", "Interfaz", "Interfaccia"}},
    {"Startup", {"Start", "Démarrage", "Inicio", "Avvio"}},

    // Values
    {"On", {"An", "Activé", "Activado", "Attivato"}},
    {"Off", {"Aus", "Désactivé", "Desactivado", "Disattivato"}},
    {"Auto", {"Auto", "Auto", "Automático", "Automatico"}},
    {"Always", {"Immer", "Toujours", "Siempre", "Sempre"}},
    {"Docked Only", {"Nur TV-Modus", "Mode TV seulement", "Solo en modo TV", "Solo in modalità TV"}},
    {"Original 4:3", {"Original 4:3", "4:3 d'origine", "4:3 original", "4:3 originale"}},
    {"Stretch", {"Strecken", "Étirer", "Estirar", "Allunga"}},
    {"Zoom", {"Zoom", "Zoom", "Zoom", "Zoom"}},
    {"Top Left", {"Oben links", "En haut à gauche", "Arriba a la izquierda", "In alto a sinistra"}},
    {"Top Right", {"Oben rechts", "En haut à droite", "Arriba a la derecha", "In alto a destra"}},
    {"Bottom Left", {"Unten links", "En bas à gauche", "Abajo a la izquierda", "In basso a sinistra"}},
    {"Bottom Right", {"Unten rechts", "En bas à droite", "Abajo a la derecha", "In basso a destra"}},
    {"System", {"System", "Système", "Sistema", "Sistema"}},
    {"(none)", {"(keine)", "(aucune)", "(ninguna)", "(nessuna)"}},
    {"English", {"Englisch", "Anglais", "Inglés", "Inglese"}},
    {"German", {"Deutsch", "Allemand", "Alemán", "Tedesco"}},
    {"French", {"Französisch", "Français", "Francés", "Francese"}},
    {"Spanish", {"Spanisch", "Espagnol", "Español", "Spagnolo"}},
    {"Italian", {"Italienisch", "Italien", "Italiano", "Italiano"}},
    {"Reset to default", {"Auf Standard zurücksetzen", "Rétablir la valeur par défaut", "Restablecer valor predeterminado", "Ripristina predefinito"}},
    {"\xE2\x86\x90 Return", {"\xE2\x86\x90 Zurück", "\xE2\x86\x90 Retour", "\xE2\x86\x90 Volver", "\xE2\x86\x90 Indietro"}},
    {"Auto ({}×{})", {"Auto ({}×{})", "Auto ({}×{})", "Automático ({}×{})", "Automatico ({}×{})"}},
    {"Auto ({}×)", {"Auto ({}×)", "Auto ({}×)", "Automático ({}×)", "Automatico ({}×)"}},
    {"Auto (1080p)", {"Auto (1080p)", "Auto (1080p)", "Automático (1080p)", "Automatico (1080p)"}},
    {"System ({})", {"System ({})", "Système ({})", "Sistema ({})", "Sistema ({})"}},

    // Video
    {"Language", {"Sprache", "Langue", "Idioma", "Lingua"}},
    {"Disc Image", {"Disc-Image", "Image disque", "Imagen de disco", "Immagine disco"}},
    {"Graphics Backend", {"Grafik-Backend", "Moteur graphique", "Motor gráfico", "Motore grafico"}},
    {"Save File Type", {"Speicherdateityp", "Type de sauvegarde", "Tipo de guardado", "Tipo di salvataggio"}},
    {"Widescreen", {"Breitbild", "Écran large", "Panorámico", "Panoramico"}},
    {"Shows a wider view on 16:9 screens, with the HUD moved toward the edges. Turn it off for the original 4:3 picture with side bars.",
        {"Zeigt auf 16:9-Bildschirmen ein breiteres Bild, mit der Anzeige näher an den Rändern. Ausschalten für das originale 4:3-Bild mit seitlichen Balken.",
         "Affiche une vue plus large sur les écrans 16:9, avec l'interface déplacée vers les bords. Désactivez-le pour l'image 4:3 d'origine avec des bandes latérales.",
         "Muestra una vista más amplia en pantallas 16:9, con el HUD hacia los bordes. Desactívalo para la imagen 4:3 original con franjas a los lados.",
         "Mostra una visuale più ampia sugli schermi 16:9, con l'HUD spostato verso i bordi. Disattivalo per l'immagine 4:3 originale con bande laterali."}},
    {"Menus and Movies", {"Menüs und Videos", "Menus et vidéos", "Menús y vídeos", "Menu e filmati"}},
    {"How the game's full-screen 4:3 pictures, the menu backgrounds and the movies, show in widescreen. Auto: the movies and the menus they lead into (title screen, mode and file select, credits) keep their shape with side bars, so the two line up; every other menu fills the screen. Original 4:3: all with side bars. Stretch: the whole screen, a little wide. Zoom: the whole screen in their own shape, with the top and bottom cut off.",
        {"Wie die bildschirmfüllenden 4:3-Bilder des Spiels, die Menühintergründe und die Videos, im Breitbild erscheinen. Auto: Die Videos und die Menüs, zu denen sie führen (Titelbild, Modus- und Dateiauswahl, Abspann), behalten ihre Form mit seitlichen Balken, damit beides zusammenpasst; alle anderen Menüs füllen den Bildschirm. Original 4:3: alles mit seitlichen Balken. Strecken: der ganze Bildschirm, etwas breit. Zoom: der ganze Bildschirm in ihrer eigenen Form, oben und unten abgeschnitten.",
         "Comment les images 4:3 plein écran du jeu, les fonds de menu et les vidéos, s'affichent en écran large. Auto : les vidéos et les menus qui les suivent (écran titre, choix du mode et du fichier, générique) gardent leur forme avec des bandes latérales, pour qu'ils s'enchaînent ; les autres menus remplissent l'écran. 4:3 d'origine : tout avec des bandes latérales. Étirer : tout l'écran, un peu large. Zoom : tout l'écran dans leur forme, le haut et le bas coupés.",
         "Cómo se ven en panorámico las imágenes 4:3 a pantalla completa del juego, los fondos de los menús y los vídeos. Automático: los vídeos y los menús a los que llevan (pantalla de título, selección de modo y de archivo, créditos) mantienen su forma con franjas a los lados, para que coincidan; el resto de menús llena la pantalla. 4:3 original: todo con franjas a los lados. Estirar: toda la pantalla, algo ancho. Zoom: toda la pantalla con su forma, recortando arriba y abajo.",
         "Come appaiono in panoramico le immagini 4:3 a schermo intero del gioco, gli sfondi dei menu e i filmati. Auto: i filmati e i menu a cui portano (schermata del titolo, scelta della modalità e del file, titoli di coda) mantengono la loro forma con bande laterali, così combaciano; gli altri menu riempiono lo schermo. 4:3 originale: tutto con bande laterali. Allunga: tutto lo schermo, un po' largo. Zoom: tutto lo schermo nella loro forma, tagliando sopra e sotto."}},
    {"HD Textures", {"HD-Texturen", "Textures HD", "Texturas HD", "Texture HD"}},
    {"Uses the HD texture packs in the textures folder beside the game. They cost the console's GPU more, which in handheld mode can drop some menus below 60 fps. Docked Only: HD on the TV, the game's own textures in handheld mode.",
        {"Nutzt die HD-Texturpakete im Ordner textures neben dem Spiel. Sie fordern die GPU der Konsole stärker, was im Handheld-Modus manche Menüs unter 60 fps drücken kann. Nur TV-Modus: HD auf dem Fernseher, die Originaltexturen im Handheld-Modus.",
         "Utilise les packs de textures HD du dossier textures à côté du jeu. Ils sollicitent davantage le GPU de la console, ce qui peut faire passer certains menus sous 60 fps en mode portable. Mode TV seulement : HD sur la télé, les textures d'origine en mode portable.",
         "Usa los paquetes de texturas HD de la carpeta textures junto al juego. Exigen más a la GPU de la consola, y en modo portátil algunos menús pueden bajar de 60 fps. Solo en modo TV: HD en la tele y las texturas originales en modo portátil.",
         "Usa i pacchetti di texture HD nella cartella textures accanto al gioco. Richiedono di più alla GPU della console e in modalità portatile alcuni menu possono scendere sotto i 60 fps. Solo in modalità TV: HD sul televisore, le texture originali in modalità portatile."}},
    {"Show FPS Counter", {"FPS-Anzeige", "Afficher les FPS", "Mostrar FPS", "Mostra FPS"}},
    {"Internal Resolution (Handheld)", {"Interne Auflösung (Handheld)", "Résolution interne (portable)", "Resolución interna (portátil)", "Risoluzione interna (portatile)"}},
    {"Internal Resolution (Docked)", {"Interne Auflösung (TV)", "Résolution interne (TV)", "Resolución interna (TV)", "Risoluzione interna (TV)"}},
    {"Configure the resolution used for rendering the game. Higher values are more demanding on your graphics hardware.",
        {"Legt die Auflösung fest, in der das Spiel gerendert wird. Höhere Werte beanspruchen die Grafikhardware stärker.",
         "Règle la résolution de rendu du jeu. Des valeurs plus élevées sollicitent davantage le matériel graphique.",
         "Ajusta la resolución con la que se dibuja el juego. Los valores altos exigen más a la gráfica.",
         "Imposta la risoluzione con cui viene disegnato il gioco. Valori più alti richiedono di più all'hardware grafico."}},
    {"Faster GPU in Handheld", {"Schnellere GPU im Handheld-Modus", "GPU plus rapide en mode portable", "GPU más rápida en modo portátil", "GPU più veloce in modalità portatile"}},
    {"In handheld mode, run the GPU at 460.8 MHz, the fastest of the console's own handheld speeds (not an overclock). Smoother at higher resolutions, at some cost in battery.",
        {"Lässt die GPU im Handheld-Modus mit 460,8 MHz laufen, der schnellsten eigenen Handheld-Stufe der Konsole (kein Übertakten). Flüssiger bei höheren Auflösungen, kostet etwas Akku.",
         "En mode portable, fait tourner le GPU à 460,8 MHz, la plus rapide des vitesses portables de la console (pas d'overclocking). Plus fluide aux résolutions élevées, au prix d'un peu de batterie.",
         "En modo portátil, usa la GPU a 460,8 MHz, la velocidad portátil más alta de la propia consola (no es overclock). Más fluido a resoluciones altas, a cambio de algo de batería.",
         "In modalità portatile, fa funzionare la GPU a 460,8 MHz, la più alta velocità portatile della console (non è overclock). Più fluido alle risoluzioni alte, consumando un po' più di batteria."}},
    {"Video Capture", {"Videoaufnahme", "Capture vidéo", "Captura de vídeo", "Acquisizione video"}},
    {"Lets the Capture button record video (hold it). It keeps 96 MiB of memory; turning it off frees that memory. Takes effect the next time the game starts.",
        {"Erlaubt Videoaufnahmen mit der Aufnahmetaste (gedrückt halten). Belegt 96 MiB Speicher; Ausschalten gibt ihn frei. Wirkt beim nächsten Spielstart.",
         "Permet d'enregistrer des vidéos avec le bouton de capture (maintenu). Réserve 96 Mio de mémoire ; le désactiver la libère. Prend effet au prochain lancement.",
         "Permite grabar vídeo con el botón de captura (mantenlo pulsado). Reserva 96 MiB de memoria; desactivarlo la libera. Se aplica la próxima vez que inicies el juego.",
         "Permette di registrare video con il tasto di acquisizione (tienilo premuto). Riserva 96 MiB di memoria; disattivarlo la libera. Ha effetto al prossimo avvio del gioco."}},
    {"Shadow Resolution", {"Schattenauflösung", "Résolution des ombres", "Resolución de sombras", "Risoluzione delle ombre"}},
    {"Configure the shadow-map resolution. Higher values improve shadow quality but increase GPU and memory usage. Auto: the original size in handheld mode, 4× docked.",
        {"Legt die Auflösung der Schatten fest. Höhere Werte verbessern die Schatten, kosten aber mehr GPU-Leistung und Speicher. Auto: Originalgröße im Handheld-Modus, 4× im TV-Modus.",
         "Règle la résolution des ombres. Des valeurs plus élevées améliorent les ombres mais demandent plus de GPU et de mémoire. Auto : taille d'origine en mode portable, 4× en mode TV.",
         "Ajusta la resolución de las sombras. Los valores altos mejoran las sombras, pero usan más GPU y memoria. Automático: el tamaño original en modo portátil, 4× en modo TV.",
         "Imposta la risoluzione delle ombre. Valori più alti migliorano le ombre ma usano più GPU e memoria. Automatico: dimensione originale in modalità portatile, 4× in modalità TV."}},

    // Input
    {"Connect Controllers", {"Controller verbinden", "Connecter des manettes", "Conectar mandos", "Connetti controller"}},
    {"Open the Switch's controller screen to pair controllers or change their order.",
        {"Öffnet den Controller-Bildschirm der Switch, um Controller zu verbinden oder ihre Reihenfolge zu ändern.",
         "Ouvre l'écran des manettes de la Switch pour en associer ou changer leur ordre.",
         "Abre la pantalla de mandos de la Switch para emparejar mandos o cambiar su orden.",
         "Apre la schermata dei controller della Switch per associarli o cambiarne l'ordine."}},
    {"Rumble Strength", {"Vibrationsstärke", "Intensité des vibrations", "Intensidad de vibración", "Intensità della vibrazione"}},
    {"How strongly controllers rumble. A GameCube controller's motor is either on or off, so for it only Off makes a difference.",
        {"Wie stark die Controller vibrieren. Der Motor eines GameCube-Controllers ist nur an oder aus, daher macht bei ihm nur Aus einen Unterschied.",
         "Intensité des vibrations des manettes. Le moteur d'une manette GameCube est soit allumé, soit éteint : pour elle, seul Désactivé change quelque chose.",
         "Cuánto vibran los mandos. El motor del mando de GameCube solo se enciende o se apaga, así que en él solo influye Desactivado.",
         "Quanto vibrano i controller. Il motore del controller GameCube è solo acceso o spento, quindi per lui conta solo Disattivato."}},
    {"Configure Controller", {"Controller einrichten", "Configurer la manette", "Configurar mando", "Configura controller"}},
    {"Open controller binding configuration.", {"Öffnet die Tastenbelegung.", "Ouvre la configuration des touches.", "Abre la configuración de botones.", "Apre la configurazione dei tasti."}},
    {"None", {"Keiner", "Aucune", "Ninguno", "Nessuno"}},
    {"Controller {}", {"Controller {}", "Manette {}", "Mando {}", "Controller {}"}},
    {"Port {}", {"Port {}", "Port {}", "Puerto {}", "Porta {}"}},
    {"Left Stick", {"Linker Stick", "Stick gauche", "Palanca izquierda", "Levetta sinistra"}},
    {"Right Stick", {"Rechter Stick", "Stick droit", "Palanca derecha", "Levetta destra"}},
    {"Control Stick", {"Control-Stick", "Stick de contrôle", "Stick de control", "Stick di controllo"}},
    {"C Stick", {"C-Stick", "Stick C", "Stick C", "Stick C"}},
    {"Start/Pause", {"Start/Pause", "Start/Pause", "Start/Pausa", "Start/Pausa"}},
    {"Not bound", {"Nicht belegt", "Non assigné", "Sin asignar", "Non assegnato"}},
    {"D-pad left", {"Steuerkreuz links", "Croix gauche", "Cruceta izquierda", "Croce sinistra"}},
    {"D-pad right", {"Steuerkreuz rechts", "Croix droite", "Cruceta derecha", "Croce destra"}},
    {"D-pad up", {"Steuerkreuz oben", "Croix haut", "Cruceta arriba", "Croce su"}},
    {"D-pad down", {"Steuerkreuz unten", "Croix bas", "Cruceta abajo", "Croce giù"}},
    {"D-Pad", {"Steuerkreuz", "Croix directionnelle", "Cruceta", "Croce direzionale"}},
    {"Unknown", {"Unbekannt", "Inconnu", "Desconocido", "Sconosciuto"}},
    {"Buttons", {"Tasten", "Boutons", "Botones", "Tasti"}},
    {"Triggers", {"Schultertasten", "Gâchettes", "Gatillos", "Grilletti"}},
    {"Sticks", {"Sticks", "Sticks", "Palancas", "Levette"}},
    {"Rumble", {"Vibration", "Vibrations", "Vibración", "Vibrazione"}},
    {"Enable Dead Zones", {"Totzonen aktivieren", "Activer les zones mortes", "Activar zonas muertas", "Attiva zone morte"}},
    {"Apply configured dead zones to the sticks and analog triggers.",
        {"Wendet die eingestellten Totzonen auf Sticks und analoge Schultertasten an.",
         "Applique les zones mortes réglées aux sticks et aux gâchettes analogiques.",
         "Aplica las zonas muertas configuradas a las palancas y los gatillos analógicos.",
         "Applica le zone morte impostate alle levette e ai grilletti analogici."}},
    {"Emulate Triggers", {"Schultertasten emulieren", "Émuler les gâchettes", "Emular gatillos", "Emula grilletti"}},
    {"Treat analog trigger movement as digital L and R button input.",
        {"Behandelt analoge Schultertasten als digitale L- und R-Tasten.",
         "Traite le mouvement analogique des gâchettes comme les boutons L et R numériques.",
         "Trata el movimiento analógico de los gatillos como los botones digitales L y R.",
         "Tratta il movimento analogico dei grilletti come i tasti digitali L e R."}},
    {"No controllers detected", {"Keine Controller erkannt", "Aucune manette détectée", "No se detectan mandos", "Nessun controller rilevato"}},
    {"No controller selected", {"Kein Controller ausgewählt", "Aucune manette sélectionnée", "Ningún mando seleccionado", "Nessun controller selezionato"}},
    {"Analog", {"Analog", "Analogique", "Analógico", "Analogico"}},
    {"Digital", {"Digital", "Numérique", "Digital", "Digitale"}},
    {"Emulated Trigger Thresholds", {"Schwellen der emulierten Schultertasten", "Seuils des gâchettes émulées", "Umbrales de gatillos emulados", "Soglie dei grilletti emulati"}},
    {"L Threshold", {"L-Schwelle", "Seuil L", "Umbral L", "Soglia L"}},
    {"R Threshold", {"R-Schwelle", "Seuil R", "Umbral R", "Soglia R"}},
    {"Deadzone", {"Totzone", "Zone morte", "Zona muerta", "Zona morta"}},
    {"Test Rumble", {"Vibration testen", "Tester les vibrations", "Probar vibración", "Prova vibrazione"}},
    {"Stop", {"Stopp", "Arrêter", "Detener", "Ferma"}},
    {"Low Rumble Frequency", {"Tiefe Vibrationsfrequenz", "Fréquence de vibration basse", "Frecuencia de vibración baja", "Frequenza di vibrazione bassa"}},
    {"High Rumble Frequency", {"Hohe Vibrationsfrequenz", "Fréquence de vibration haute", "Frecuencia de vibración alta", "Frequenza di vibrazione alta"}},
    {"Configure your desired rumble intensities, then run a test to check how they feel.",
        {"Stelle die gewünschte Vibrationsstärke ein und teste dann, wie sie sich anfühlt.",
         "Règle les intensités de vibration voulues, puis lance un test pour les ressentir.",
         "Ajusta las intensidades de vibración que quieras y haz una prueba para ver cómo se sienten.",
         "Imposta le intensità di vibrazione desiderate, poi fai una prova per sentirle."}},
    {"Press a button...", {"Drücke eine Taste...", "Appuie sur un bouton...", "Pulsa un botón...", "Premi un tasto..."}},
    {"Waiting...", {"Warten...", "En attente...", "Esperando...", "In attesa..."}},
    {"Move axis or press a button...", {"Bewege einen Stick oder drücke eine Taste...", "Bouge un axe ou appuie sur un bouton...", "Mueve un eje o pulsa un botón...", "Muovi un asse o premi un tasto..."}},
    {"No controller assigned", {"Kein Controller zugewiesen", "Aucune manette assignée", "No hay mando asignado", "Nessun controller assegnato"}},
    {"Configure controller port 1 in Settings.", {"Richte Controller-Port 1 in den Einstellungen ein.", "Configure le port de manette 1 dans les paramètres.",
        "Configura el puerto de mando 1 en Ajustes.", "Configura la porta controller 1 nelle impostazioni."}},
    {"Controller disconnected", {"Controller getrennt", "Manette déconnectée", "Mando desconectado", "Controller disconnesso"}},

    // Audio, gameplay, cheats
    {"Master Volume", {"Gesamtlautstärke", "Volume général", "Volumen general", "Volume generale"}},
    {"Adjusts the volume of all music and sound effects.", {"Regelt die Lautstärke aller Musik und Soundeffekte.", "Règle le volume de la musique et des effets sonores.",
        "Ajusta el volumen de toda la música y los efectos de sonido.", "Regola il volume di musica ed effetti sonori."}},
    {"Speedrun Mode", {"Speedrun-Modus", "Mode speedrun", "Modo speedrun", "Modalità speedrun"}},
    {"Enables speedrunning options while restricting certain gameplay modifiers.",
        {"Aktiviert Speedrun-Optionen und schränkt bestimmte Spieländerungen ein.", "Active les options de speedrun et limite certains modificateurs de jeu.",
         "Activa las opciones de speedrun y limita algunos modificadores del juego.", "Attiva le opzioni speedrun e limita alcuni modificatori di gioco."}},
    {"Unlock All Minigames", {"Alle Minispiele freischalten", "Débloquer tous les mini-jeux", "Desbloquear todos los minijuegos", "Sblocca tutti i minigiochi"}},
    {"Treat every minigame as unlocked when the game checks minigame availability.",
        {"Behandelt alle Minispiele als freigeschaltet, wenn das Spiel danach fragt.",
         "Considère tous les mini-jeux comme débloqués quand le jeu vérifie leur disponibilité.",
         "Considera desbloqueados todos los minijuegos cuando el juego lo comprueba.",
         "Considera sbloccati tutti i minigiochi quando il gioco lo verifica."}},
    {"Unlock Bowser's Gnarly Party", {"Bowsers Spielbrett freischalten", "Débloquer le plateau de Bowser", "Desbloquear el tablero de Bowser", "Sblocca il tabellone di Bowser"}},
    {"Treat Bowser's Gnarly Party as unlocked when the game checks board availability.",
        {"Behandelt Bowsers Spielbrett als freigeschaltet, wenn das Spiel danach fragt.",
         "Considère le plateau de Bowser comme débloqué quand le jeu le vérifie.",
         "Considera desbloqueado el tablero de Bowser cuando el juego lo comprueba.",
         "Considera sbloccato il tabellone di Bowser quando il gioco lo verifica."}},

    // Achievements and RetroAchievements
    {"Notices", {"Hinweise", "Notifications", "Avisos", "Notifiche"}},
    {"Show a notice, in the console's style, when you unlock an achievement.",
        {"Zeigt einen Hinweis im Stil der Konsole, wenn du einen Erfolg freischaltest.",
         "Affiche une notification dans le style de la console quand tu débloques un succès.",
         "Muestra un aviso con el estilo de la consola cuando consigues un logro.",
         "Mostra una notifica nello stile della console quando sblocchi un obiettivo."}},
    {"Account", {"Konto", "Compte", "Cuenta", "Account"}},
    {"Signing in...", {"Anmeldung...", "Connexion...", "Iniciando sesión...", "Accesso in corso..."}},
    {"Sign In", {"Anmelden", "Se connecter", "Iniciar sesión", "Accedi"}},
    {"Sign Out", {"Abmelden", "Se déconnecter", "Cerrar sesión", "Esci"}},
    {"Username", {"Benutzername", "Nom d'utilisateur", "Usuario", "Nome utente"}},
    {"Password", {"Passwort", "Mot de passe", "Contraseña", "Password"}},
    {"Signed in as {} ({} Casual points).", {"Angemeldet als {} ({} Casual-Punkte).", "Connecté en tant que {} ({} points Casual).",
        "Sesión iniciada como {} ({} puntos Casual).", "Accesso come {} ({} punti Casual)."}},
    {"The achievements work without an account. Sign in with your retroachievements.org account to also earn them there (Casual mode, as for every native port; the set supports the USA Rev 1 disc). Only your sign-in token is kept on the SD card, never your password.",
        {"Die Erfolge funktionieren ohne Konto. Melde dich mit deinem retroachievements.org-Konto an, um sie auch dort zu erhalten (Casual-Modus, wie bei allen nativen Ports; das Set unterstützt die US-Disc Rev 1). Auf der SD-Karte wird nur dein Anmelde-Token gespeichert, nie dein Passwort.",
         "Les succès fonctionnent sans compte. Connecte-toi avec ton compte retroachievements.org pour les obtenir aussi là-bas (mode Casual, comme pour tout portage natif ; le set prend en charge le disque USA Rev 1). Seul ton jeton de connexion est gardé sur la carte SD, jamais ton mot de passe.",
         "Los logros funcionan sin cuenta. Inicia sesión con tu cuenta de retroachievements.org para conseguirlos también allí (modo Casual, como en todo port nativo; el set es para el disco USA Rev 1). En la tarjeta SD solo se guarda tu token de sesión, nunca tu contraseña.",
         "Gli obiettivi funzionano senza account. Accedi con il tuo account retroachievements.org per ottenerli anche lì (modalità Casual, come per ogni port nativo; il set supporta il disco USA Rev 1). Sulla scheda SD viene salvato solo il token di accesso, mai la password."}},
    {"Achievement unlocked", {"Erfolg freigeschaltet", "Succès débloqué", "Logro desbloqueado", "Obiettivo sbloccato"}},
    {"%u of %u achievements unlocked", {"%u von %u Erfolgen freigeschaltet", "%u succès débloqués sur %u", "%u de %u logros desbloqueados", "%u obiettivi sbloccati su %u"}},
    {"This disc has no achievements on RetroAchievements. The set supports Mario Party 4 (USA) (Rev 1).",
        {"Für diese Disc gibt es keine Erfolge bei RetroAchievements. Das Set unterstützt Mario Party 4 (USA) (Rev 1).",
         "Ce disque n'a pas de succès sur RetroAchievements. Le set prend en charge Mario Party 4 (USA) (Rev 1).",
         "Este disco no tiene logros en RetroAchievements. El set es para Mario Party 4 (USA) (Rev 1).",
         "Questo disco non ha obiettivi su RetroAchievements. Il set supporta Mario Party 4 (USA) (Rev 1)."}},
    {"Could not load the achievements: %s", {"Die Erfolge konnten nicht geladen werden: %s", "Impossible de charger les succès : %s",
        "No se pudieron cargar los logros: %s", "Impossibile caricare gli obiettivi: %s"}},
    {"Sign-in failed: %s", {"Anmeldung fehlgeschlagen: %s", "Échec de la connexion : %s", "No se pudo iniciar sesión: %s", "Accesso non riuscito: %s"}},
    {"Could not reach RetroAchievements: %s", {"RetroAchievements ist nicht erreichbar: %s", "Impossible de joindre RetroAchievements : %s",
        "No se pudo conectar con RetroAchievements: %s", "Impossibile raggiungere RetroAchievements: %s"}},
    {"Could not read the disc to identify it.", {"Die Disc konnte zur Erkennung nicht gelesen werden.", "Impossible de lire le disque pour l'identifier.",
        "No se pudo leer el disco para identificarlo.", "Impossibile leggere il disco per identificarlo."}},

    // Interface
    {"Switch Button Prompts", {"Switch-Tastensymbole", "Boutons de la Switch", "Botones de Switch", "Tasti della Switch"}},
    {"Show Switch buttons in the game's prompts instead of the GameCube ones. A GameCube controller gets GameCube buttons: on a board, for the player whose turn it is; elsewhere, for player 1.",
        {"Zeigt in den Hinweisen des Spiels Switch-Tasten statt GameCube-Tasten. Ein GameCube-Controller bekommt GameCube-Tasten: auf einem Spielbrett für den Spieler am Zug, sonst für Spieler 1.",
         "Affiche les boutons de la Switch au lieu de ceux de la GameCube dans les indications du jeu. Une manette GameCube garde les boutons GameCube : sur un plateau pour le joueur dont c'est le tour, ailleurs pour le joueur 1.",
         "Muestra los botones de Switch en lugar de los de GameCube en las indicaciones del juego. Un mando de GameCube ve botones de GameCube: en un tablero, para el jugador al que le toca; en lo demás, para el jugador 1.",
         "Mostra i tasti della Switch invece di quelli GameCube nelle indicazioni del gioco. Un controller GameCube vede i tasti GameCube: su un tabellone per il giocatore di turno, altrove per il giocatore 1."}},
    {"Skip Party Board Main Menu", {"Party-Board-Hauptmenü überspringen", "Passer le menu principal de Party Board", "Saltar el menú principal de Party Board", "Salta il menu principale di Party Board"}},
    {"When starting Party Board, skip the main menu and boot straight into the game. Turn it off to change the language, graphics backend or save file type.",
        {"Überspringt beim Start das Hauptmenü und startet direkt das Spiel. Ausschalten, um Sprache, Grafik-Backend oder Speicherdateityp zu ändern.",
         "Au lancement, passe le menu principal et démarre directement le jeu. Désactivez-le pour changer la langue, le moteur graphique ou le type de sauvegarde.",
         "Al iniciar, salta el menú principal y arranca directamente el juego. Desactívalo para cambiar el idioma, el motor gráfico o el tipo de guardado.",
         "All'avvio salta il menu principale e avvia subito il gioco. Disattivalo per cambiare lingua, motore grafico o tipo di salvataggio."}},
    {"Skip Game Boot Sequence", {"Startsequenz überspringen", "Passer l'introduction du jeu", "Saltar el arranque del juego", "Salta l'avvio del gioco"}},
    {"Start directly at mode select after running the startup initialization normally performed by the logos, title, and file select screens.",
        {"Startet direkt in der Modusauswahl, nachdem die Initialisierung der Logos, des Titelbilds und der Dateiauswahl normal ausgeführt wurde.",
         "Démarre directement au choix du mode, après l'initialisation normalement faite par les logos, l'écran titre et le choix du fichier.",
         "Empieza directamente en la selección de modo, tras la inicialización que normalmente hacen los logotipos, la pantalla de título y la selección de archivo.",
         "Inizia direttamente dalla scelta della modalità, dopo l'inizializzazione normalmente svolta da loghi, schermata del titolo e scelta del file."}},
    {"Check for Updates", {"Nach Updates suchen", "Rechercher des mises à jour", "Buscar actualizaciones", "Cerca aggiornamenti"}},
    {"At startup, ask GitHub whether a newer version of Party Board for Switch is out, and show a notice if there is one. Takes effect the next time the game starts.",
        {"Fragt beim Start bei GitHub nach, ob eine neuere Version von Party Board für Switch erschienen ist, und zeigt dann einen Hinweis. Wirkt beim nächsten Spielstart.",
         "Au lancement, demande à GitHub si une nouvelle version de Party Board pour Switch est sortie, et affiche une notification le cas échéant. Prend effet au prochain lancement.",
         "Al iniciar, pregunta a GitHub si hay una versión nueva de Party Board para Switch y muestra un aviso si la hay. Se aplica la próxima vez que inicies el juego.",
         "All'avvio chiede a GitHub se è uscita una nuova versione di Party Board per Switch e mostra una notifica se c'è. Ha effetto al prossimo avvio del gioco."}},
    {"Update available", {"Update verfügbar", "Mise à jour disponible", "Actualización disponible", "Aggiornamento disponibile"}},
    {"Party Board %s is out: github.com/Yirr777/PartyBoard-NX/releases",
        {"Party Board %s ist erschienen: github.com/Yirr777/PartyBoard-NX/releases", "Party Board %s est sorti : github.com/Yirr777/PartyBoard-NX/releases",
         "Ya salió Party Board %s: github.com/Yirr777/PartyBoard-NX/releases", "È uscito Party Board %s: github.com/Yirr777/PartyBoard-NX/releases"}},

    // Start screen and disc
    {"Play", {"Spielen", "Jouer", "Jugar", "Gioca"}},
    {"Verifying disc image", {"Disc-Image wird geprüft", "Vérification de l'image disque", "Verificando la imagen de disco", "Verifica dell'immagine disco"}},
    {"Cancelling...", {"Wird abgebrochen...", "Annulation...", "Cancelando...", "Annullamento..."}},
    {"Opening disc image...", {"Disc-Image wird geöffnet...", "Ouverture de l'image disque...", "Abriendo la imagen de disco...", "Apertura dell'immagine disco..."}},
    {"Disc verification warning", {"Warnung bei der Disc-Prüfung", "Avertissement de vérification du disque", "Aviso de verificación del disco", "Avviso di verifica del disco"}},
    {"Disc verification error", {"Fehler bei der Disc-Prüfung", "Erreur de vérification du disque", "Error de verificación del disco", "Errore di verifica del disco"}},
    {"Continue anyway", {"Trotzdem fortfahren", "Continuer quand même", "Continuar de todos modos", "Continua comunque"}},
    {"No Disc Found", {"Keine Disc gefunden", "Aucun disque trouvé", "No se encontró ningún disco", "Nessun disco trovato"}},
    {"Copy a disc image to sd:/switch/partyboard/ and restart.", {"Kopiere ein Disc-Image nach sd:/switch/partyboard/ und starte neu.",
        "Copie une image disque dans sd:/switch/partyboard/ et redémarre.", "Copia una imagen de disco en sd:/switch/partyboard/ y reinicia.",
        "Copia un'immagine disco in sd:/switch/partyboard/ e riavvia."}},
    {"The disc image in sd:/switch/partyboard/ is not Mario Party 4.", {"Das Disc-Image in sd:/switch/partyboard/ ist nicht Mario Party 4.",
        "L'image disque dans sd:/switch/partyboard/ n'est pas Mario Party 4.", "La imagen de disco de sd:/switch/partyboard/ no es Mario Party 4.",
        "L'immagine disco in sd:/switch/partyboard/ non è Mario Party 4."}},
    {"This version of Mario Party 4 is not supported. Use USA or Europe.", {"Diese Version von Mario Party 4 wird nicht unterstützt. Nutze die US- oder Europa-Version.",
        "Cette version de Mario Party 4 n'est pas prise en charge. Utilise la version USA ou Europe.",
        "Esta versión de Mario Party 4 no es compatible. Usa la de EE. UU. o Europa.", "Questa versione di Mario Party 4 non è supportata. Usa quella USA o Europa."}},
    {"The disc image in sd:/switch/partyboard/ could not be read.", {"Das Disc-Image in sd:/switch/partyboard/ konnte nicht gelesen werden.",
        "L'image disque dans sd:/switch/partyboard/ n'a pas pu être lue.", "No se pudo leer la imagen de disco de sd:/switch/partyboard/.",
        "Impossibile leggere l'immagine disco in sd:/switch/partyboard/."}},
    {"The file in sd:/switch/partyboard/ is not a usable disc image (ISO, GCM, CISO or GCZ).",
        {"Die Datei in sd:/switch/partyboard/ ist kein nutzbares Disc-Image (ISO, GCM, CISO oder GCZ).",
         "Le fichier dans sd:/switch/partyboard/ n'est pas une image disque utilisable (ISO, GCM, CISO ou GCZ).",
         "El archivo de sd:/switch/partyboard/ no es una imagen de disco válida (ISO, GCM, CISO o GCZ).",
         "Il file in sd:/switch/partyboard/ non è un'immagine disco utilizzabile (ISO, GCM, CISO o GCZ)."}},
    {"Restart later", {"Später neu starten", "Redémarrer plus tard", "Reiniciar más tarde", "Riavvia più tardi"}},
    {"Restart now", {"Jetzt neu starten", "Redémarrer maintenant", "Reiniciar ahora", "Riavvia ora"}},
    {"Apply Options", {"Optionen übernehmen", "Appliquer les options", "Aplicar opciones", "Applica opzioni"}},
    {"A restart is required to apply selected options.<br/><br/>Restart now to apply them immediately?",
        {"Zum Übernehmen der Optionen ist ein Neustart nötig.<br/><br/>Jetzt neu starten?",
         "Un redémarrage est nécessaire pour appliquer les options.<br/><br/>Redémarrer maintenant ?",
         "Hay que reiniciar para aplicar las opciones elegidas.<br/><br/>¿Reiniciar ahora?",
         "Serve un riavvio per applicare le opzioni scelte.<br/><br/>Riavviare ora?"}},
    {"A restart is required to apply selected options.<br/><br/>Close and reopen Party Board to apply them.",
        {"Zum Übernehmen der Optionen ist ein Neustart nötig.<br/><br/>Schließe Party Board und öffne es erneut, um sie zu übernehmen.",
         "Un redémarrage est nécessaire pour appliquer les options.<br/><br/>Ferme et rouvre Party Board pour les appliquer.",
         "Hay que reiniciar para aplicar las opciones elegidas.<br/><br/>Cierra y vuelve a abrir Party Board para aplicarlas.",
         "Serve un riavvio per applicare le opzioni scelte.<br/><br/>Chiudi e riapri Party Board per applicarle."}},
    {"Pending restart.", {"Neustart ausstehend.", "Redémarrage en attente.", "Reinicio pendiente.", "Riavvio in sospeso."}},
    {"Disc ready.", {"Disc bereit.", "Disque prêt.", "Disco listo.", "Disco pronto."}},
    {"Disc hash mismatch.", {"Disc-Prüfsumme stimmt nicht.", "Somme de contrôle du disque incorrecte.", "El hash del disco no coincide.", "Hash del disco non corrispondente."}},
    {"Disc detected.", {"Disc erkannt.", "Disque détecté.", "Disco detectado.", "Disco rilevato."}},
    {"Disc not verified.", {"Disc nicht geprüft.", "Disque non vérifié.", "Disco sin verificar.", "Disco non verificato."}},
    {"Disc unavailable.", {"Disc nicht verfügbar.", "Disque indisponible.", "Disco no disponible.", "Disco non disponibile."}},
};
// clang-format on

const std::unordered_map<std::string_view, const Entry *> &table()
{
    static const auto map = [] {
        std::unordered_map<std::string_view, const Entry *> m;
        for (const auto &e : kEntries) {
            m.emplace(e.en, &e);
        }
        return m;
    }();
    return map;
}

} // namespace

int ui_language() noexcept
{
#ifdef __SWITCH__
    const int lang = mp4_switch_system_language(); // 0 English, 1 German, 2 French, 3 Spanish, 4 Italian
    return lang >= 0 && lang <= 4 ? lang : 0;
#else
    return 0;
#endif
}

std::string_view tr(std::string_view en) noexcept
{
    const int lang = ui_language();
    if (lang == 0 || en.empty()) {
        return en;
    }
    const auto &map = table();
    const auto it = map.find(en);
    if (it == map.end()) {
        return en;
    }
    return it->second->tr[lang - 1];
}

} // namespace partyboard::ui

extern "C" const char *ui_tr(const char *en)
{
    if (en == nullptr) {
        return en;
    }
    const auto out = partyboard::ui::tr(en);
    return out.data(); // either en itself or a string literal of the table, both NUL-terminated
}
