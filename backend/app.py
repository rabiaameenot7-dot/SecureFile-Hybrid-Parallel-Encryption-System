
import os
import uuid

from flask import Flask, jsonify, request, send_file
from werkzeug.utils import secure_filename

from services.encryption import encrypt_file, decrypt_file
from services.security_logger import log_event, log_warning, log_error

app = Flask(__name__)

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

UPLOAD_FOLDER = os.path.join(BASE_DIR, "uploads")
ENCRYPTED_FOLDER = os.path.join(BASE_DIR, "encrypted")
DECRYPTED_FOLDER = os.path.join(BASE_DIR, "decrypted")

for folder in [UPLOAD_FOLDER, ENCRYPTED_FOLDER, DECRYPTED_FOLDER]:
    os.makedirs(folder, exist_ok=True)

# Generate a permanent 32-byte key if one does not exist
KEY_FILE = os.path.join(BASE_DIR, ".secret_key")

if not os.path.exists(KEY_FILE):
    with open(KEY_FILE, "wb") as key_file:
        key_file.write(os.urandom(32))
    os.chmod(KEY_FILE, 0o600)

with open(KEY_FILE, "rb") as key_file:
    SECRET_KEY = key_file.read()


@app.after_request
def add_cors_headers(response):
    response.headers["Access-Control-Allow-Origin"] = "*"
    response.headers["Access-Control-Allow-Headers"] = "Content-Type"
    response.headers["Access-Control-Allow-Methods"] = "GET, POST, OPTIONS"
    return response


@app.route("/")
def home():
    return jsonify({
        "project": "SecureFile",
        "status": "Backend Running Successfully",
        "message": "SecureFile Flask API is working"
    })


@app.route("/status")
def status():
    return jsonify({
        "encryption": "AES-256-GCM",
        "integrity": "SHA-256",
        "security_logging": "Enabled",
        "system": "Ready"
    })


@app.route("/encrypt", methods=["POST"])
def encrypt():

    if "file" not in request.files:
        log_warning("Encryption failed: No file uploaded")
        return jsonify({"error": "No file uploaded"}), 400

    file = request.files["file"]

    if file.filename == "":
        log_warning("Encryption failed: No file selected")
        return jsonify({"error": "No file selected"}), 400

    original_name = secure_filename(file.filename)

    if not original_name:
        log_warning("Encryption failed: Invalid filename")
        return jsonify({"error": "Invalid filename"}), 400

    file_id = uuid.uuid4().hex

    input_path = os.path.join(
        UPLOAD_FOLDER, file_id + "_" + original_name
    )

    encrypted_name = file_id + ".enc"
    encrypted_path = os.path.join(ENCRYPTED_FOLDER, encrypted_name)

    try:
        file.save(input_path)

        file_hash = encrypt_file(
            input_path, encrypted_path, SECRET_KEY
        )

        os.remove(input_path)

        log_event(f"File encrypted successfully: {encrypted_name}")

        return jsonify({
            "message": "File encrypted successfully",
            "encrypted_file": encrypted_name,
            "sha256": file_hash,
            "algorithm": "AES-256-GCM"
        })

    except Exception as error:
        log_error(f"Encryption failed: {type(error).__name__}")

        if os.path.exists(input_path):
            os.remove(input_path)

        if os.path.exists(encrypted_path):
            os.remove(encrypted_path)

        return jsonify({
            "error": "File encryption failed"
        }), 500


@app.route("/decrypt/<filename>", methods=["GET"])
def decrypt(filename):

    if not filename.endswith(".enc") or secure_filename(filename) != filename:
        log_warning(f"Decryption rejected: Invalid filename {filename}")
        return jsonify({"error": "Invalid encrypted filename"}), 400

    encrypted_path = os.path.join(ENCRYPTED_FOLDER, filename)

    if not os.path.isfile(encrypted_path):
        log_warning(f"Decryption failed: File not found {filename}")
        return jsonify({"error": "Encrypted file not found"}), 404

    decrypted_name = filename[:-4] + "_decrypted"
    decrypted_path = os.path.join(DECRYPTED_FOLDER, decrypted_name)

    try:
        file_hash = decrypt_file(
            encrypted_path, decrypted_path, SECRET_KEY
        )

    except Exception as error:
        log_error(f"Decryption failed for {filename}: {type(error).__name__}")

        if os.path.exists(decrypted_path):
            os.remove(decrypted_path)

        return jsonify({
            "error": "Decryption failed. File may be damaged or key is incorrect."
        }), 400

    log_event(f"File decrypted successfully: {filename}")

    response = send_file(
        decrypted_path,
        as_attachment=True,
        download_name=decrypted_name
    )

    response.headers["X-SHA256"] = file_hash
    return response


if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=True)







