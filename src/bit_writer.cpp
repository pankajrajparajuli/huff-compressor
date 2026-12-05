#include "bit_writer.hpp"

BitWriter::BitWriter(std::ostream& out)
    : output(out),
      buffer(0),
      bitCount(0) {}


void BitWriter::writeBit(bool bit) {

    // Shift existing bits to the left
    buffer <<= 1;

    // Insert the new bit
    if (bit) {
        buffer |= 1;
    }

    bitCount++;

    // Write when we have collected 8 bits
    if (bitCount == 8) {

        output.put(static_cast<char>(buffer));

        buffer = 0;
        bitCount = 0;
    }
}


void BitWriter::writeCode(const std::string& code) {

    for (char bit : code) {
        writeBit(bit == '1');
    }
}


void BitWriter::finish() {

    // Handle remaining bits
    if (bitCount > 0) {

        // Pad remaining positions with zeros
        buffer <<= (8 - bitCount);

        output.put(static_cast<char>(buffer));

        buffer = 0;
        bitCount = 0;
    }
}