#ifndef CODEC_HPP
#define CODEC_HPP

#include <string>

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

#endif // CODEC_HPP