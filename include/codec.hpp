#ifndef CODEC_HPP
#define CODEC_HPP

#include <cstdint>
#include <string>

struct HufInfo {
    std::string extension;
    uint16_t uniqueSymbols = 0;
    uint64_t uncompressedSize = 0;
    uint64_t compressedSize = 0;
};

// Compress a file using Huffman coding
bool compressFile(
    const std::string& inputPath,
    const std::string& outputPath
);

// Decompress a Huffman-encoded file
bool decompressFile(
    const std::string& inputPath,
    const std::string& outputPath = ""
);

// Inspect metadata of a HUF1 file without decompressing its payload
bool inspectFile(
    const std::string& inputPath,
    HufInfo& info
);

#endif // CODEC_HPP