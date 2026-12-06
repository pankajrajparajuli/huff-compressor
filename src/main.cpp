#include "codec.hpp"

#include <iostream>
#include <string>

// Main CLI
int main(int argc, char* argv[]) {

    const std::string version = "1.0.0";

    // Help command
    if (
        argc == 2 &&
        (std::string(argv[1]) == "--help" ||
         std::string(argv[1]) == "-h")
    ) {
        std::cout
            << "Huff - Huffman File Compressor\n\n"
            << "Usage:\n"
            << "  huff compress <input> <output>\n"
            << "  huff decompress <input> <output>\n"
            << "  huff --help\n"
            << "  huff --version\n\n"
            << "Commands:\n"
            << "  compress      Compress a file\n"
            << "  decompress    Decompress a file\n\n"
            << "Options:\n"
            << "  -h, --help    Show help\n"
            << "  -V, --version Show version\n";

        return 0;
    }

    // Version command
    if (
        argc == 2 &&
        (std::string(argv[1]) == "--version" ||
         std::string(argv[1]) == "-V")
    ) {
        std::cout << "huff version " << version << '\n';
        return 0;
    }

    // Validate arguments
    if (argc != 4) {

        std::cerr
            << "Usage: huff <command> <input> <output>\n"
            << "Run 'huff --help' for more information.\n";

        return 1;
    }

    std::string command = argv[1];
    std::string inputPath = argv[2];
    std::string outputPath = argv[3];

    if (command == "compress") {
        return compressFile(inputPath, outputPath) ? 0 : 1;
    }

    if (command == "decompress") {
        return decompressFile(inputPath, outputPath) ? 0 : 1;
    }

    std::cerr << "Unknown command: " << command << '\n';
    std::cerr << "Run 'huff --help' for available commands.\n";

    return 1;
}