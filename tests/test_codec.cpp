#include "codec.hpp"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

#define EXPECT_TRUE(cond) do { \
    if (!(cond)) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ \
                  << " expected true: " << #cond << "\n"; \
        ++g_failures; \
    } \
} while (0)

#define EXPECT_FALSE(cond) do { \
    if ((cond)) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ \
                  << " expected false: " << #cond << "\n"; \
        ++g_failures; \
    } \
} while (0)

#define EXPECT_EQ(a, b) do { \
    if (!((a) == (b))) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ \
                  << " expected equal: " << #a << " vs " << #b << "\n"; \
        ++g_failures; \
    } \
} while (0)

void writeBytes(const fs::path& path, const std::vector<uint8_t>& data) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size()));
    out.flush();
}

std::vector<uint8_t> readBytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),
                                std::istreambuf_iterator<char>());
}

std::vector<uint8_t> makeBytes(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

void testEmptyFileRoundTrip(const fs::path& dir) {
    const fs::path input = dir / "empty.txt";
    const fs::path huf   = dir / "empty.huf";
    const fs::path out   = dir / "empty_restored.txt";

    const std::vector<uint8_t> orig{};
    writeBytes(input, orig);

    EXPECT_TRUE(compressFile(input.string(), huf.string()));
    EXPECT_TRUE(fs::exists(huf));
    EXPECT_TRUE(decompressFile(huf.string(), out.string()));
    EXPECT_EQ(readBytes(out), orig);
}

void testSingleByteRepeatedRoundTrip(const fs::path& dir) {
    const fs::path input = dir / "repeated.bin";
    const fs::path huf   = dir / "repeated.huf";
    const fs::path out   = dir / "repeated_restored.bin";

    const std::vector<uint8_t> orig(1024, static_cast<uint8_t>('A'));
    writeBytes(input, orig);

    EXPECT_TRUE(compressFile(input.string(), huf.string()));
    EXPECT_TRUE(decompressFile(huf.string(), out.string()));
    EXPECT_EQ(readBytes(out), orig);
}

void testAllByteValuesAndRandomData(const fs::path& dir) {
    const fs::path input = dir / "all_bytes.dat";
    const fs::path huf   = dir / "all_bytes.huf";
    const fs::path out   = dir / "all_bytes_restored.dat";

    std::vector<uint8_t> orig;
    orig.reserve(65536);
    for (int v = 0; v < 256; ++v) {
        orig.push_back(static_cast<uint8_t>(v));
    }

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, 255);
    while (orig.size() < 65536) {
        orig.push_back(static_cast<uint8_t>(dist(rng)));
    }

    writeBytes(input, orig);

    EXPECT_TRUE(compressFile(input.string(), huf.string()));
    EXPECT_TRUE(decompressFile(huf.string(), out.string()));
    EXPECT_EQ(readBytes(out), orig);
}

void testAutoExtensionRestore(const fs::path& dir) {
    const fs::path input = dir / "notes.txt";
    const fs::path huf   = dir / "notes.huf";
    const fs::path expectedRestored = dir / "notes.txt";

    const std::vector<uint8_t> orig = makeBytes("Hello Huffman round-trip!\n");
    writeBytes(input, orig);

    EXPECT_TRUE(compressFile(input.string(), huf.string()));
    fs::remove(input);
    EXPECT_FALSE(fs::exists(input));

    // Empty outputPath triggers extension restoration from header
    EXPECT_TRUE(decompressFile(huf.string(), ""));
    EXPECT_TRUE(fs::exists(expectedRestored));
    EXPECT_EQ(readBytes(expectedRestored), orig);
}

void testCorruptedInputs(const fs::path& dir) {
    // 1. Wrong magic bytes
    {
        const fs::path bad = dir / "bad_magic.huf";
        const fs::path out = dir / "bad_magic_out.bin";
        writeBytes(bad, makeBytes("NOPE\x00\x00\x00"));
        EXPECT_FALSE(decompressFile(bad.string(), out.string()));
    }

    // 2. Truncated header
    {
        const fs::path trunc = dir / "truncated.huf";
        const fs::path out   = dir / "truncated_out.bin";
        writeBytes(trunc, makeBytes("HUF1\x04.tx"));
        EXPECT_FALSE(decompressFile(trunc.string(), out.string()));
    }

    // 3. Missing input file
    {
        const fs::path missing = dir / "does_not_exist.huf";
        const fs::path out     = dir / "missing_out.bin";
        EXPECT_FALSE(decompressFile(missing.string(), out.string()));
    }
}

} // namespace

int main() {
    const fs::path tmpDir = fs::temp_directory_path() / "huff_codec_tests";
    fs::remove_all(tmpDir);
    fs::create_directories(tmpDir);

    testEmptyFileRoundTrip(tmpDir);
    testSingleByteRepeatedRoundTrip(tmpDir);
    testAllByteValuesAndRandomData(tmpDir);
    testAutoExtensionRestore(tmpDir);
    testCorruptedInputs(tmpDir);

    fs::remove_all(tmpDir);

    if (g_failures > 0) {
        std::cerr << g_failures << " test assertion(s) failed.\n";
        return 1;
    }

    std::cout << "All codec tests passed!\n";
    return 0;
}