#include "huffman.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <queue>
#include <stdexcept>

namespace
{
using Frequencies = std::map<unsigned char, std::uint64_t>;
using CodeTable = std::array<std::string, 256>;

struct Node;
using NodePtr = std::shared_ptr<Node>;

struct Node
{
  unsigned char ch;
  std::uint64_t freq;
  NodePtr left;
  NodePtr right;

  Node(unsigned char c, std::uint64_t f) : ch(c), freq(f) {}
};

struct Compare
{
  bool operator()(const NodePtr &a, const NodePtr &b) const
  {
    if (a->freq != b->freq)
      return a->freq > b->freq;
    return a->ch > b->ch;
  }
};

Frequencies getFrequency(std::istream &file)
{
  Frequencies freq;

  char ch;
  while (file.get(ch))
  {
    freq[static_cast<unsigned char>(ch)]++;
  }

  if (file.bad() || !file.eof())
    throw std::runtime_error("could not read input file");
  return freq;
}

NodePtr buildTree(const Frequencies &freq)
{
  std::priority_queue<NodePtr, std::vector<NodePtr>, Compare> pq;
  for (const auto &pair : freq)
  {
    pq.push(std::make_shared<Node>(pair.first, pair.second));
  }

  while (pq.size() > 1)
  {
    auto first = pq.top();
    pq.pop();
    auto second = pq.top();
    pq.pop();
    // Break frequency ties by the lowest byte in each subtree.
    auto lowest = std::min(first->ch, second->ch);
    auto parent = std::make_shared<Node>(lowest, first->freq + second->freq);
    parent->left = first;
    parent->right = second;
    pq.push(parent);
  }

  return pq.empty() ? nullptr : pq.top();
}

void generateCodes(const NodePtr &node, const std::string &code, CodeTable &table)
{
  if (!node)
    return;
  if (!node->left && !node->right)
  {
    table[node->ch] = code;
    return;
  }
  generateCodes(node->left, code + "0", table);
  generateCodes(node->right, code + "1", table);
}

void writeNumber(std::ostream &out, std::uint64_t value, int bytes)
{
  for (int i = 0; i < bytes; i++)
  {
    out.put(static_cast<char>(value & 0xff));
    value >>= 8;
  }
}

void writeHeader(std::ostream &out, const Frequencies &freq)
{
  out.write("HZIP\1", 5);
  writeNumber(out, freq.size(), 2);
  for (const auto &[byte, count] : freq)
  {
    out.put(static_cast<char>(byte));
    writeNumber(out, count, 8);
  }
}
}

void encode(const std::string &inFile, const std::string &outFile)
{
  std::ifstream file(inFile, std::ios::binary);
  if (!file)
    throw std::runtime_error("could not open input file");

  if (std::filesystem::exists(outFile) && std::filesystem::equivalent(inFile, outFile))
    throw std::runtime_error("input and output are the same file");

  auto freq = getFrequency(file);
  CodeTable table;
  generateCodes(buildTree(freq), "", table);

  file.clear();
  file.seekg(0);
  if (!file)
    throw std::runtime_error("could not rewind input file");

  std::ofstream out(outFile, std::ios::binary);
  if (!out)
    throw std::runtime_error("could not open output file");
  out.exceptions(std::ios::failbit | std::ios::badbit);
  writeHeader(out, freq);

  char ch;
  int buffer{};
  int bitCount{};

  while (file.get(ch))
  {
    auto byte = static_cast<unsigned char>(ch);
    auto &remaining = freq[byte];
    if (remaining == 0)
      throw std::runtime_error("input file changed during compression");
    remaining--;

    for (char bit : table[byte])
    {
      buffer = (buffer << 1) | (bit - '0');
      bitCount++;
      if (bitCount == 8)
      {
        out.put(static_cast<char>(buffer));
        buffer = 0;
        bitCount = 0;
      }
    }
  }
  if (file.bad() || !file.eof())
    throw std::runtime_error("could not read input file");
  for (const auto &entry : freq)
  {
    if (entry.second != 0)
      throw std::runtime_error("input file changed during compression");
  }

  if (bitCount > 0)
  {
    buffer = buffer << (8 - bitCount);
    out.put(static_cast<char>(buffer));
  }
  out.close();
}
