#include "BloodMoonApp.h"
#include "cstdlib"
#include <iostream>
#include <stdexcept>

int main() {
    BloodMoon::BloodMoonApp Game{};
    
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