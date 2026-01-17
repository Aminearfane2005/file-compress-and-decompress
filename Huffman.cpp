/*
HuffmanProject.cpp

Student-style single-file implementation of Huffman compression + decompression
that matches the given project objectives:

Features implemented:
1. File Compression: compressFile(...) reads input file, computes frequencies,
   builds Huffman tree, generates codes, writes compressed file with encoding table.
2. File Decompression: decompressFile(...) reads compressed file, rebuilds tree,
   decodes and writes original file.
3. Frequency Analysis: countFrequencies(...) prints/returns frequencies.
4. Tree Visualization: printTree(...) prints the Huffman tree structure (optional).
5. Compression Statistics: printCompressionStats(...) prints ratio & efficiency.

Build:
  g++ -std=c++17 -O2 -Wall HuffmanProject.cpp -o huffman

Usage:
  ./huffman input.txt compressed.bin output.txt report.txt [--show-tree]
  - input.txt: source file to compress
  - compressed.bin: output compressed file
  - output.txt: (optional) file to write decompressed content (if omitted, decompression is skipped)
  - report.txt: (optional) file to write compression report (defaults to report.txt if omitted)
  - --show-tree: (optional) after building tree, print tree structure and codes to stdout

Notes:
- This implementation uses a simple integer-based header:
    int uniqueChars;
    for each unique: unsigned char symbol; int frequency;
    int totalChars;
  The decompressor expects that same layout.
- The implementation is intentionally straightforward and avoids STL containers
  (uses arrays and simple heap) to match a typical second-year CS project style.
*/


#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <iomanip>

using namespace std;

const int MAXCODELEN = 100;

// ----------------- Basic helpers & KVpair -----------------
template <typename Key, typename Elem>
class KVpair {
private:
    Key k;
    Elem e;
public:
    KVpair() {}
    KVpair(Key kval, Elem eval) : k(kval), e(eval) {}
    KVpair(const KVpair& o) : k(o.k), e(o.e) {}
    void operator=(const KVpair& o) { k = o.k; e = o.e; }
    Key key() const { return k; }
    void setKey(Key ink) { k = ink; }
    Elem value() const { return e; }
};

// ----------------- Huffman node & tree types -----------------
template <typename E>
class HuffNode {
public:
    virtual ~HuffNode() {}
    virtual int weight() const = 0;
    virtual bool isLeaf() const = 0;
    virtual HuffNode<E>* left() const = 0;
    virtual HuffNode<E>* right() const = 0;
};

template <typename Elem>
class LeafNode : public HuffNode<Elem> {
private:
    KVpair<int, Elem>* it;
public:
    LeafNode(const Elem& val, int freq) { it = new KVpair<int, Elem>(freq, val); }
    ~LeafNode() { delete it; }
    int weight() const override { return it->key(); }
    KVpair<int, Elem>* val() const { return it; }
    bool isLeaf() const override { return true; }
    HuffNode<Elem>* left() const override { return nullptr; }
    HuffNode<Elem>* right() const override { return nullptr; }
};

template <typename E>
class IntlNode : public HuffNode<E> {
private:
    HuffNode<E>* lc;
    HuffNode<E>* rc;
    int wgt;
public:
    IntlNode(HuffNode<E>* l, HuffNode<E>* r) : lc(l), rc(r) {
        wgt = 0;
        if (l) wgt += l->weight();
        if (r) wgt += r->weight();
    }
    ~IntlNode() {}
    int weight() const override { return wgt; }
    bool isLeaf() const override { return false; }
    HuffNode<E>* left() const override { return lc; }
    HuffNode<E>* right() const override { return rc; }
    void setLeft(HuffNode<E>* b) { lc = b; }
    void setRight(HuffNode<E>* b) { rc = b; }
};

template <typename E>
class HuffTree {
private:
    HuffNode<E>* Root;
public:
    HuffTree(const E& val, int freq) { Root = new LeafNode<E>(val, freq); }
    HuffTree(HuffTree<E>* l, HuffTree<E>* r) { Root = new IntlNode<E>(l->root(), r->root()); }
    ~HuffTree() {}
    HuffNode<E>* root() const { return Root; }
    int weight() const { return Root ? Root->weight() : 0; }
};

// ----------------- Simple min-heap (array-based) -----------------
template<typename E>
class Mincompare {
public:
    static bool prior(const E& a, const E& b) { return a < b; }
};

