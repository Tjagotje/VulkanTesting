#include <cstdlib>
#include <iostream>
#include "renderEngine/RenderEngine.hpp"

int main() {
    std::cout << "Hello, world!" << std::endl;
    auto renderEngine = FluidSim::RenderEngine();

    try {
        renderEngine.init();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    std::cout << "Eyy" << std::endl;

    return EXIT_SUCCESS;
}