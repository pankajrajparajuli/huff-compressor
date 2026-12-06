#include "codec.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

namespace {

std::string defaultCompressOutput(const std::string& inputPath) {
    fs::path p(inputPath);
    fs::path out = p.parent_path() / p.stem();
    out += ".huf";
    return out.string();
}

} // namespace

int main(int argc, char* argv[]) {
    const std::string version = "1.0.0";

    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout
            << "Huff - Huffman File Compressor\n\n"
            << "Usage:\n"
            << "  huff compress <input> [output]\n"
            << "  huff decompress <input> [output]\n"
            << "  huff --help\n"
            << "  huff --version\n\n"
            << "Commands:\n"
            << "  compress      Compress a file (defaults to <stem>.huf)\n"
            << "  decompress    Decompress a file (restores original extension)\n\n"
            << "Options:\n"
            << "  -h, --help    Show help\n"
            << "  -V, --version Show version\n";
        return 0;
    }

    if (argc == 2 && (std::string(argv[1]) == "--version" || std::string(argv[1]) == "-V")) {
        std::cout << "huff version " << version << '\n';
        return 0;
    }

    if (argc != 3 && argc != 4) {
        std::cerr
            << "Usage: huff <command> <input> [output]\n"
            << "Run 'huff --help' for more information.\n";
        return 1;
    }

    std::string command = argv[1];
    std::string inputPath = argv[2];

    if (command == "compress") {
        std::string outputPath = (argc == 4) ? argv[3] : defaultCompressOutput(inputPath);
        return compressFile(inputPath, outputPath) ? 0 : 1;
    }

    if (command == "decompress") {
        std::string outputPath = (argc == 4) ? argv[3] : "";
        return decompressFile(inputPath, outputPath) ? 0 : 1;
    }

    std::cerr << "Unknown command: " << command << '\n';
    std::cerr << "Run 'huff --help' for available commands.\n";
    return 1;
}