template<typename E, typename Comp = Mincompare<E>>
class heap {
private:
    E* Heap;
    int maxSize;
    int n;
    void swapElems(int i, int j) { E tmp = Heap[i]; Heap[i] = Heap[j]; Heap[j] = tmp; }
    int parent(int pos) const { return (pos - 1) / 2; }
    int leftChild(int pos) const { return 2*pos + 1; }
    int rightChild(int pos) const { return 2*pos + 2; }
    bool isLeaf(int pos) const { return (pos >= n/2) && (pos < n); }
    void siftdown(int pos) {
        while (!isLeaf(pos)) {
            int j = leftChild(pos);
            int r = rightChild(pos);
            if ((r < n) && Comp::prior(Heap[r], Heap[j])) j = r;
            if (!Comp::prior(Heap[j], Heap[pos])) return;
            swapElems(pos, j);
            pos = j;
        }
    }
public:
    heap(int capacity) : maxSize(capacity), n(0) { Heap = new E[maxSize]; }
    heap(E* arr, int num, int capacity) : Heap(arr), maxSize(capacity), n(num) {
        for (int i = n/2 - 1; i >= 0; --i) siftdown(i);
    }
    ~heap() { delete[] Heap; }
    int size() const { return n; }
    bool isEmpty() const { return n == 0; }
    void insert(const E& value) {
        if (n >= maxSize) return;
        Heap[n] = value;
        int curr = n++;
        while (curr > 0 && Comp::prior(Heap[curr], Heap[parent(curr)])) {
            swapElems(curr, parent(curr));
            curr = parent(curr);
        }
    }
    E removeFirst() {
        if (n <= 0) return E();
        swapElems(0, n-1);
        n--;
        if (n > 0) siftdown(0);
        return Heap[n];
    }
};

// comparator for HuffTree pointers
class minTreeComp {
public:
    static bool prior(HuffTree<char>* x, HuffTree<char>* y) {
        if (!x || !y) return false;
        return x->weight() < y->weight();
    }
};

// ----------------- Code table (array-based) -----------------
template <typename Elem>
class CodeTable {
private:
    Elem* obs;
    char** codes;
    int currsize;
    int maxsize;
public:
    CodeTable(int size) : currsize(0), maxsize(size) {
        obs = new Elem[size];
        codes = new char*[size];
        for (int i = 0; i < size; ++i) {
            codes[i] = new char[MAXCODELEN + 1];
            codes[i][0] = '\0';
        }
    }
    ~CodeTable() {
        for (int i = 0; i < maxsize; ++i) delete[] codes[i];
        delete[] codes;
        delete[] obs;
    }
    void addobject(const Elem& obj) { if (currsize < maxsize) obs[currsize++] = obj; }
    char* getcode(const Elem& obj) {
        for (int i = 0; i < currsize; ++i) if (obj == obs[i]) return codes[i];
        return nullptr;
    }
    void setcode(const Elem& obj, const char* code) {
        for (int i = 0; i < currsize; ++i) {
            if (obj == obs[i]) {
                strncpy(codes[i], code, MAXCODELEN);
                codes[i][MAXCODELEN] = '\0';
                return;
            }
        }
    }
};

// ----------------- Bit writer/reader -----------------
class BitWriter {
private:
    ofstream& outFile;
    unsigned char buffer;
    int bitCount;
public:
    BitWriter(ofstream& file) : outFile(file), buffer(0), bitCount(0) {}
    void writeBit(int bit) {
        buffer = (buffer << 1) | (bit & 1);
        ++bitCount;
        if (bitCount == 8) { outFile.put((char)buffer); buffer = 0; bitCount = 0; }
    }
    void writeCode(const char* code) {
        for (int i = 0; code[i] != '\0'; ++i) writeBit(code[i] - '0');
    }
    void flush() {
        if (bitCount > 0) { buffer <<= (8 - bitCount); outFile.put((char)buffer); buffer = 0; bitCount = 0; }
    }
    ~BitWriter() { flush(); }
};

class BitReader {
private:
    ifstream& inFile;
    unsigned char buffer;
    int bitCount;
    bool eof;
public:
    BitReader(ifstream& file) : inFile(file), buffer(0), bitCount(8), eof(false) {}
    int readBit() {
        if (bitCount == 8) {
            if (!inFile.get((char&)buffer)) { eof = true; return -1; }
            bitCount = 0;
        }
        int bit = (buffer >> (7 - bitCount)) & 1;
        ++bitCount;
        return bit;
    }
    bool isEOF() const { return eof; }
};

// ----------------- Delete helpers -----------------
template <typename Elem>
void deleteHuffHelp(HuffNode<Elem>* root) {
    if (!root) return;
    if (!root->isLeaf()) {
        deleteHuffHelp(root->left());
        deleteHuffHelp(root->right());
    }
    delete root;
}

