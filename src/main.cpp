
#include <iostream>
#include <fstream>

int main() {

    // Open the sample file
    std::ifstream file("examples/sass.txt", std::ios::binary);

    // Check if file opened successfully
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file\n";
        return 1;
    }

    char byte;
    int count = 0;
    int frequency[256] = {};

    // Read one byte at a time
    while (file.get(byte)) {

        unsigned char value = static_cast<unsigned char>(byte);

        // test 1 also printing charcters
        // this line prints characters, but it may not be visible for non-printable characters
        std::cout << value << '\n';

        // this mf line prints the integer value of the byte, which is more reliable for non-printable characters
        std::cout << static_cast<int>(value) << '\n';

        count++;
    }

    std::cout << "Total bytes: " << count << '\n';

    file.close();

    return 0;
}
