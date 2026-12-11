#include <iostream>

#include "TestBed.h"

int main() {
    TestBed testBed{};

    try {
        testBed.run();
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;

        return EXIT_FAILURE;
    }

    std::cout << "Bye :p" << std::endl;
    return EXIT_SUCCESS;
}
