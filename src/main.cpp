#include "huffman.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace
{
void usage(std::ostream &out)
{
  out << "Usage: hzip compress <input> <archive>\n"
      << "       hzip decompress <archive> <output>\n";
}

void checkOutput(const fs::path &output)
{
  if (fs::symlink_status(output).type() != fs::file_type::not_found)
    throw std::runtime_error("output already exists");
}

void run(const std::string &command, const fs::path &input, const fs::path &output)
{
  std::ifstream in(input, std::ios::binary);
  if (!in)
    throw std::runtime_error("could not open input file");
  checkOutput(output);

  auto tempDir = output;
  tempDir += ".hzip-tmp";
  const auto tempFile = tempDir / "output";
  if (!fs::create_directory(tempDir))
    throw std::runtime_error("could not create temporary output directory");

  std::error_code cleanupError;
  try
  {
    std::ofstream out(tempFile, std::ios::binary);
    if (!out)
      throw std::runtime_error("could not open output file");
    out.exceptions(std::ios::failbit | std::ios::badbit);

    if (command == "compress")
      encode(in, out);
    else
      decode(in, out);

    out.close();
    checkOutput(output);
    fs::rename(tempFile, output);
  }
  catch (...)
  {
    fs::remove(tempFile, cleanupError);
    fs::remove(tempDir, cleanupError);
    throw;
  }
  fs::remove(tempDir, cleanupError);
}
}

int main(int argc, char *argv[])
{
  if (argc == 2 && std::string(argv[1]) == "--help")
  {
    usage(std::cout);
    return 0;
  }
  if (argc != 4)
  {
    usage(std::cerr);
    return 1;
  }

  std::string command = argv[1];
  if (command != "compress" && command != "decompress")
  {
    usage(std::cerr);
    return 1;
  }

  try
  {
    run(command, argv[2], argv[3]);
  }
  catch (const std::exception &error)
  {
    std::cerr << "hzip: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
