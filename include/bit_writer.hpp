#ifndef BIT_WRITER_HPP
#define BIT_WRITER_HPP

#include <cstdint>
#include <ostream>
#include <string>

class BitWriter {

private:
    std::ostream& output;

    uint8_t buffer;
    uint8_t bitCount;

public:
    explicit BitWriter(std::ostream& out);

    void writeBit(bool bit);
    void writeCode(const std::string& code);
    void finish();
};

#endif