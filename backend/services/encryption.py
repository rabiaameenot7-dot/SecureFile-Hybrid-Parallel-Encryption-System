import os
import hashlib
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

def encrypt_file(input_path, output_path, key):
    aesgcm = AESGCM(key)

    nonce = os.urandom(12)

    with open(input_path, "rb") as file:
        data = file.read()

    encrypted_data = aesgcm.encrypt(nonce, data, None)

    with open(output_path, "wb") as file:
        file.write(nonce + encrypted_data)

    return hashlib.sha256(data).hexdigest()


def decrypt_file(input_path, output_path, key):
    with open(input_path, "rb") as file:
        encrypted_data = file.read()

    nonce = encrypted_data[:12]
    ciphertext = encrypted_data[12:]

    aesgcm = AESGCM(key)
    decrypted_data = aesgcm.decrypt(nonce, ciphertext, None)

    with open(output_path, "wb") as file:
        file.write(decrypted_data)

    return hashlib.sha256(decrypted_data).hexdigest()

