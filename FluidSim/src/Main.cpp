#include <cstdlib>
#include <iostream>
#include "app/App.hpp"

int main() {
    std::cout << "Hello, world!" << std::endl;

    try {
        
        FluidSim::App app = FluidSim::App();
        app.run();

    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }


    std::cout << "Eyy" << std::endl;

    return EXIT_SUCCESS;
}