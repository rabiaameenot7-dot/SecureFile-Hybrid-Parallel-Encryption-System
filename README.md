# SecureFile – Hybrid Parallel File Encryption System

## Project Overview

SecureFile is a Linux-based Hybrid Parallel File Encryption System developed as a Parallel and Distributed Computing (PDC) and Cybersecurity project.

The system provides secure file encryption and decryption while demonstrating different parallel processing techniques using C++, OpenMP, MPI, and Hybrid MPI + OpenMP.

It uses AES-256-GCM encryption to protect file confidentiality and SHA-256 hashing to verify file integrity.

## Key Features

- Secure file encryption and decryption.
- AES-256-GCM authenticated encryption.
- SHA-256 file integrity verification.
- Tampering detection.
- Security activity logging.
- Sequential processing.
- OpenMP shared-memory parallel processing.
- MPI distributed-memory processing.
- Hybrid MPI + OpenMP processing.
- Web-based user interface.

## Technologies Used

| Technology | Purpose |
|---|---|
| C++ | Parallel processing implementation |
| Python | Backend development |
| Flask | Web application framework |
| OpenMP | Shared-memory parallelism |
| MPI | Distributed-memory parallelism |
| HTML, CSS, JavaScript | Frontend development |
| OpenSSL | Cryptographic operations |
| AES-256-GCM | File encryption |
| SHA-256 | Integrity verification |
| Kali Linux | Development environment |

## Processing Approaches

1. **Sequential Processing:** Processes file data through a single processing flow.
2. **OpenMP Processing:** Uses multiple threads to process file chunks.
3. **MPI Processing:** Distributes file data among multiple processes.
4. **Hybrid MPI + OpenMP:** Combines distributed processes and shared-memory threads.

## System Workflow

1. User selects a file through the web interface.
2. Flask backend receives the file.
3. The selected processing approach is executed.
4. The system generates an encrypted file.
5. During decryption, data authenticity is verified.
6. Security activities are recorded in logs.

## Security Features

- AES-256-GCM protects file contents.
- SHA-256 verifies file integrity.
- Authentication detects unauthorized modifications.
- Security logging records important events.

## Project Structure

- `backend/` – Python and Flask backend.
- `frontend/` – HTML, CSS, and JavaScript interface.
- `cpp/` – C++ parallel processing implementations.
- `outputs/` – Reserved for generated output files and results.
- Python test scripts – Encryption, benchmarking, and tampering tests.

## Installation and Setup

This project is designed for a Linux environment.

Required components include:

- Python 3
- Flask
- OpenSSL
- OpenMPI
- C++ compiler
- OpenMP support
- Required Python packages

For complete installation and execution instructions, refer to **INSTALLATION.md**.

## Documentation

For detailed information about the project architecture, functionality, security features, and implementation, refer to **DOCUMENTATION.md**.

## Project Team

- Laiba Imran
- Rida Fatima
- Rabia Ameen

## Academic Information

**Course:** Parallel and Distributed Computing Lab  
**Class:** INFT-6A  
**University:** Khwaja Fareed University of Engineering and Information Technology (KFUEIT)  
**Submitted To:** Sir Hamza

## Author

**Rabia Ameen**  
BS Information Technology  
KFUEIT

## Project Purpose

The primary objective of SecureFile is to demonstrate how parallel and distributed computing techniques can improve file processing while maintaining confidentiality, integrity, and security.

## Future Enhancements

- Support for larger files.
- Additional processing configurations.
- Detailed performance graphs.
- Additional user authentication features.
