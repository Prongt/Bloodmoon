#include "Game/BMGame.h"
#include <cstdlib>

int main() {
    BloodMoon::BMGame Game{};
    
    try
    {
        Game.Run();
    }
    catch (const std::exception& E)
    {
        std::cerr << E.what() << std::endl;
        return EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}