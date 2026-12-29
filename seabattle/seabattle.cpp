#include "GameManager.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

int main() 
{
    #ifdef _WIN32
        SetConsoleOutputCP(65001);
        SetConsoleCP(65001);

        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD dwMode = 0;
        if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &dwMode)) 
        {
            SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    #endif
    GameManager gm;
    gm.run();
    return 0;
}