template <typename Elem>
void deleteHuff(HuffTree<Elem>* tree) {
    if (!tree) return;
    deleteHuffHelp(tree->root());
    delete tree;
}

// ----------------- Build codes & print tree -----------------
void buildcode(HuffNode<char>* root, CodeTable<char>* ct, char* prefix, int level, double& total) {
    if (!root) return;
    if (root->isLeaf()) {
        char value = (((LeafNode<char>*)root)->val())->value();
        prefix[level] = '\0';
        ct->setcode(value, prefix);
        total += level * root->weight();
        // Print mapping
        if (value >= 32 && value <= 126) {
            cout << "'" << value << "'\t" << prefix << " (freq=" << root->weight() << ")\n";
        } else {
            cout << "char(" << (int)(unsigned char)value << ")\t" << prefix << " (freq=" << root->weight() << ")\n";
        }
    } else {
        if (level >= MAXCODELEN) { cout << "Warning: code length exceeded\n"; return; }
        if (root->left()) {
            prefix[level] = '0';
            buildcode(root->left(), ct, prefix, level + 1, total);
        }
        if (root->right()) {
            prefix[level] = '1';
            buildcode(root->right(), ct, prefix, level + 1, total);
        }
    }
}

void printTree(HuffNode<char>* node, int depth = 0) {
    if (!node) return;
    for (int i = 0; i < depth; ++i) cout << "  ";
    if (node->isLeaf()) {
        char v = (((LeafNode<char>*)node)->val())->value();
        if (v >= 32 && v <= 126) cout << "Leaf '" << v << "' (freq=" << node->weight() << ")\n";
        else cout << "Leaf char(" << (int)(unsigned char)v << ") (freq=" << node->weight() << ")\n";
    } else {
        cout << "Node (freq=" << node->weight() << ")\n";
        printTree(node->left(), depth + 1);
        printTree(node->right(), depth + 1);
    }
}

// ----------------- Frequency analysis -----------------
void countFrequencies(const string& filename, int freq[256]) {
    for (int i = 0; i < 256; ++i) freq[i] = 0;
    ifstream file(filename, ios::binary);
    if (!file) {
        cerr << "Error opening file: " << filename << "\n";
        return;
    }
    char ch;
    while (file.get(ch)) freq[(unsigned char)ch]++;
    file.close();
}

void printFrequencies(const int freq[256], ostream& os) {
    os << "Character frequencies (non-zero):\n";
    for (int i = 0; i < 256; ++i) {
        if (freq[i] > 0) {
            if (i >= 32 && i <= 126) os << "'" << (char)i << "': " << freq[i] << "\n";
            else os << "char(" << i << "): " << freq[i] << "\n";
        }
    }
}

// ----------------- Build Huffman tree using heap (O(n log n)) -----------------
template <typename Elem>
HuffTree<Elem>* buildHuff(heap<HuffTree<Elem>*, minTreeComp>* forest) {
    if (forest->isEmpty()) return nullptr;
    while (forest->size() > 1) {
        HuffTree<Elem>* t1 = forest->removeFirst();
        HuffTree<Elem>* t2 = forest->removeFirst();
        HuffTree<Elem>* merged = new HuffTree<Elem>(t1, t2);
        // delete wrapper objects (they do not free nodes)
        delete t1;
        delete t2;
        forest->insert(merged);
    }
    HuffTree<Elem>* finalTree = forest->removeFirst();
    return finalTree;
}

// ----------------- CompressionResult -----------------
struct CompressionResult {
    double avgCodeLength;
    int totalWeight;
    CompressionResult() : avgCodeLength(0.0), totalWeight(0) {}
    CompressionResult(double avg, int weight) : avgCodeLength(avg), totalWeight(weight) {}
};

// ----------------- Compression statistics -----------------
void printCompressionStats(const string& originalFile,
                           const string& compressedFile,
                           double avgCodeLength,
                           ostream& os) {
    ifstream original(originalFile, ios::binary | ios::ate);
    if (!original) { os << "Error: Cannot find original file!\n"; return; }
    long long originalSize = static_cast<long long>(original.tellg());
    original.close();

    ifstream compressed(compressedFile, ios::binary | ios::ate);
    if (!compressed) { os << "Error: Cannot find compressed file!\n"; return; }
    long long compressedSize = static_cast<long long>(compressed.tellg());
    compressed.close();

    if (originalSize == 0) { os << "Original file empty\n"; return; }

    double ratio = static_cast<double>(compressedSize) / static_cast<double>(originalSize);
    os << "\n=== COMPRESSION REPORT ===\n";
    os << "Original file: " << originalSize << " bytes\n";
    os << "Compressed file: " << compressedSize << " bytes\n";
    os << fixed << setprecision(2);
    if (ratio < 1.0) {
        os << "Saved: " << (1.0 - ratio) * 100.0 << "%\n";
    } else if (ratio > 1.0) {
        os << "File larger by: " << (ratio - 1.0) * 100.0 << "%\n";
    } else {
        os << "Same size\n";
    }
    os << "Average code length: " << avgCodeLength << " bits/char\n";
    os.unsetf(std::ios_base::floatfield);
}

