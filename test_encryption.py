import os
from services.encryption import encrypt_file, decrypt_file

key = os.urandom(32)

original = "test_files/original.txt"
encrypted = "test_files/encrypted.bin"
decrypted = "test_files/decrypted.txt"

print("Starting Encryption...")

original_hash = encrypt_file(original, encrypted, key)

print("Encryption Successful!")
print("SHA-256:", original_hash)

print("\nStarting Decryption...")

decrypted_hash = decrypt_file(encrypted, decrypted, key)

print("Decryption Successful!")
print("SHA-256:", decrypted_hash)

if original_hash == decrypted_hash:
    print("\nSUCCESS: Original and decrypted files match!")
else:
    print("\nERROR: File integrity check failed!")

