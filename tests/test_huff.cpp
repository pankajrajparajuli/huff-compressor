#include "bit_reader.hpp"
#include "bit_writer.hpp"
#include "codec.hpp"
#include "huffman.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
    } else {
        std::cerr << "[FAIL] " << name << '\n';
        ++failures;
    }
}

class TempDirectory {
public:
    TempDirectory() {
        const auto id = std::chrono::steady_clock::now()
                             .time_since_epoch()
                             .count();
        path = std::filesystem::temp_directory_path()
            / ("huff-compressor-test-" + std::to_string(id));
        std::filesystem::create_directories(path);
    }

    ~TempDirectory() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }

    std::filesystem::path path;
};

bool writeFile(
    const std::filesystem::path& path,
    const std::vector<unsigned char>& bytes
) {
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        return false;
    }

    output.write(
        reinterpret_cast<const char*>(bytes.data()),
        static_cast<std::streamsize>(bytes.size())
    );
    return static_cast<bool>(output);
}

bool readFile(
    const std::filesystem::path& path,
    std::vector<unsigned char>& bytes
) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return false;
    }

    bytes.assign(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    );
    return static_cast<bool>(input || input.eof());
}

void writeUint16(std::ofstream& output, uint16_t value) {
    output.put(static_cast<char>(value & 0xFF));
    output.put(static_cast<char>((value >> 8) & 0xFF));
}

void writeUint64(std::ofstream& output, uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        output.put(static_cast<char>((value >> (i * 8)) & 0xFF));
    }
}

bool makeArchive(
    const std::filesystem::path& path,
    unsigned char byte,
    uint64_t frequency,
    unsigned char payload = 0
) {
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        return false;
    }

    output.write("HUF1", 4);
    writeUint16(output, 1);
    output.put(static_cast<char>(byte));
    writeUint64(output, frequency);
    output.put(static_cast<char>(payload));
    return static_cast<bool>(output);
}

void testBitWriterAndReader() {
    std::stringstream stream(std::ios::in | std::ios::out | std::ios::binary);
    {
        BitWriter writer(stream);
        writer.writeCode("10110010");
        writer.writeCode("01");
        writer.finish();
    }

    stream.seekg(0);
    const std::string expected = "1011001001";
    BitReader reader(stream);

    std::string actual;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        bool bit = false;
        if (!reader.readBit(bit)) {
            actual.push_back('x');
        } else {
            actual.push_back(bit ? '1' : '0');
        }
    }

    expect(actual == expected, "BitWriter/BitReader round trip");

    bool extra = false;
    int paddingReads = 0;
    while (reader.readBit(extra) && paddingReads < 8) {
        ++paddingReads;
    }
    expect(paddingReads > 0 && !reader.readBit(extra),
           "BitReader rejects data past end");
}

void testHuffmanTree() {
    uint64_t frequencies[256] = {};
    frequencies['A'] = 5;
    frequencies['B'] = 2;
    frequencies['C'] = 1;
    frequencies['D'] = 1;

    Node* root = buildTree(frequencies);
    expect(root != nullptr, "buildTree creates a non-empty tree");
    if (root == nullptr) {
        return;
    }

    expect(root->frequency == 9, "buildTree combines the correct frequencies");
    expect(root->minByte == 'A', "buildTree sets the parent minimum byte");

    std::string codes[256];
    generateCodes(root, "", codes);

    bool everyLeafHasACode = true;
    for (unsigned char byte : {'A', 'B', 'C', 'D'}) {
        if (codes[byte].empty()) {
            everyLeafHasACode = false;
        }
    }
    expect(everyLeafHasACode, "generateCodes covers all active symbols");
    expect(!codes['A'].empty() && codes['A'].size() <= 3,
           "generateCodes favors the most frequent symbol");

    expect(codes['C'] != codes['D'],
           "generateCodes produces distinct leaf codes");

    uint64_t single[256] = {};
    single[255] = 7;
    Node* singleRoot = buildTree(single);
    std::string singleCodes[256];
    generateCodes(singleRoot, "", singleCodes);
    expect(singleRoot != nullptr && singleRoot->left == nullptr &&
               singleRoot->right == nullptr,
           "buildTree handles a single symbol");
    expect(singleCodes[255] == "0",
           "generateCodes uses 0 for a single-symbol tree");

    freeTree(singleRoot);
    freeTree(root);

    uint64_t empty[256] = {};
    Node* emptyRoot = buildTree(empty);
    expect(emptyRoot == nullptr, "buildTree returns null for empty input");
    freeTree(emptyRoot);
}

