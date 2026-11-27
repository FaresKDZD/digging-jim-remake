#include "Game/Game.h"
#include "Utils/DpiAwareness.h"
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    Utils::enableDpiAwareness();
#endif

    bool fullscreen = true;
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--windowed")
            fullscreen = false;
    }

    Game game;
    if (!game.runSurvival(fullscreen)) {
#ifdef _WIN32
        MessageBoxA(nullptr, game.lastError().c_str(), "Digjim Survival - Fatal Error", MB_OK | MB_ICONERROR);
#endif
        return 1;
    }
    return 0;
}
