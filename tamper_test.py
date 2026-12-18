import os
import glob
from cryptography.exceptions import InvalidTag
from services.encryption import decrypt_file

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

key_path = os.path.join(BASE_DIR, ".secret_key")
encrypted_folder = os.path.join(BASE_DIR, "encrypted")
test_folder = os.path.join(BASE_DIR, "test_files")

with open(key_path, "rb") as f:
    key = f.read()

files = glob.glob(os.path.join(encrypted_folder, "*.enc"))

if not files:
    print("No encrypted file found!")
    raise SystemExit

original_file = max(files, key=os.path.getmtime)

with open(original_file, "rb") as f:
    data = bytearray(f.read())

# Change one byte in encrypted data
data[-1] ^= 1

tampered_file = os.path.join(test_folder, "tampered.enc")
output_file = os.path.join(test_folder, "tampered_decrypted.txt")

with open(tampered_file, "wb") as f:
    f.write(data)

print("Testing tampered encrypted file...")

try:
    decrypt_file(tampered_file, output_file, key)
    print("WARNING: Tampering was not detected!")
except InvalidTag:
    print("SUCCESS: TAMPERING DETECTED!")
    print("AES-256-GCM authentication verification failed.")
except Exception as e:
    print("Decryption rejected:", type(e).__name__)

if os.path.exists(output_file):
    os.remove(output_file)

