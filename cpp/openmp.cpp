#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <cstdint>
#include <algorithm>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <omp.h>

using namespace std;

int main() {

    const string inputFile =
        "backend/test_files/large_test.bin";

    const string keyFile = "backend/.secret_key";

    const string outputFile =
        "outputs/openmp_benchmark.enc";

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

    vector<vector<unsigned char>> encrypted(totalChunks);
    vector<int> status(totalChunks, 0);

    omp_set_dynamic(0);

    double startTime = omp_get_wtime();

    #pragma omp parallel for schedule(static)
    for (long long i = 0;
         i < static_cast<long long>(totalChunks);
         i++) {

        size_t offset = i * CHUNK_SIZE;

        size_t length = min(
            CHUNK_SIZE,
            data.size() - offset
        );

        unsigned char nonce[12];
        unsigned char tag[16];

        if (RAND_bytes(nonce, 12) != 1) {
            status[i] = 1;
            continue;
        }

        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

        if (!ctx) {
            status[i] = 1;
            continue;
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
            status[i] = 1;
            continue;
        }

        auto& chunk = encrypted[i];

        chunk.insert(chunk.end(), nonce, nonce + 12);

        chunk.insert(
            chunk.end(),
            ciphertext.begin(),
            ciphertext.begin() + cipherLen
        );

        chunk.insert(chunk.end(), tag, tag + 16);
    }

    double encryptionTime = omp_get_wtime() - startTime;

    for (uint64_t i = 0; i < totalChunks; i++) {
        if (status[i] != 0) {
            cerr << "Encryption failed at chunk " << i << endl;
            return 1;
        }
    }

    ofstream output(outputFile, ios::binary);

    if (!output) {
        cerr << "Output file opening failed!" << endl;
        return 1;
    }

    const char magic[8] = {
        'S','F','O','M','P','0','0','1'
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

    for (const auto& chunk : encrypted) {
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

    cout << "OpenMP AES-256-GCM Encryption Successful!" << endl;
    cout << "Total chunks: " << totalChunks << endl;
    cout << "Threads used: " << omp_get_max_threads() << endl;
    cout << "Encryption Time: " << encryptionTime << " seconds" << endl;
    cout << "Encrypted file: " << outputFile << endl;

    return 0;
}

