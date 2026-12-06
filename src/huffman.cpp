
#include "huffman.hpp"

#include <queue>
#include <vector>

void generateCodes(
    const Node* root,
    std::string code,
    std::string codes[256]
) {

    // 1. Base case
    if (root == nullptr) {
        return;
    }

    // 2. Check if leaf node
    if (root->left == nullptr && root->right == nullptr) {

        if (code.empty()) {
            code = "0";
        }

        codes[root->byte] = code;
        return;
    }

    // 3. Traverse left
    generateCodes(root->left, code + "0", codes);

    // 4. Traverse right
    generateCodes(root->right, code + "1", codes);
}


Node* buildTree(const uint64_t freq[256]) {

    // 1. Create priority queue
    std::priority_queue<
        Node*,
        std::vector<Node*>,
        Compare
    > pq;

    // 2. Insert leaf nodes
    for (int i = 0; i < 256; i++) {

        if (freq[i] == 0) {
            continue;
        }

        Node* node = new Node(
            static_cast<unsigned char>(i),
            freq[i]
        );

        pq.push(node);
    }

    // 3. Combine the two smallest nodes
    while (pq.size() > 1) {

        Node* left = pq.top();
        pq.pop();

        Node* right = pq.top();
        pq.pop();

        Node* parent = new Node(left, right);

        pq.push(parent);
    }

    // 4. Return root
    if (pq.empty()) {
        return nullptr;
    }

    return pq.top();
}


// 5. Free Huffman tree
void freeTree(Node* root) {

    if (root == nullptr) {
        return;
    }

    freeTree(root->left);
    freeTree(root->right);

    delete root;
}
