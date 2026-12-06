# hzip

A small C++ program that compresses files with Huffman coding.

## Build

Use CMake and a C++17 compiler.

```sh
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

The executable is in the build directory, or in `build/Release` with a multi-config generator such as Visual Studio.

## Usage

```sh
hzip compress test.txt test.hzip
hzip decompress test.hzip restored.txt
```

Run these commands from the directory containing `test.txt` with `hzip` on your PATH, or give the path to the executable. Choose a new output filename for each command.

Archives store the original byte frequencies so the decoder can rebuild the same Huffman tree. The stored frequencies add some overhead, so small files can grow.
