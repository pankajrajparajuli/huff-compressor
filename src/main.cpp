
// #include <iostream>
// #include <fstream>

// int main() {
//     // Open the sample file
//     std::ifstream file("examples/sass.txt", std::ios::binary);
//     // Create an output file stream to write the copied content
//     std::ofstream output("examples/copy.txt", std::ios::binary);
//     // Check if file opened successfully
//     if (!file.is_open()) {
//         std::cerr << "Error: Could not open file\n";
//         return 1;
//     }

//     char byte;
//     int count = 0;
//     int frequency[256] = {};

//     // Read one byte at a time
//     while (file.get(byte)) {

//         unsigned char value = static_cast<unsigned char>(byte);

//         // // test 1 also printing charcters
//         // // this line prints characters, but it may not be visible for non-printable characters
//         // std::cout << value << ':' << frequency[value] << '\n';
//         output.put(byte);


//         // // // this mf line prints the integer value of the byte, which is more reliable for non-printable characters
//         // // std::cout << static_cast<int>(value) << '\n';

//         frequency[value]++;
//         count++;
//     }

//     for (int i = 0; i < 256; i++) {
//     if (frequency[i] > 0) {             // Print character and frequency
//         std::cout << static_cast<char>(i)
//             << ':' << frequency[i] << '\n';
        
//         }
//     }


//     std::cout << "Total bytes: " << count << '\n';
//     file.close();

//     return 0;
// }


// #include <iostream>
// #include "huffman.hpp"

// int main() {

//     Node* node = new Node('a', 5);

//     std::cout << "Character: " << node->byte << '\n';
//     std::cout << "Frequency: " << node->frequency << '\n';

//     delete node;

//     return 0;
// }


// #include <iostream>
// #include "huffman.hpp"

// int main() {

//     std::priority_queue<
//         Node*,
//         std::vector<Node*>,
//         Compare
//     > pq;

//     pq.push(new Node('a', 5));
//     pq.push(new Node('b', 2));
//     pq.push(new Node('c', 1));
//     pq.push(new Node('d', 4));

//     while (!pq.empty()) {

//         Node* current = pq.top();
//         pq.pop();

//         std::cout << current->byte
//                   << " : "
//                   << current->frequency
//                   << '\n';

//         delete current;
//     }

//     return 0;
// }


#include "bit_writer.hpp"

#include <fstream>

int main() {

    std::ofstream file("test.bin", std::ios::binary);

    BitWriter writer(file);

    writer.writeCode("101");

    writer.finish();

    file.close();

    return 0;
}