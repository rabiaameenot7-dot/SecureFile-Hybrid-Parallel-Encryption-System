#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <openssl/evp.h>
#include <openssl/rand.h>

using namespace std;

int main() {

    const string inputFile =
        "backend/test_files/large_test.bin";

    const string outputFile =
        "outputs/sequential_benchmark.enc";

    const string keyFile = "backend/.secret_key";

    const size_t CHUNK_SIZE = 1024 * 1024;

    ifstream keyInput(keyFile, ios::binary);

    vector<unsigned char> key(
        (istreambuf_iterator<char>(keyInput)),
        istreambuf_iterator<char>()
    );

    if (key.size() != 32) {
        cerr << "Invalid AES key!" << endl;
        return 1;
    }

    ifstream input(inputFile, ios::binary);

    if (!input) {
        cerr << "Input file opening failed!" << endl;
        return 1;
    }

    vector<unsigned char> data(
        (istreambuf_iterator<char>(input)),
        istreambuf_iterator<char>()
    );

    uint64_t originalSize = data.size();

    uint64_t totalChunks =
        (originalSize + CHUNK_SIZE - 1) / CHUNK_SIZE;

    vector<vector<unsigned char>> encryptedChunks(totalChunks);

    double encryptionTime = 0;

    auto startTime = chrono::steady_clock::now();

    for (uint64_t i = 0; i < totalChunks; i++) {

        size_t offset = i * CHUNK_SIZE;

        size_t length = min(
            CHUNK_SIZE,
            data.size() - offset
        );

        unsigned char nonce[12];
        unsigned char tag[16];

        if (RAND_bytes(nonce, 12) != 1) {
            cerr << "Nonce generation failed!" << endl;
            return 1;
        }

        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

        if (!ctx) {
            cerr << "Context creation failed!" << endl;
            return 1;
        }

        vector<unsigned char> ciphertext(length + 16);

        int len = 0;
        int cipherLen = 0;

        bool ok =
            EVP_EncryptInit_ex(
                ctx, EVP_aes_256_gcm(),
                nullptr, nullptr, nullptr
            ) == 1 &&

            EVP_CIPHER_CTX_ctrl(
                ctx, EVP_CTRL_GCM_SET_IVLEN,
                12, nullptr
            ) == 1 &&

            EVP_EncryptInit_ex(
                ctx, nullptr, nullptr,
                key.data(), nonce
            ) == 1 &&

            EVP_EncryptUpdate(
                ctx, ciphertext.data(), &len,
                data.data() + offset,
                static_cast<int>(length)
            ) == 1;

        cipherLen = len;

        ok = ok && EVP_EncryptFinal_ex(
            ctx, ciphertext.data() + cipherLen, &len
        ) == 1;

        cipherLen += len;

        ok = ok && EVP_CIPHER_CTX_ctrl(
            ctx, EVP_CTRL_GCM_GET_TAG,
            16, tag
        ) == 1;

        EVP_CIPHER_CTX_free(ctx);

        if (!ok || cipherLen != static_cast<int>(length)) {
            cerr << "Encryption failed at chunk " << i << endl;
            return 1;
        }

        auto& chunk = encryptedChunks[i];

        chunk.insert(chunk.end(), nonce, nonce + 12);

        chunk.insert(
            chunk.end(),
            ciphertext.begin(),
            ciphertext.begin() + cipherLen
        );

        chunk.insert(chunk.end(), tag, tag + 16);
    }

    auto endTime = chrono::steady_clock::now();

    encryptionTime =
        chrono::duration<double>(endTime - startTime).count();

    ofstream output(outputFile, ios::binary);

    if (!output) {
        cerr << "Output file opening failed!" << endl;
        return 1;
    }

    const char magic[8] = {
        'S','F','S','E','Q','0','0','1'
    };

    uint32_t chunkSize = CHUNK_SIZE;

    output.write(magic, 8);
    output.write(
        reinterpret_cast<char*>(&chunkSize), 4
    );
    output.write(
        reinterpret_cast<char*>(&originalSize), 8
    );
    output.write(
        reinterpret_cast<char*>(&totalChunks), 8
    );

    for (const auto& chunk : encryptedChunks) {
        output.write(
            reinterpret_cast<const char*>(chunk.data()),
            chunk.size()
        );
    }

    output.close();

    if (!output) {
        cerr << "Output writing failed!" << endl;
        return 1;
    }

    cout << "Sequential AES-256-GCM Encryption Successful!"
         << endl;

    cout << "Total chunks: " << totalChunks << endl;

    cout << "Encryption Time: "
         << encryptionTime << " seconds" << endl;

    cout << "Encrypted file: " << outputFile << endl;

    return 0;
}




