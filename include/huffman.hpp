#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>

struct Node {
    unsigned char byte;
    uint64_t frequency;

    Node* left;
    Node* right;

    
    Node(unsigned char b, uint64_t f)
    : byte(b),
      frequency(f),
      left(nullptr),
      right(nullptr) {}
};
#endif
