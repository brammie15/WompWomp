#include <filesystem>
#include <iostream>

#include "TestBed.h"

int main(int, char** argv) {
    // Resources are loaded relative to the exe, so it has to work from any folder
    std::error_code ignored;
    std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path(), ignored);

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
