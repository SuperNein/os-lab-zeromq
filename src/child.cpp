#include "node.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        return 1;
    }

    try {
        Node node(std::stoi(argv[1]), argv[2]);
        node.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
