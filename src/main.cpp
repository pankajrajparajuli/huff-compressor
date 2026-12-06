
#include "huffman.hpp"
#include "bit_writer.hpp"
#include "bit_reader.hpp"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

// Write a uint16_t in little-endian format
bool writeUint16(std::ostream& out, uint16_t value) {

    for (int i = 0; i < 2; i++) {
        out.put(static_cast<char>((value >> (i * 8)) & 0xFF));
    }

    return static_cast<bool>(out);
}


// Read a uint16_t in little-endian format
bool readUint16(std::istream& in, uint16_t& value) {

    value = 0;

    for (int i = 0; i < 2; i++) {

        char ch;

        if (!in.get(ch)) {
            return false;
        }

        value |= static_cast<uint16_t>(
            static_cast<unsigned char>(ch)
        ) << (i * 8);
    }

    return true;
}


// Write a uint64_t in little-endian format
bool writeUint64(std::ostream& out, uint64_t value) {

    for (int i = 0; i < 8; i++) {
        out.put(static_cast<char>((value >> (i * 8)) & 0xFF));
    }

    return static_cast<bool>(out);
}


// Read a uint64_t in little-endian format
bool readUint64(std::istream& in, uint64_t& value) {

    value = 0;

    for (int i = 0; i < 8; i++) {

        char ch;

        if (!in.get(ch)) {
            return false;
        }

        value |= static_cast<uint64_t>(
            static_cast<unsigned char>(ch)
        ) << (i * 8);
    }

    return true;
}


// Compress a file
bool compressFile(
    const std::string& inputPath,
    const std::string& outputPath
) {

    std::ifstream input(inputPath, std::ios::binary);

    if (!input) {
        std::cerr << "Error opening input file\n";
        return false;
    }

    // 1. Count byte frequencies
    uint64_t freq[256] = {};

    char ch;

    while (input.get(ch)) {

        unsigned char byte = static_cast<unsigned char>(ch);

        if (freq[byte] == std::numeric_limits<uint64_t>::max()) {
            std::cerr << "Input file is too large\n";
            return false;
        }

        freq[byte]++;
    }

    if (!input.eof()) {
        std::cerr << "Error reading input file\n";
        return false;
    }

    // 2. Reset input stream
    input.clear();
    input.seekg(0, std::ios::beg);

    if (!input) {
        std::cerr << "Error resetting input file\n";
        return false;
    }

    // 3. Count unique bytes
    uint16_t uniqueCount = 0;

    for (int i = 0; i < 256; i++) {

        if (freq[i] > 0) {
            uniqueCount++;
        }
    }

    // 4. Build Huffman tree
    Node* root = buildTree(freq);

    // 5. Generate Huffman codes
    std::string codes[256];

    generateCodes(root, "", codes);

    // 6. Open output file
    std::ofstream output(outputPath, std::ios::binary);

    if (!output) {
        std::cerr << "Error opening output file\n";
        freeTree(root);
        return false;
    }

    // 7. Write magic signature
    const char magic[] = {'H', 'U', 'F', '1'};

    output.write(magic, sizeof(magic));

    // 8. Write number of unique bytes
    if (!writeUint16(output, uniqueCount)) {
        std::cerr << "Error writing header\n";
        freeTree(root);
        return false;
    }

    // 9. Write sparse frequency table
    for (int i = 0; i < 256; i++) {

        if (freq[i] == 0) {
            continue;
        }

        output.put(static_cast<char>(i));

        if (!writeUint64(output, freq[i])) {
            std::cerr << "Error writing frequency table\n";
            freeTree(root);
            return false;
        }
    }

    if (!output) {
        std::cerr << "Error writing header\n";
        freeTree(root);
        return false;
    }

    // 10. Encode using BitWriter
    BitWriter writer(output);

    while (input.get(ch)) {

        unsigned char byte = static_cast<unsigned char>(ch);

        writer.writeCode(codes[byte]);
    }

    if (!input.eof()) {
        std::cerr << "Error reading input during compression\n";
        freeTree(root);
        return false;
    }

    // 11. Flush remaining bits
    writer.finish();

    output.flush();

    bool success = static_cast<bool>(output);

    // 12. Cleanup
    freeTree(root);

    input.close();
    output.close();

    if (!success) {
        std::cerr << "Error writing compressed file\n";
        return false;
    }

    std::cout << "Compression completed successfully!\n";

    return true;
}


