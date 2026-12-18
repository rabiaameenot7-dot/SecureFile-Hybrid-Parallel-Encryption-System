const API_URL = "http://127.0.0.1:5000";

let encryptedFilename = null;

async function encryptFile() {
    const file = document.getElementById("fileInput").files[0];
    const status = document.getElementById("status");

    if (!file) {
        status.innerText = "Please select a file first!";
        return;
    }

    status.innerText = "Encrypting file...";

    const formData = new FormData();
    formData.append("file", file);

    try {
        const response = await fetch(`${API_URL}/encrypt`, {
            method: "POST",
            body: formData
        });

        const result = await response.json();

        if (!response.ok) {
            throw new Error(result.error);
        }

        encryptedFilename = result.encrypted_file;

        status.innerText =
            "Encryption Successful!\n" +
            "Algorithm: " + result.algorithm + "\n" +
            "SHA-256: " + result.sha256 + "\n" +
            "Encrypted File: " + encryptedFilename;

    } catch (error) {
        status.innerText = "Error: " + error.message;
    }
}

async function decryptFile() {
    const status = document.getElementById("status");

    if (!encryptedFilename) {
        status.innerText = "Please encrypt a file first!";
        return;
    }

    status.innerText = "Decrypting file...";

    try {
        const response = await fetch(
            `${API_URL}/decrypt/${encodeURIComponent(encryptedFilename)}`
        );

        if (!response.ok) {
            throw new Error("Decryption failed");
        }

        const blob = await response.blob();
        const url = URL.createObjectURL(blob);
        const link = document.createElement("a");

        link.href = url;
        link.download = encryptedFilename.replace(".enc", "_decrypted");

        document.body.appendChild(link);
        link.click();
        link.remove();
        URL.revokeObjectURL(url);

        status.innerText = "Decryption Successful! File downloaded.";

    } catch (error) {
        status.innerText = "Error: " + error.message;
    }
}

