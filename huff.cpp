#include <bits/stdc++.h>
using namespace std;
struct Node{
    char32_t ch;
    int freq;
    bool isLeaf; 
    Node *left, *right;
    Node(char32_t c,int f,bool leaf=true)
        : ch(c),freq(f),isLeaf(leaf),left(nullptr),right(nullptr){}
};
void freeTree(Node* root){
    if(!root) return;
    freeTree(root->left);
    freeTree(root->right);
    delete root;
}
struct Compare{
    bool operator()(Node* a,Node* b) {
        return a->freq>b->freq;
    }
};
u32string utf8_to_u32(const string& s){
    u32string result;
    size_t i=0;
    while(i<s.size()){
        unsigned char c=s[i];
        char32_t cp=0;
        int extra=0;
        if(c<0x80){cp=c;extra = 0;}
        else if(c<0xE0){cp=c&0x1F;extra=1;}
        else if(c<0xF0){cp=c&0x0F;extra=2;}
        else{cp=c&0x07;extra=3;}
        for(int j=0;j<extra;++j){
            ++i;
            if(i>=s.size()) break;
            cp=(cp<<6) | (s[i]&0x3F);
        }
        result.push_back(cp);
        ++i;
    }
    return result;
}
string u32_to_utf8(const u32string& s) {
    string result;
    for(char32_t cp:s){
        if(cp<0x80){
            result+=(char)cp;
        }else if(cp<0x800){
            result+=(char)(0xC0|(cp>> 6));
            result+=(char)(0x80|(cp&0x3F));
        }else if(cp<0x10000){
            result+=(char)(0xE0|(cp>>12));
            result+=(char)(0x80|((cp>>6) & 0x3F));
            result+=(char)(0x80|(cp&0x3F));
        }else{
            result+=(char)(0xF0|(cp>>18));
            result+=(char)(0x80|((cp>>12) & 0x3F));
            result+=(char)(0x80|((cp>>6) & 0x3F));
            result+=(char)(0x80|(cp&0x3F));
        }
    }
    return result;
}
int utf8ByteCount(char32_t cp) {
    if(cp<0x80) return 1;
    if(cp<0x800) return 2;
    if(cp<0x10000) return 3;
    return 4;
}

void generateCodes(Node* root, const string& code,
                   map<char32_t, string>& codeMap) {
    if(!root) return;
    if(root->isLeaf) {
        codeMap[root->ch]=code.empty()?"0":code;
        return;
    }
    generateCodes(root->left,code+"0",codeMap);
    generateCodes(root->right,code+"1",codeMap);
}

Node* buildTree(const map<char32_t,int>& freq) {
    priority_queue<Node*,vector<Node*>,Compare> pq;
    for(auto& entry:freq)
        pq.push(new Node(entry.first,entry.second,true));

    while(pq.size()>1){
        Node* left=pq.top();pq.pop();
        Node* right=pq.top();pq.pop();
        Node* parent=new Node(0,left->freq+right->freq,false);
        parent->left=left;
        parent->right=right;
        pq.push(parent);
    }
    return pq.top();
}