// ----------------- Compression -----------------
CompressionResult compressFile(const string& inputFile, const string& outputFile, bool showTree = false) {
    int freq[256];
    countFrequencies(inputFile, freq);

    int totalChars = 0;
    for (int i = 0; i < 256; ++i) totalChars += freq[i];
    if (totalChars == 0) { cerr << "Error: Input file is empty.\n"; return CompressionResult(); }

    // Build initial forest
    const int MAX_TREES = 256;
    heap<HuffTree<char>*, minTreeComp> forest(MAX_TREES);
    CodeTable<char> codeTable(256);

    for (int i = 0; i < 256; ++i) {
        if (freq[i] > 0) {
            char c = static_cast<char>(i);
            HuffTree<char>* t = new HuffTree<char>(c, freq[i]);
            forest.insert(t);
            codeTable.addobject(c);
        }
    }

    // If only one symbol, create dummy leaf to ensure non-empty codes
    if (forest.size() == 1) {
        HuffTree<char>* only = forest.removeFirst();
        HuffTree<char>* dummy = new HuffTree<char>('\0', 0);
        HuffTree<char>* merged = new HuffTree<char>(only, dummy);
        delete only;
        delete dummy;
        forest.insert(merged);
    }

    HuffTree<char>* huffTree = buildHuff<char>(&forest);
    if (!huffTree) { cerr << "Error: Failed to build Huffman tree.\n"; return CompressionResult(); }

    // Optionally print tree
    if (showTree) {
        cout << "Huffman tree structure:\n";
        printTree(huffTree->root());
    }

    // Generate codes and display
    char prefix[MAXCODELEN + 1];
    memset(prefix, 0, sizeof(prefix));
    double weightedBits = 0.0;
    cout << "\nHuffman Codes (symbol -> code) and frequencies:\n";
    buildcode(huffTree->root(), &codeTable, prefix, 0, weightedBits);
    double avgCodeLength = weightedBits / static_cast<double>(huffTree->weight());
    cout << "\nAverage code length: " << avgCodeLength << " bits\n";

    // Write compressed file header + bitstream
    ofstream out(outputFile, ios::binary);
    if (!out) { cerr << "Error: Cannot open output file: " << outputFile << "\n"; deleteHuff(huffTree); return CompressionResult(); }

    int uniqueChars = 0;
    for (int i = 0; i < 256; ++i) if (freq[i] > 0) ++uniqueChars;
    out.write(reinterpret_cast<const char*>(&uniqueChars), sizeof(uniqueChars));
    for (int i = 0; i < 256; ++i) {
        if (freq[i] > 0) {
            unsigned char ch = static_cast<unsigned char>(i);
            int f = freq[i];
            out.write(reinterpret_cast<const char*>(&ch), sizeof(ch));
            out.write(reinterpret_cast<const char*>(&f), sizeof(f));
        }
    }
    out.write(reinterpret_cast<const char*>(&totalChars), sizeof(totalChars));

    // Write body
    BitWriter bitWriter(out);
    ifstream input(inputFile, ios::binary);
    char c;
    bool failed = false;
    while (input.get(c)) {
        char* code = codeTable.getcode(c);
        if (!code) { failed = true; break; }
        if (code[0] == '\0') { failed = true; break; }
        bitWriter.writeCode(code);
    }
    bitWriter.flush();
    input.close();
    out.close();

    if (failed) {
        remove(outputFile.c_str());
        deleteHuff(huffTree);
        cerr << "Error: failed during encoding, partial output removed.\n";
        return CompressionResult();
    }

    deleteHuff(huffTree);
    return CompressionResult(avgCodeLength, totalChars);
}