// Decompress a file
bool decompressFile(
    const std::string& inputPath,
    const std::string& outputPath
) {

    std::ifstream input(inputPath, std::ios::binary);

    if (!input) {
        std::cerr << "Error opening compressed file\n";
        return false;
    }

    // 1. Read magic signature
    char magic[4];

    if (!input.read(magic, sizeof(magic))) {
        std::cerr << "Invalid or incomplete compressed file\n";
        return false;
    }

    if (
        magic[0] != 'H' ||
        magic[1] != 'U' ||
        magic[2] != 'F' ||
        magic[3] != '1'
    ) {
        std::cerr << "Invalid file format\n";
        return false;
    }

    // 2. Read number of unique bytes
    uint16_t uniqueCount;

    if (!readUint16(input, uniqueCount) || uniqueCount > 256) {
        std::cerr << "Invalid frequency table\n";
        return false;
    }

    // 3. Read frequency table
    uint64_t freq[256] = {};

    uint64_t originalSize = 0;

    int previousByte = -1;

    for (uint16_t i = 0; i < uniqueCount; i++) {

        char ch;

        if (!input.get(ch)) {
            std::cerr << "Incomplete frequency table\n";
            return false;
        }

        unsigned char byte = static_cast<unsigned char>(ch);

        if (static_cast<int>(byte) <= previousByte) {
            std::cerr << "Invalid frequency table ordering\n";
            return false;
        }

        previousByte = byte;

        uint64_t frequency;

        if (!readUint64(input, frequency) || frequency == 0) {
            std::cerr << "Invalid frequency value\n";
            return false;
        }

        if (
            frequency >
            std::numeric_limits<uint64_t>::max() - originalSize
        ) {
            std::cerr << "Original file size overflow\n";
            return false;
        }

        freq[byte] = frequency;
        originalSize += frequency;
    }

    // 4. Validate empty file metadata
    if (originalSize == 0 && uniqueCount != 0) {
        std::cerr << "Invalid empty file metadata\n";
        return false;
    }

    // 5. Rebuild Huffman tree
    Node* root = buildTree(freq);

    if (originalSize > 0 && root == nullptr) {
        std::cerr << "Unable to reconstruct Huffman tree\n";
        return false;
    }

    // 6. Open restored output
    std::ofstream output(outputPath, std::ios::binary);

    if (!output) {
        std::cerr << "Error opening output file\n";
        freeTree(root);
        return false;
    }

    // 7. Read and decode bits
    BitReader reader(input);

    bool success = true;

    for (uint64_t i = 0; i < originalSize; i++) {

        Node* current = root;

        // Special case: only one unique byte
        if (
            root->left == nullptr &&
            root->right == nullptr
        ) {

            bool bit;

            if (!reader.readBit(bit) || bit != false) {
                std::cerr << "Invalid single-byte encoding\n";
                success = false;
                break;
            }

            output.put(static_cast<char>(root->byte));
        }

        else {

            // Traverse until reaching a leaf
            while (
                current->left != nullptr ||
                current->right != nullptr
            ) {

                bool bit;

                if (!reader.readBit(bit)) {
                    std::cerr << "Unexpected end of compressed data\n";
                    success = false;
                    break;
                }

                current = bit ? current->right : current->left;

                if (current == nullptr) {
                    std::cerr << "Invalid Huffman tree traversal\n";
                    success = false;
                    break;
                }
            }

            if (!success) {
                break;
            }

            output.put(static_cast<char>(current->byte));
        }

        if (!output) {
            std::cerr << "Error writing restored file\n";
            success = false;
            break;
        }
    }

    // 8. Cleanup
    output.flush();

    if (!output) {
        success = false;
    }

    freeTree(root);

    output.close();
    input.close();

    if (!success) {
        return false;
    }

    std::cout << "Decompression completed successfully!\n";

    return true;
}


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

