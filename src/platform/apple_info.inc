// ---- what macOS wants to know about the program, whoever makes the window ----

#if defined(__APPLE__) && !defined(GAME_TEST)
// What a program in a folder of its own keeps in a file: its name for the menu bar and the Dock, and that it is a game.
__attribute__((used, section("__TEXT,__info_plist"))) static const char INFO[] =
    R"(<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleName</key><string>Gridlock '02</string><key>CFBundleDisplayName</key><string>Gridlock '02</string><key>LSApplicationCategoryType</key><string>public.app-category.games</string><key>NSHighResolutionCapable</key><true/></dict></plist>)";
#endif