// ----------------- Decompression -----------------
void decompressFile(const string& compressedFile, const string& outputFile) {
    ifstream in(compressedFile, ios::binary);
    if (!in) { cerr << "Error: Cannot open compressed file: " << compressedFile << "\n"; return; }

    int uniqueChars = 0;
    in.read(reinterpret_cast<char*>(&uniqueChars), sizeof(uniqueChars));
    if (!in) { cerr << "Error: Failed to read header (uniqueChars)\n"; in.close(); return; }

    int freq[256];
    for (int i = 0; i < 256; ++i) freq[i] = 0;
    for (int i = 0; i < uniqueChars; ++i) {
        unsigned char ch;
        int f;
        in.read(reinterpret_cast<char*>(&ch), sizeof(ch));
        in.read(reinterpret_cast<char*>(&f), sizeof(f));
        if (!in) { cerr << "Error: Failed to read header entry\n"; in.close(); return; }
        freq[ch] = f;
    }

    int totalChars = 0;
    in.read(reinterpret_cast<char*>(&totalChars), sizeof(totalChars));
    if (!in) { cerr << "Error: Failed to read totalChars\n"; in.close(); return; }

    // Rebuild forest
    const int MAX_TREES = 256;
    heap<HuffTree<char>*, minTreeComp> forest(MAX_TREES);
    for (int i = 0; i < 256; ++i) {
        if (freq[i] > 0) {
            HuffTree<char>* t = new HuffTree<char>(static_cast<char>(i), freq[i]);
            forest.insert(t);
        }
    }

    // If only one symbol
    if (forest.size() == 1) {
        HuffTree<char>* only = forest.removeFirst();
        HuffTree<char>* dummy = new HuffTree<char>('\0', 0);
        HuffTree<char>* merged = new HuffTree<char>(only, dummy);
        delete only;
        delete dummy;
        forest.insert(merged);
    }

    HuffTree<char>* huffTree = buildHuff<char>(&forest);
    if (!huffTree) { cerr << "Error: Failed to rebuild Huffman tree\n"; in.close(); return; }

    ofstream out(outputFile, ios::binary);
    if (!out) { cerr << "Error: Cannot open output file: " << outputFile << "\n"; deleteHuff(huffTree); in.close(); return; }

    // If root is a leaf (single symbol), write it repeated
    HuffNode<char>* root = huffTree->root();
    if (root->isLeaf()) {
        char value = (((LeafNode<char>*)root)->val())->value();
        for (int i = 0; i < totalChars; ++i) out.put(value);
        out.close();
        in.close();
        deleteHuff(huffTree);
        cout << "Decompression complete (single-symbol file). Output: " << outputFile << "\n";
        return;
    }

    BitReader bitReader(in);
    int decoded = 0;
    while (decoded < totalChars) {
        HuffNode<char>* node = huffTree->root();
        while (!node->isLeaf()) {
            int bit = bitReader.readBit();
            if (bit == -1) {
                cerr << "Error: Unexpected end of compressed data\n";
                out.close();
                in.close();
                deleteHuff(huffTree);
                return;
            }
            node = (bit == 0) ? node->left() : node->right();
        }
        char value = (((LeafNode<char>*)node)->val())->value();
        out.put(value);
        ++decoded;
    }

    out.close();
    in.close();
    deleteHuff(huffTree);
    cout << "Decompression complete. Output: " << outputFile << "\n";
}

// ----------------- Main -----------------
int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage: " << argv[0] << " inputFile compressedFile [decompressedOutput] [reportFile] [--show-tree]\n";
        return 1;
    }
    string inputFile = argv[1];
    string compressedFile = argv[2];
    string decompressedFile = (argc > 3) ? argv[3] : "";
    string reportFile = (argc > 4) ? argv[4] : "report.txt";

    bool showTree = false;
    for (int i = 1; i < argc; ++i) if (string(argv[i]) == "--show-tree") showTree = true;

    cout << "Compressing: " << inputFile << " -> " << compressedFile << "\n";
    CompressionResult res = compressFile(inputFile, compressedFile, showTree);

    // write stats to report file
    ofstream report(reportFile);
    if (!report) {
        cerr << "Warning: Cannot open report file '" << reportFile << "'. Printing report to stdout.\n";
        printCompressionStats(inputFile, compressedFile, res.avgCodeLength, cout);
    } else {
        printCompressionStats(inputFile, compressedFile, res.avgCodeLength, report);
        report.close();
        cout << "Report written to: " << reportFile << "\n";
    }

    // If decompressed output requested, run decompression and write to that file
    if (!decompressedFile.empty()) {
        cout << "Decompressing: " << compressedFile << " -> " << decompressedFile << "\n";
        decompressFile(compressedFile, decompressedFile);
    }

    return 0;
}