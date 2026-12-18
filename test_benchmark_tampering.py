import os
import struct
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from cryptography.exceptions import InvalidTag

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

with open(os.path.join(ROOT, "backend", ".secret_key"), "rb") as f:
    aes = AESGCM(f.read())

FILES = [
    "sequential",
    "openmp",
    "mpi",
    "hybrid"
]

all_passed = True

for name in FILES:
    path = os.path.join(
        ROOT, "outputs", name + "_benchmark.enc"
    )

    with open(path, "rb") as f:
        data = bytearray(f.read())

    chunk_size, original_size, total_chunks = struct.unpack(
        "<IQQ", data[8:28]
    )

    nonce = bytes(data[28:40])
    first_chunk_length = min(chunk_size, original_size)
    tag_position = 40 + first_chunk_length

    if first_chunk_length == 0 or len(data) < tag_position + 16:
        print(name, "INVALID TEST FILE")
        all_passed = False
        continue

    # Change one ciphertext byte in memory only
    data[40] ^= 0x01

    tampered_ciphertext = bytes(
        data[40:tag_position + 16]
    )

    try:
        aes.decrypt(nonce, tampered_ciphertext, None)
        print(name, "FAILED: Tampering was not detected!")
        all_passed = False

    except InvalidTag:
        print(name, "PASS: Tampering detected")

    except Exception as e:
        print(name, "ERROR:", e)
        all_passed = False

print("\n------------------------------")
print("ALL TAMPERING TESTS PASSED!" if all_passed
      else "SOME TAMPERING TESTS FAILED!")