u32string decodeText(Node* root,const string& encoded){
    u32string result;
    Node* current = root;
    for (char bit : encoded) {
        current = (bit == '0') ? current->left : current->right;
        if (current->isLeaf) {
            result += current->ch;
            current = root;
        }
    }
    return result;
}
void saveCompressed(const string& filename,
                    const map<char32_t, string>& codeMap,
                    const string& encoded) {
    ofstream out(filename);
    if (!out) { cerr << "Cannot open " << filename << "\n"; return; }
    out << codeMap.size() << "\n";
    for (auto& [cp, code] : codeMap)
        out << (uint32_t)cp << " " << code << "\n";
    out << encoded << "\n";
    cout << "Compressed file saved: " << filename << "\n";
}
u32string loadAndDecode(const string& filename){
    ifstream in(filename);
    if(!in){cerr<<"Cannot open "<<filename<<"\n"; return U""; }
    int n; in>>n;
    map<char32_t,string>codeMap;
    for(int i=0;i<n;++i){
        uint32_t cp;string code;
        in>>cp>>code;
        codeMap[(char32_t)cp]=code;
    }
    string encoded; in >> encoded;
    u32string result;
    string buffer;
    map<string,char32_t> reverseMap;
    for(auto& [cp, code] : codeMap) reverseMap[code]=cp;

    for(char bit : encoded){
        buffer+=bit;
        if(reverseMap.count(buffer)){
            result+=reverseMap[buffer];
            buffer.clear();
        }
    }
    return result;
}
int main() {
    cout << "Enter your text (supports emojis & Unicode): ";
    string rawInput;
    getline(cin,rawInput);
    u32string text = utf8_to_u32(rawInput);
    if (text.empty()) {
        cout << "Empty input.\n";
        return 1;
    }

    map<char32_t, int> freq;
    for (char32_t c : text) freq[c]++;
    cout<<"\nFrequency Table \n";
    for (auto& [cp, cnt] : freq) {
        string sym = u32_to_utf8(u32string(1, cp));
        cout << sym << "  (U+" << hex << uppercase << (uint32_t)cp << dec
             << ")  :  " << cnt << "\n";
    }
    Node* root = buildTree(freq);
    map<char32_t, string> codeMap;
    generateCodes(root, "", codeMap);
    cout << "\nHuffman Codes\n";
    for (auto& [cp, code] : codeMap) {
        string sym = u32_to_utf8(u32string(1, cp));
        cout << sym << "  (U+" << hex << uppercase << (uint32_t)cp << dec
             << ")  :  " << code << "  (" << code.size() << " bits)\n";
    }
    string encoded;
    for (char32_t c : text) encoded += codeMap[c];

    cout << "\nEncoded Binary (first 128 bits shown) \n";
    cout << encoded.substr(0, 128) << (encoded.size() > 128 ? "..." : "") << "\n";
    u32string decoded = decodeText(root, encoded);
    cout << "\nDecoded Text\n";
    cout << u32_to_utf8(decoded) << "\n";

    bool match = (decoded == text);
    cout << "\nLossless check: " << (match ? "PASS" : "FAIL") << "\n";
    int originalBits = 0;
    for (char32_t c : text) originalBits += utf8ByteCount(c) * 8;
    int compressedBits = (int)encoded.size();
    int headerBits = 0;
    for (auto& [cp, code] : codeMap)
        headerBits += 32 + (int)code.size() + 8; 

    cout << "\nCompression Details\n";
    cout << "Characters        : " << text.size() << " code points\n";
    cout << "Unique symbols    : " << freq.size() << "\n";
    cout << "Original size     : " << originalBits << " bits  ("
         << originalBits/8 << " bytes, real UTF-8)\n";
    cout << "Compressed bits   : " << compressedBits << " bits\n";
    cout << "Table overhead    : ~" << headerBits << " bits\n";
    cout << "Total w/ overhead : " << compressedBits + headerBits << " bits\n";
    double ratio = (1.0 - (double)(compressedBits + headerBits) / originalBits) * 100.0;
    cout << "Net reduction     : " << fixed << setprecision(2) << ratio << "%\n";
    map<char32_t, int> byteFreq;
    for (unsigned char b : rawInput) byteFreq[(char32_t)b]++;
    Node* byteRoot = buildTree(byteFreq);
    map<char32_t, string> byteCodes;
    generateCodes(byteRoot, "", byteCodes);
    int byteBits = 0;
    for (unsigned char b : rawInput) byteBits += byteCodes[(char32_t)b].size();

    cout << "\nvs Byte-level Huffman\n";
    cout << "Byte-level bits   : " << byteBits << " bits\n";
    cout << "Unicode-aware bits: " << compressedBits << " bits\n";
    cout << "Improvement       : " << byteBits - compressedBits << " bits\n";

    freeTree(byteRoot);
    cout << "\nFile Output\n";
    saveCompressed("compressed.huff", codeMap, encoded);
    u32string reloaded = loadAndDecode("compressed.huff");
    cout << "File decode check : " << (reloaded == text ? "PASS" : "FAIL") << "\n";
    freeTree(root);
    return 0;
}