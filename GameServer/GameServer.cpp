#include "pch.h"
#include "GameServerApp.h"

int main()
{
    GameServerApp cApp;
    cApp.Init();
    cApp.Run();
    cApp.Shutdown();

    return 0;
}