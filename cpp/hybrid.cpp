

#include <mpi.h>
#include <omp.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <algorithm>
#include <cstdint>

using namespace std;

const uint64_t CHUNK_SIZE = 1024 * 1024;

int main(int argc, char** argv) {

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    omp_set_dynamic(0);
    omp_set_num_threads(3);

    vector<unsigned char> key, data;
    uint64_t originalSize = 0, totalChunks = 0;

    if (rank == 0) {

        ifstream kf("backend/.secret_key", ios::binary);
        key.assign(istreambuf_iterator<char>(kf), {});

        if (key.size() != 32) {
            cerr << "Invalid AES key!" << endl;
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        ifstream input(
            "backend/test_files/large_test.bin",
            ios::binary
        );

        if (!input) {
            cerr << "Input file not found!" << endl;
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        data.assign(istreambuf_iterator<char>(input), {});

        originalSize = data.size();
        totalChunks =
            (originalSize + CHUNK_SIZE - 1) / CHUNK_SIZE;
    }

    MPI_Bcast(&originalSize, 1, MPI_UINT64_T, 0, MPI_COMM_WORLD);
    MPI_Bcast(&totalChunks, 1, MPI_UINT64_T, 0, MPI_COMM_WORLD);

    if (rank != 0)
        key.resize(32);

    MPI_Bcast(key.data(), 32, MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);

    uint64_t base = totalChunks / size;
    uint64_t remainder = totalChunks % size;

    uint64_t localCount =
        base + (rank < remainder ? 1 : 0);

    uint64_t startChunk =
        rank * base + min<uint64_t>(rank, remainder);

    vector<int> sendCounts, sendDisplacements;

    if (rank == 0) {

        sendCounts.resize(size);
        sendDisplacements.resize(size);

        for (int r = 0; r < size; r++) {

            uint64_t count =
                base + (r < remainder ? 1 : 0);

            uint64_t start =
                r * base + min<uint64_t>(r, remainder);

            uint64_t bytes = 0;

            for (uint64_t j = 0; j < count; j++) {
                uint64_t offset = (start + j) * CHUNK_SIZE;

                bytes += min(
                    CHUNK_SIZE,
                    originalSize - offset
                );
            }

            sendCounts[r] = static_cast<int>(bytes);

            sendDisplacements[r] =
                static_cast<int>(start * CHUNK_SIZE);
        }
    }

    uint64_t localSize = 0;

    for (uint64_t j = 0; j < localCount; j++) {

        uint64_t offset =
            (startChunk + j) * CHUNK_SIZE;

        localSize += min(
            CHUNK_SIZE,
            originalSize - offset
        );
    }

    vector<unsigned char> localData(localSize);

    MPI_Scatterv(
        rank == 0 ? data.data() : nullptr,
        rank == 0 ? sendCounts.data() : nullptr,
        rank == 0 ? sendDisplacements.data() : nullptr,
        MPI_UNSIGNED_CHAR,
        localData.data(),
        static_cast<int>(localSize),
        MPI_UNSIGNED_CHAR,
        0,
        MPI_COMM_WORLD
    );

    MPI_Barrier(MPI_COMM_WORLD);

    // Start benchmark timer
    double startTime = MPI_Wtime();

    vector<vector<unsigned char>> encryptedChunks(localCount);
    vector<int> status(localCount, 0);

    // Parallel AES-256-GCM encryption
    #pragma omp parallel for schedule(static)
    for (long long j = 0;
         j < static_cast<long long>(localCount);
         j++) {

        uint64_t chunkIndex = startChunk + j;

        uint64_t length = min(
            CHUNK_SIZE,
            originalSize - chunkIndex * CHUNK_SIZE
        );

        unsigned char nonce[12], tag[16];

        if (RAND_bytes(nonce, 12) != 1) {
            status[j] = 1;
            continue;
        }

        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

        if (!ctx) {
            status[j] = 1;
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
                localData.data() +
                    (chunkIndex - startChunk) * CHUNK_SIZE,
                static_cast<int>(length)
            ) == 1;

        cipherLen = len;

        ok = ok && EVP_EncryptFinal_ex(
            ctx, ciphertext.data() + cipherLen, &len
        ) == 1;

        cipherLen += len;

        ok = ok && EVP_CIPHER_CTX_ctrl(
            ctx, EVP_CTRL_GCM_GET_TAG, 16, tag
        ) == 1;

        EVP_CIPHER_CTX_free(ctx);

        if (!ok || cipherLen != static_cast<int>(length)) {
            status[j] = 1;
            continue;
        }

        auto& output = encryptedChunks[j];

        output.insert(output.end(), nonce, nonce + 12);

        output.insert(
            output.end(),
            ciphertext.begin(),
            ciphertext.begin() + cipherLen
        );

        output.insert(output.end(), tag, tag + 16);
    }

    // Stop timer immediately after parallel encryption
    double localTime = MPI_Wtime() - startTime;
    double totalTime = 0;

    MPI_Reduce(
        &localTime, &totalTime,
        1, MPI_DOUBLE, MPI_MAX,
        0, MPI_COMM_WORLD
    );

    // Check encryption errors
    int localError = 0;

    for (int s : status) {
        if (s != 0)
            localError = 1;
    }

    int globalError = 0;

    MPI_Allreduce(
        &localError, &globalError,
        1, MPI_INT, MPI_MAX, MPI_COMM_WORLD
    );

    if (globalError) {
        cerr << "Encryption failed on rank " << rank << endl;
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // Combine encrypted chunks
    vector<unsigned char> localOutput;

    for (const auto& chunk : encryptedChunks) {
        localOutput.insert(
            localOutput.end(),
            chunk.begin(),
            chunk.end()
        );
    }

    int localOutputSize =
        static_cast<int>(localOutput.size());

    vector<int> recvCounts, displacements;
    vector<unsigned char> gathered;

    if (rank == 0) {

        recvCounts.resize(size);
        displacements.resize(size);

        int position = 0;

        for (int r = 0; r < size; r++) {

            uint64_t count =
                base + (r < remainder ? 1 : 0);

            uint64_t start =
                r * base + min<uint64_t>(r, remainder);

            uint64_t bytes = 0;

            for (uint64_t j = 0; j < count; j++) {

                uint64_t offset = (start + j) * CHUNK_SIZE;

                bytes +=
                    min(CHUNK_SIZE, originalSize - offset) + 28;
            }

            recvCounts[r] = static_cast<int>(bytes);
            displacements[r] = position;

            position += recvCounts[r];
        }

        gathered.resize(position);
    }

    // Gather encrypted data
    MPI_Gatherv(
        localOutput.data(),
        localOutputSize,
        MPI_UNSIGNED_CHAR,

        rank == 0 ? gathered.data() : nullptr,
        rank == 0 ? recvCounts.data() : nullptr,
        rank == 0 ? displacements.data() : nullptr,

        MPI_UNSIGNED_CHAR,
        0,
        MPI_COMM_WORLD
    );

    // Save output
    if (rank == 0) {

        ofstream output(
            "outputs/hybrid_benchmark.enc",
            ios::binary
        );

        const char magic[8] = {
            'S','F','H','Y','B','0','0','1'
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

        output.write(
            reinterpret_cast<char*>(gathered.data()),
            gathered.size()
        );

        output.close();

        cout << "\nHybrid MPI + OpenMP Encryption Successful!"
             << endl;

        cout << "MPI Processes: " << size << endl;

        cout << "OpenMP Threads per process: "
             << 3 << endl;

        cout << "Total chunks: " << totalChunks << endl;

        cout << "Encryption Time: "
             << totalTime << " seconds" << endl;

        cout << "Encrypted file: outputs/hybrid_benchmark.enc"
             << endl;
    }

    MPI_Finalize();

    return 0;
}


