
#ifndef BIT_READER_HPP
#define BIT_READER_HPP

#include <cstdint>
#include <istream>

class BitReader {

private:
    std::istream& input;
    uint8_t buffer;
    uint8_t bitsRemaining;

public:
    explicit BitReader(std::istream& in);

    bool readBit(bool& bit);
};

#endif
