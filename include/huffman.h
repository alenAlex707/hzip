#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <iosfwd>

void encode(std::istream &in, std::ostream &out);
void decode(std::istream &in, std::ostream &out);

#endif
