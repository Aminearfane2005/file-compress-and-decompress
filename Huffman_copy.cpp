#include <iostream>
#include <fstream>//A class from C++ standard library for writing to files
//#include <unordered_map>
#include <cstring>
#include <cctype>
#include <cstdlib>
#include <vector>
#include "MinHeap.h"

using namespace std;

class BitWriter {
private:
    ofstream& outFile;
    unsigned char buffer;
    int bitCount;
public:
    BitWriter(ofstream& file) : outFile(file) , buffer(0), bitCount(0) {}
     //outFile(file): Creates a file stream object
    // Now outFile is another name for 'file'
        // We can write to it directly
    void writeBit(int bit) {
        buffer = (buffer << 1) | (bit & 1); // Add bit to buffer
        bitCount++;
        if (bitCount == 8) {// Buffer is full!
            outFile.put(buffer);// Write the full byte
            buffer = 0;// Reset buffer
            bitCount = 0; // Reset counter
        }
    }
    
    void writeCode(const char* code) {
        for (int i = 0; code[i] != '\0'; i++) {
            //To change string to bits
           // So "101" becomes writeBit(1), writeBit(0), writeBit(1)
            writeBit(code[i] - '0'); // Convert '1' to 1, '0' to 0
        }
    }
    
    void flush() {
        //for complete 8 bit by adding 0s 
        if (bitCount > 0) {
            buffer <<= (8 - bitCount);
            outFile.put(buffer);
            buffer = 0;//rest buffer
            bitCount = 0;// rest counting bit
        }
    }
    
    ~BitWriter() {
        flush();
    }
};

const int MAXCODELEN = 100;
const int CODETABLELEN = 100;

void handleError(const char* message) {
    cout << "Error: " << message << endl;
    exit(-1);
}

void Assert(bool cond, const char* msg) {
    if (!cond) {
        cout << msg << endl;
        exit(1);
    }
}


#include "HuffNode.h"

struct CompressionResult {
    double avgCodeLength;
    int totalWeight;  // REMOVE treeRoot!
    
    CompressionResult() : avgCodeLength(0.0), totalWeight(0) {}
    CompressionResult(double avg, int weight)  // REMOVE root parameter
        : avgCodeLength(avg), totalWeight(weight) {}
    
};


//#include "Kvpair.h"

#include "Hufftree.h"



//Think of it as counting how many times each letter/symbol appears in a file.
// Like counting how many A's, B's, spaces, etc.
void countFrequencies(const string& filename, int freq[256]) {
    for (int i = 0; i < 256; i++) {
        freq[i] = 0;//Like resetting all counters to zero before starting
    }
    
    ifstream file(filename, ios::binary);//Opens file in binary mode (reads everything, even weird characters)
    if (!file) {
        cerr << "Error opening file: " << filename << endl;
        return;
    }
    
    char ch;
    while (file.get(ch)) {// Read one character at a time
        freq[(unsigned char)ch]++;
    }
//Read 'H' → freq[72]++  (H = ASCII 72)
//Read 'E' → freq[69]++  (E = ASCII 69)
    file.close();
    
    cout << "Character frequencies:" << endl;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            if (i == '\n')
                cout << "\\n: " << freq[i] << endl;
            else if (i == ' ')
                cout << "space: " << freq[i] << endl;
        
            else if (i >= 32 && i <= 126)
                cout << (char)i << ": " << freq[i] << endl; // Normal printable characters (letters, numbers
          
        }
    }
}

class minTreeComp {//Comparator for Huffman Trees
public:
    static bool prior(HuffTree<char>* x, HuffTree<char>* y) {
        if (!x || !y) return false;
        return x->weight() < y->weight();// Smaller weight = higher priority
    }
};

template <typename Elem>
class CodeTable {
private:
    Elem* obs; //Stores the characters (like 'A', 'B', 'C')
    char** codes; //Stores the Huffman codes (like "01", "101")
    int currsize;
    int maxsize;
public:
    CodeTable(int size) : currsize(0), maxsize(size) {
        obs = new Elem[size];
        codes = new char*[size];
        for (int i = 0; i < size; i++) {
            codes[i] = new char[MAXCODELEN + 1];
            codes[i][0] = '\0';
        }
    }

    ~CodeTable() {
        for (int i = 0; i < maxsize; i++) {
            delete[] codes[i];
        }
        delete[] codes;
        delete[] obs;
    }
    