void testFileRoundTrips(const TempDirectory& temp) {
    std::vector<unsigned char> text;
    const std::string message = "Hello Huffman compression!\n";
    text.assign(message.begin(), message.end());
    for (int i = 0; i < 100; ++i) {
        text.insert(text.end(), message.begin(), message.end());
    }

    std::vector<unsigned char> empty;
    std::vector<unsigned char> single(4096, 'A');
    std::vector<unsigned char> allBytes;
    allBytes.reserve(256 * 4);
    for (int repeat = 0; repeat < 4; ++repeat) {
        for (int byte = 0; byte < 256; ++byte) {
            allBytes.push_back(static_cast<unsigned char>(byte));
        }
    }

    std::vector<unsigned char> mixed;
    mixed.reserve(5000);
    for (int i = 0; i < 5000; ++i) {
        mixed.push_back(static_cast<unsigned char>((i * 37 + 11) % 256));
    }

    const std::vector<std::pair<std::string, std::vector<unsigned char>>> fixtures = {
        {"text", text},
        {"empty", empty},
        {"single", single},
        {"all_bytes", allBytes},
        {"mixed", mixed}
    };

    for (const auto& fixture : fixtures) {
        const auto input = temp.path / (fixture.first + ".bin");
        const auto compressed = temp.path / (fixture.first + ".huf");
        const auto restored = temp.path / (fixture.first + ".restored");

        expect(writeFile(input, fixture.second),
               "write fixture " + fixture.first);

        expect(compressFile(input.string(), compressed.string()),
               "compress " + fixture.first);

        expect(decompressFile(compressed.string(), restored.string()),
               "decompress " + fixture.first);

        std::vector<unsigned char> restoredBytes;
        const bool readOk = readFile(restored, restoredBytes);
        expect(readOk && restoredBytes == fixture.second,
               "round-trip " + fixture.first);
    }

    const auto allBytesCompressed = temp.path / "all_bytes.huf";
    std::ifstream compressed(allBytesCompressed, std::ios::binary);
    char magic[4];
    compressed.read(magic, 4);
    expect(compressed && std::string(magic, 4) == "HUF1",
           "compressed file has HUF1 signature");
}

void testFailureCases(const TempDirectory& temp) {
    const auto missingInput = temp.path / "missing.bin";
    const auto missingOutput = temp.path / "missing-output.bin";
    expect(!compressFile(missingInput.string(), missingOutput.string()),
           "compress rejects a missing input");

    const auto invalidMagic = temp.path / "invalid-magic.huf";
    std::ofstream invalid(invalidMagic, std::ios::binary);
    invalid.write("XUF1", 4);
    invalid.close();
    expect(!decompressFile(invalidMagic.string(),
                           (temp.path / "invalid-magic.out").string()),
           "decompress rejects invalid magic");

    const auto truncated = temp.path / "truncated.huf";
    std::ofstream truncatedOutput(truncated, std::ios::binary);
    truncatedOutput.write("HU", 2);
    truncatedOutput.close();
    expect(!decompressFile(truncated.string(),
                           (temp.path / "truncated.out").string()),
           "decompress rejects a truncated header");

    const auto missingPayload = temp.path / "missing-payload.huf";
    expect(makeArchive(missingPayload, 'A', 1),
           "create single-symbol archive fixture");
    {
        std::fstream archive(missingPayload,
                             std::ios::in | std::ios::out | std::ios::binary);
        archive.seekp(-1, std::ios::end);
        archive.put(static_cast<char>(0x80));
    }
    expect(!decompressFile(missingPayload.string(),
                           (temp.path / "missing-payload.out").string()),
           "decompress rejects invalid single-symbol payload");

    const auto badOrdering = temp.path / "bad-order.huf";
    std::ofstream bad(badOrdering, std::ios::binary);
    bad.write("HUF1", 4);
    writeUint16(bad, 2);
    bad.put('Z');
    writeUint64(bad, 1);
    bad.put('A');
    writeUint64(bad, 1);
    bad.close();
    expect(!decompressFile(badOrdering.string(),
                           (temp.path / "bad-order.out").string()),
           "decompress rejects unordered frequency entries");

    const auto badOutput = temp.path / "bad-output.huf";
    expect(makeArchive(badOutput, 'A', 1, 0),
           "create valid archive for output failure test");
    const auto impossibleOutput = temp.path / "does-not-exist" / "output.bin";
    expect(!decompressFile(badOutput.string(), impossibleOutput.string()),
           "decompress rejects an unavailable output path");
}

} // namespace

int main() {
    testBitWriterAndReader();
    testHuffmanTree();

    TempDirectory temp;
    testFileRoundTrips(temp);
    testFailureCases(temp);

    std::cout << "\n" << failures << " test(s) failed\n";
    return failures == 0 ? 0 : 1;
}