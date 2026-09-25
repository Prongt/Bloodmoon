#include "BMGame.h"
#include <cstdlib>

int main() {
    BloodMoon::BMGame Game{};
    
    try
    {
        Game.Run();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}