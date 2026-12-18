import os
import struct
import hashlib
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

BASE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(BASE)

KEY_FILE = os.path.join(BASE, ".secret_key")
ORIGINAL = os.path.join(
    BASE, "test_files", "large_test_100mb.bin"
)

FILES = {
    "Sequential": ("outputs/sequential_benchmark.enc", b"SFSEQ001"),
    "OpenMP": ("outputs/openmp_benchmark.enc", b"SFOMP001"),
    "MPI": ("outputs/mpi_benchmark.enc", b"SFMPI001"),
    "Hybrid": ("outputs/hybrid_benchmark.enc", b"SFHYB001"),
}

def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()

with open(KEY_FILE, "rb") as f:
    key = f.read()

if len(key) != 32:
    raise ValueError("AES key must be exactly 32 bytes!")

aes = AESGCM(key)
original_hash = sha256_file(ORIGINAL)

print("Original SHA-256:", original_hash)
print("")

all_passed = True

for name, (relative_path, expected_magic) in FILES.items():
    path = os.path.join(ROOT, relative_path)
    print("Checking:", name)

    try:
        digest = hashlib.sha256()

        with open(path, "rb") as f:
            header = f.read(28)

            if len(header) != 28:
                raise ValueError("Incomplete file header")

            magic = header[:8]
            chunk_size, original_size, total_chunks = struct.unpack(
                "<IQQ", header[8:28]
            )

            if magic != expected_magic:
                raise ValueError(
                    f"Wrong magic header: {magic!r}"
                )

            if chunk_size == 0:
                raise ValueError("Invalid chunk size")

            expected_chunks = (
                original_size + chunk_size - 1
            ) // chunk_size

            if total_chunks != expected_chunks:
                raise ValueError("Incorrect total chunk count")

            for i in range(total_chunks):
                plain_length = min(
                    chunk_size,
                    original_size - i * chunk_size
                )

                nonce = f.read(12)
                ciphertext = f.read(plain_length)
                tag = f.read(16)

                if len(nonce) != 12:
                    raise ValueError(f"Missing nonce in chunk {i}")

                if len(ciphertext) != plain_length:
                    raise ValueError(f"Incomplete ciphertext in chunk {i}")

                if len(tag) != 16:
                    raise ValueError(f"Missing tag in chunk {i}")

                plaintext = aes.decrypt(
                    nonce, ciphertext + tag, None
                )

                digest.update(plaintext)

            if f.read(1):
                raise ValueError("Unexpected extra data at file end")

        decrypted_hash = digest.hexdigest()

        if decrypted_hash == original_hash:
            print("AES-GCM authentication: PASS")
            print("SHA-256 verification: MATCH")
            print("RESULT: SUCCESS\n")
        else:
            print("SHA-256 verification: FAILED")
            print("Decrypted SHA-256:", decrypted_hash)
            print("RESULT: FAILED\n")
            all_passed = False

    except Exception as e:
        print("RESULT: FAILED")
        print("Reason:", str(e) or type(e).__name__, "\n")
        all_passed = False

print("=" * 45)

if all_passed:
    print("ALL FOUR IMPLEMENTATIONS PASSED!")
else:
    print("SOME VALIDATIONS FAILED. CHECK OUTPUT ABOVE.")
