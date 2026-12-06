#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <iosfwd>
#include <string>

void encode(const std::string &inFile, const std::string &outFile);
void decode(std::istream &in, std::ostream &out);

#endif
