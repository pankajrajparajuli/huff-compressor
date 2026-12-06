#!/usr/bin/env bash
set -euo pipefail

has_cpp17() {
    for compiler in g++ clang++; do
        if command -v "$compiler" >/dev/null 2>&1; then
            if printf 'int main() { return 0; }\n' | "$compiler" -std=c++17 -x c++ - -o /dev/null >/dev/null 2>&1; then
                return 0
            fi
        fi
    done
    return 1
}

run_privileged() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif command -v sudo >/dev/null 2>&1; then
        sudo "$@"
    else
        echo "Error: root privileges or 'sudo' required to run: $*" >&2
        exit 1
    fi
}

install_build_tools() {
    echo "Installing build tools (make + C++17 compiler)..."

    if command -v apt-get >/dev/null 2>&1; then
        run_privileged apt-get update
        run_privileged apt-get install -y build-essential make
    elif command -v dnf >/dev/null 2>&1; then
        run_privileged dnf install -y gcc-c++ make
    elif command -v pacman >/dev/null 2>&1; then
        run_privileged pacman -Sy --noconfirm base-devel
    elif command -v apk >/dev/null 2>&1; then
        run_privileged apk add --no-cache g++ make musl-dev
    elif command -v brew >/dev/null 2>&1; then
        brew install gcc make
    elif [ "$(uname -s)" = "Darwin" ] && command -v xcode-select >/dev/null 2>&1; then
        echo "Triggering Xcode Command Line Tools installation..."
        xcode-select --install || true
        echo "Re-run ./bootstrap.sh once Xcode Command Line Tools finish installing."
        exit 1
    else
        echo "Unsupported platform/package manager. Please install 'make' and a C++17 compiler (g++ or clang++) manually." >&2
        exit 1
    fi
}

if ! command -v make >/dev/null 2>&1 || ! has_cpp17; then
    install_build_tools
fi

echo "Running test suite..."
make test

echo "Installing huff system-wide..."
make install

echo "Done! Verify with: huff --version"