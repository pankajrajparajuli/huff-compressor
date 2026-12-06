#include "codec.hpp"

#include <filesystem>
#include <iomanip>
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
            << "  huff info <file.huf>\n"
            << "  huff --help\n"
            << "  huff --version\n\n"
            << "Commands:\n"
            << "  compress      Compress a file (defaults to <stem>.huf)\n"
            << "  decompress    Decompress a file (restores original extension)\n"
            << "  info          Inspect HUF1 metadata without decompressing\n\n"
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

    if (command == "info") {
        if (argc != 3) {
            std::cerr << "Usage: huff info <file.huf>\n";
            return 1;
        }
        HufInfo info;
        if (!inspectFile(inputPath, info)) {
            return 1;
        }

        double savingsPct = 0.0;
        if (info.uncompressedSize > 0) {
            savingsPct = (1.0 - static_cast<double>(info.compressedSize) /
                                  static_cast<double>(info.uncompressedSize)) * 100.0;
        }

        std::cout
            << "File:              " << inputPath << '\n'
            << "Extension:         " << (info.extension.empty() ? "(none)" : info.extension) << '\n'
            << "Unique symbols:    " << info.uniqueSymbols << '\n'
            << "Uncompressed size: " << info.uncompressedSize << " bytes\n"
            << "Compressed size:   " << info.compressedSize << " bytes\n"
            << std::fixed << std::setprecision(2)
            << "Space savings:     " << savingsPct << "%\n";
        return 0;
    }

    std::cerr << "Unknown command: " << command << '\n';
    std::cerr << "Run 'huff --help' for available commands.\n";
    return 1;
}