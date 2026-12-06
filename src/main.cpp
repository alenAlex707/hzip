#include <iostream>
#include <exception>
#include "huffman.h"

int main()
{
  try
  {
    encode("../test.txt", "../outputest.txt");
  }
  catch (const std::exception &error)
  {
    std::cerr << "hzip: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
