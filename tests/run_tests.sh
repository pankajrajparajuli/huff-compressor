
#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
COMPRESSOR="$ROOT_DIR/compressor"

TEMP_DIR="$(mktemp -d)"

trap 'rm -rf "$TEMP_DIR"' EXIT

PASS_COUNT=0
FAIL_COUNT=0

# Check that the compressor exists
if [[ ! -x "$COMPRESSOR" ]]; then
    echo "ERROR: compressor executable not found."
    echo "Compile the project first."
    exit 1
fi


# Print successful test
pass() {
    echo "PASS: $1"
    PASS_COUNT=$((PASS_COUNT + 1))
}


# Print failed test
fail() {
    echo "FAIL: $1"
    FAIL_COUNT=$((FAIL_COUNT + 1))
}


# Generate test fixtures
mkdir -p "$TEMP_DIR/fixtures"

python3 - "$TEMP_DIR/fixtures" <<'PY'
import os
import sys

directory = sys.argv[1]

# Normal text
with open(os.path.join(directory, "text.txt"), "wb") as f:
    f.write(b"Hello Huffman compression!\n" * 100)

# Empty file
open(os.path.join(directory, "empty.bin"), "wb").close()

# Single repeated character
with open(os.path.join(directory, "single.bin"), "wb") as f:
    f.write(b"A" * 4096)

# All possible byte values
with open(os.path.join(directory, "all_bytes.bin"), "wb") as f:
    f.write(bytes(range(256)) * 4)

# Mixed binary data
with open(os.path.join(directory, "mixed.bin"), "wb") as f:
    f.write(bytes((i * 37 + 11) % 256 for i in range(5000)))

PY


echo ""
echo "================================"
echo "     HUFFMAN TEST SUITE"
echo "================================"
echo ""


# Run compression and decompression round-trip tests
for input_file in "$TEMP_DIR"/fixtures/*; do

    filename="$(basename "$input_file")"

    compressed="$TEMP_DIR/$filename.huf"
    restored="$TEMP_DIR/$filename.restored"

    if "$COMPRESSOR" compress "$input_file" "$compressed" \
        >/dev/null 2>&1 &&
       "$COMPRESSOR" decompress "$compressed" "$restored" \
        >/dev/null 2>&1 &&
       cmp -s "$input_file" "$restored"; then

        pass "Round trip: $filename"

    else

        fail "Round trip: $filename"

    fi

done


# Create malformed compressed files
python3 - "$TEMP_DIR" <<'PY'
import os
import sys

directory = sys.argv[1]

source = os.path.join(directory, "all_bytes.bin.huf")

with open(source, "rb") as f:
    data = f.read()

# Invalid magic signature
corrupt = bytearray(data)
corrupt[0] ^= 0xFF

with open(os.path.join(directory, "invalid_magic.huf"), "wb") as f:
    f.write(corrupt)

# Truncated header
with open(os.path.join(directory, "truncated_header.huf"), "wb") as f:
    f.write(data[:5])

# Header without encoded payload
header_size = 4 + 2 + (256 * 9)

with open(os.path.join(directory, "missing_payload.huf"), "wb") as f:
    f.write(data[:header_size])

PY


# Test that invalid files are rejected
expect_failure() {

    name="$1"
    input="$2"
    output="$3"

    if "$COMPRESSOR" decompress "$input" "$output" \
        >/dev/null 2>&1; then

        fail "$name"

    else

        pass "$name"

    fi
}


expect_failure \
    "Reject invalid magic signature" \
    "$TEMP_DIR/invalid_magic.huf" \
    "$TEMP_DIR/invalid_magic.out"

expect_failure \
    "Reject truncated header" \
    "$TEMP_DIR/truncated_header.huf" \
    "$TEMP_DIR/truncated_header.out"

expect_failure \
    "Reject missing payload" \
    "$TEMP_DIR/missing_payload.huf" \
    "$TEMP_DIR/missing_payload.out"


# Final summary
echo ""
echo "================================"
echo "          TEST SUMMARY"
echo "================================"

echo "Passed: $PASS_COUNT"
echo "Failed: $FAIL_COUNT"

echo ""

if [[ "$FAIL_COUNT" -eq 0 ]]; then
    echo "ALL TESTS PASSED!"
    exit 0
else
    echo "SOME TESTS FAILED!"
    exit 1
fi