    void addobject(const Elem& obj) {
        if (currsize < maxsize) {
            obs[currsize++] = obj;// Add to next available slot
        }
    }
    
    char* getcode(const Elem& obj) {
        for (int i = 0; i < currsize; i++) {
            if (obj == obs[i]) { // Find matching character
                return codes[i];  // Return its code
            }
        }
        return nullptr;
    }
    
    void setcode(const Elem& obj, const char* code) {
        for (int i = 0; i < currsize; i++) {
            if (obj == obs[i]) {// Find the character
            // Copy the code to that slot
                strncpy(codes[i], code, MAXCODELEN);
                codes[i][MAXCODELEN] = '\0';
                return;
            }
        }
    }
};

void buildcode(HuffNode<char>* root, CodeTable<char>* ct,
               char* prefix, int level, double& total) {
    if (root->isLeaf()) {
        char value = (((LeafNode<char>*)root)->val())->value();
        prefix[level] = '\0';
        ct->setcode(value, prefix);
        total += level * root->weight();
       
        // Handle printable vs non-printable characters
if (value >= 32 && value <= 126) {
    // Printable character (letter, number, symbol)
    cout << "'" << value << "'\t\t" << prefix << endl;
} else {
    // Non-printable - show escape sequence
    switch(value) {
        case '\n': cout << "'\\n'\t\t" << prefix << endl; break;
        case '\t': cout << "'\\t'\t\t" << prefix << endl; break;
        case '\r': cout << "'\\r'\t\t" << prefix << endl; break;
        case '\0': cout << "'\\0'\t\t" << prefix << endl; break;
        case ' ':  cout << "'space'\t\t" << prefix << endl; break;
        default:   cout << "'char(" << (int)value << ")'\t" << prefix << endl;
    }
}


    } else {
        if (level >= MAXCODELEN) {
            cout << "Warning: Maximum code length exceeded!" << endl;
            return;
        }
        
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


template <typename Elem>
HuffTree<Elem>* buildHuff(heap<HuffTree<Elem>*, minTreeComp>* forest) {
    if (forest->isEmpty()) return nullptr;
    
    while (forest->size() > 1) {
        HuffTree<Elem>* temp1 = forest->removeFirst();
        HuffTree<Elem>* temp2 = forest->removeFirst();
        
        // Create new tree WITHOUT deleting temp1 and temp2
        // The new tree will manage the memory
        HuffTree<Elem>* temp3 = new HuffTree<Elem>(temp1, temp2);
        forest->insert(temp3);
        
        // DON'T delete temp1 and temp2 here!
        // They are now children of temp3
    }
    
    HuffTree<Elem>* finalTree = forest->removeFirst();
    return finalTree;
}
template <typename Elem>
void deleteHuffHelp(HuffNode<Elem>* root) {
    if (!root) return;// Quick exit if empty
    
    if (!root->isLeaf()) { // If has children
        deleteHuffHelp(root->left());// Delete left subtree
        deleteHuffHelp(root->right());// Delete right subtree
    }
    delete root;
}

template <typename Elem>
void deleteHuff(HuffTree<Elem>* tree) {
    if (tree) {
        deleteHuffHelp(tree->root());
        delete tree;
    }
}

class BitReader {
private:
    ifstream& inFile;
    unsigned char buffer;
    int bitCount;
    bool eof;
public:
    BitReader(ifstream& file) : inFile(file), buffer(0), bitCount(8), eof(false) {}
    
    int readBit() {
        if (bitCount == 8) { // Buffer empty?
    // Read a new byte from file
            if (!inFile.get((char&)buffer)) {
                eof = true;
                return -1;
            }
            bitCount = 0;// Reset counter (0 bits read from new byte)
        }
        int bit = (buffer >> (7 - bitCount)) & 1;//This reads bits from left to right (most significant to least)
        bitCount++;// One more bit used
        return bit;  // Return the bit (0 or 1)
    }
    
    bool isEOF() { return eof; }
};

//#include <sys/stat.h>//Includes a library for getting file information (like file size)

// This function shows how good the compression was
void printCompressionStats(const string& originalFile, 
                          const string& compressedFile, 
                          double avgCodeLength) {
    
    // Step 1: Get the size of ORIGINAL file
    ifstream original(originalFile, ios::binary | ios::ate);  // Open file
    if (!original) {
        cout << "Error: Cannot find original file!" << endl;
        return;
    }
    // ios::ate = open at end, tellg() = get position = file size
    long originalSize = original.tellg();  // Size in bytes
    original.close();
    
    // Step 2: Get the size of COMPRESSED file  
    ifstream compressed(compressedFile, ios::binary | ios::ate);
    if (!compressed) {
        cout << "Error: Cannot find compressed file!" << endl;
        return;
    }
    long compressedSize = compressed.tellg();  // Size in bytes
    compressed.close();
    
    // Step 3: Check if original file is empty
    if (originalSize == 0) {
        cout << "Original file is empty - nothing to compress!" << endl;
        return;
    }
    
    // Step 4: Calculate statistics
    double ratio = (double)compressedSize / originalSize;
    double efficiency = (avgCodeLength / 8.0) * 100;
    
    // Step 5: Print the report
    cout << "\n=== COMPRESSION REPORT ===" << endl;
    cout << "Original file: " << originalSize << " bytes" << endl;
    cout << "Compressed file: " << compressedSize << " bytes" << endl;
    cout << endl;
    
    // Step 6: Show if we saved space or not
    if (ratio < 1.0) {
        // File got SMALLER - Good!
        double savedPercent = (1.0 - ratio) * 100;
        cout << "✅ SUCCESS: Saved " << savedPercent << "% space!" << endl;
        cout << "Compression ratio: " << ratio << " (file is " 
             << (ratio * 100) << "% of original)" << endl;
    } 
    else if (ratio > 1.0) {
        // File got BIGGER - Bad!
        double biggerPercent = (ratio - 1.0) * 100;
        cout << "❌ PROBLEM: File got " << biggerPercent << "% BIGGER!" << endl;
        cout << "Compression ratio: " << ratio << " (file is " 
             << (ratio * 100) << "% of original)" << endl;
        cout << "Reason: Header is too large for small files." << endl;
    }
    else {
        // File stayed SAME size
        cout << "File stayed the same size (no compression)" << endl;
    }
    
    // Step 7: Show efficiency
    cout << "\nEfficiency Details:" << endl;
    cout << "Original (ASCII): 8 bits per character" << endl;
    cout << "After Huffman: " << avgCodeLength << " bits per character" << endl;
    cout << "Efficiency: Using only " << efficiency << "% of original bits" << endl;
    
    // Step 8: Show space saved/lost
    if (ratio < 1.0) {
        long savedBytes = originalSize - compressedSize;
        cout << "Space saved: " << savedBytes << " bytes" << endl;
    }
    else if (ratio > 1.0) {
        long extraBytes = compressedSize - originalSize;
        cout << "Extra space used: " << extraBytes << " bytes" << endl;
    }
    
}

void printTree(HuffNode<char>* node, int depth = 0) {
    if (!node) return;
    
    for (int i = 0; i < depth; i++) cout << "  ";
    
    if (node->isLeaf()) {
        char val = (((LeafNode<char>*)node)->val())->value();
        if (val == '\n') cout << "Leaf: '\\n'";
        else if (val == '\t') cout << "Leaf: '\\t'";
        else if (val == ' ') cout << "Leaf: 'space'";
        else if (val < 32 || val > 126) 
            cout << "Leaf: char(" << (int)val << ")";
        else
            cout << "Leaf: '" << val << "'";
        cout << " (freq: " << node->weight() << ")" << endl;//"Show how many times this character appears."
    } else {
        cout << "Internal (freq: " << node->weight() << ")" << endl;//"Print 'Internal' and total frequency of everything below it."
        printTree(node->left(), depth + 1);//" draw the LEFT subtree, going one level deeper."
        printTree(node->right(), depth + 1);// draw the RIGHT subtree, also one level deeper."
    }
}


# include "Compression.h"
# include "Decompression.h"

int main(int argc, char* argv[]) {
    string inputFile = (argc > 1) ? argv[1] : "test.txt";
    string compressedFile = (argc > 2) ? argv[2] : "compressed.bin";
    string decompressedFile = (argc > 3) ? argv[3] : "output.txt";

    cout << "=== Huffman Coding Compression/Decompression ===" << endl;
    cout << "Input file: " << inputFile << endl;
    cout << "Compressed file: " << compressedFile << endl;
    cout << "Decompressed file: " << decompressedFile << endl << endl;


CompressionResult result = compressFile(inputFile, compressedFile);


    printCompressionStats(inputFile, compressedFile, result.avgCodeLength);

    return 0;
}