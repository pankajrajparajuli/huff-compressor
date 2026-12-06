
#include "bit_reader.hpp"

BitReader::BitReader(std::istream& in)
    : input(in),
      buffer(0),
      bitsRemaining(0) {}


bool BitReader::readBit(bool& bit) {

    // Load another byte when the current buffer is empty
    if (bitsRemaining == 0) {

        char ch;

        if (!input.get(ch)) {
            return false;
        }

        buffer = static_cast<uint8_t>(
            static_cast<unsigned char>(ch)
        );

        bitsRemaining = 8;
    }

    // Read the most significant remaining bit
    bit = (buffer & 0x80) != 0;

    // Shift the next bit into the most significant position
    buffer <<= 1;

    bitsRemaining--;

    return true;
}
