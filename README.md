# Huff

Huff is a command-line file compressor and decompressor using Huffman coding.
It reads and writes files in binary mode, so it supports both text and binary
data.

## Requirements

- Git
- CMake 3.16 or newer
- A C++17 compiler

## Install on macOS

1. Install Apple's command-line developer tools if they are not already
   installed:

   ```sh
   xcode-select --install
   ```

2. Install CMake. If you use Homebrew:

   ```sh
   brew install cmake
   ```

3. Clone the repository and build it:

   ```sh
   git clone https://github.com/pankajrajparajuli/huff-compressor.git
   cd huff-compressor
   cmake -S . -B build
   cmake --build build
   ```

4. Install for your user:

   ```sh
   cmake --install build --prefix "$HOME/.local"
   ```

5. Add the install directory to your PATH if it is not already there:

   ```sh
   echo 'export PATH="$HOME/.local/bin:$PATH"' >> "$HOME/.zshrc"
   source "$HOME/.zshrc"
   ```

## Install on Linux

1. Install Git, CMake, and a C++17 compiler. On Debian or Ubuntu:

   ```sh
   sudo apt update
   sudo apt install -y git cmake build-essential
   ```

   On Fedora:

   ```sh
   sudo dnf install -y git cmake gcc-c++
   ```

2. Clone the repository and build it:

   ```sh
   git clone https://github.com/pankajrajparajuli/huff-compressor.git
   cd huff-compressor
   cmake -S . -B build
   cmake --build build
   ```

3. Install for your user:

   ```sh
   cmake --install build --prefix "$HOME/.local"
   ```

4. Add the install directory to your PATH if it is not already there. For Bash:

   ```sh
   echo 'export PATH="$HOME/.local/bin:$PATH"' >> "$HOME/.bashrc"
   source "$HOME/.bashrc"
   ```

   For Zsh, use `"$HOME/.zshrc"` instead of `"$HOME/.bashrc"`.

## Use Huff

Compress a file:

```sh
huff compress examples/sass.txt sass.huf
```

Decompress it:

```sh
huff decompress sass.huf sass-restored.txt
```

Check that the restored file matches the original:

```sh
cmp examples/sass.txt sass-restored.txt
```

If you have built but not installed Huff, run it from the repository as
`./build/huff` instead of `huff`.

Show the available commands:

```sh
huff --help
```

## Run the tests

From the repository directory:

```sh
ctest --test-dir build --output-on-failure
```

## Uninstall

Remove the installed executable:

```sh
rm "$HOME/.local/bin/huff"
```

If you added the PATH line above and no longer need it, remove that line from
your shell configuration file (`~/.zshrc` or `~/.bashrc`).

## Automated system-wide install

The repository also includes `bootstrap.sh`. Running it checks for build tools,
runs the Makefile test target, and installs Huff under `/usr/local/bin`. It may
install missing build tools and request administrator privileges:

```sh
./bootstrap.sh
```