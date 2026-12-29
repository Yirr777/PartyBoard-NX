Party Board (Mario Party 4) for Nintendo Switch - homebrew
==========================================================

Requirements
- A Switch running custom firmware (Atmosphere).
- Your own copy of Mario Party 4 (GMPE01 USA or GMPP01 Europe) as .iso, .gcm, .ciso or .gcz.
  RVZ/WIA will not work: convert it to ISO in Dolphin (right-click > Convert File).

Install
1. Extract the zip to the root of your SD card (this creates sd:/switch/partyboard/).
2. Copy your disc image to sd:/switch/partyboard/ (beside partyboard.nro).
3. Open the Homebrew Menu in TITLE MODE: hold R while opening any installed game.
   From the Album (applet mode) there is too little memory, and the port will close.

Notes
- The game starts directly. To see the launcher menu (language, graphics backend, save file type)
  at startup, turn off "Skip Party Board Main Menu" in the - menu > Interface. In the game, the -
  button opens the other settings.
- Shaders compiled on a console come with the game. Screens they do not cover can pause the first
  time while their shaders compile; later launches use the cache in cache/.
- Saves and settings: sd:/switch/partyboard/user/. Each launch keeps a copy of the memory card in
  user/backups/ when it changed (the last 5; .1 is the newest).
- On first launch, a large memory card file is converted to a 512 KiB one so that saving is fast.
  The original stays as user/MemoryCardA.USA.raw.bak.
- Log for bug reports: sd:/switch/partyboard/partyboard-log.txt. This package turns it on; delete
  that file to turn it off. If the game closes with an error, also include the newest file in
  sd:/atmosphere/crash_reports. The logs of the last runs are kept in logs/ (partyboard-log-1.txt
  is the previous run), so a crash log is still there after launching again.
- HD textures: a texture pack in Dolphin's format goes in sd:/switch/partyboard/textures/ (its
  folders as they come, as in Dolphin's Load/Textures folder). By default they are used when
  docked only, where they hold 60 fps; - menu > Video > HD Textures can use them always or never.
- At startup the game asks GitHub whether a newer version is out (turn it off in the - menu >
  Interface > Check for Updates).
- Achievements: - menu > Achievements. 57 achievements, offline and with any disc, saved in
  user/partyboard-achievements.json, in the game's language. Badges are downloaded once into
  user/retroachievements/badges/ when the console is online.
- RetroAchievements (optional): same tab > Account > Sign In. The set works with the USA (Rev 1)
  disc and counts in Casual mode. Only the sign-in token is kept, in user/retroachievements/.
- Controls: A confirms, B cancels (by Switch label); X/Y by label; R = Z; ZL/ZR = analog L/R;
  + = Start. A Joy-Con held sideways: SL = L, SR = R, its own trigger = Z. The GameCube controller
  (official adapter) uses its own buttons. Change them in the port's menu (the - button).
- Controllers: the system's controller screen opens when one connects or disconnects, or when
  Joy-Con come off or go onto the console. To open it yourself: - menu > Input > Connect Controllers.
- Internal resolution can be set separately for handheld and docked (- menu > Video). If it runs
  slowly, lower it.
- Shadow Resolution (- menu > Video) is Auto by default: sharper shadows docked (4x), 1x in
  handheld.
- The picture is native 16:9 (a wider view, not stretched). For the original 4:3 picture, turn off
  - menu > Video > Widescreen. Menu backgrounds and movies are 4:3 pictures: - menu > Video > Menus
  and Movies. Auto (default): movies and the menus they lead into keep their shape with side bars,
  every other menu fills the screen. Or all in their own shape, stretched, or enlarged.
