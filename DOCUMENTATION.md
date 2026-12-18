# SecureFile – Project Documentation

## 1. Introduction

SecureFile is a Linux-based Hybrid Parallel File Encryption System developed for Parallel and Distributed Computing and Cybersecurity.

It combines file encryption with sequential, shared-memory, distributed-memory, and hybrid processing approaches.

## 2. Objectives

- Implement secure file encryption and decryption.
- Demonstrate sequential and parallel processing.
- Implement OpenMP and MPI.
- Combine MPI and OpenMP.
- Verify file integrity using SHA-256.
- Detect unauthorized file modifications.
- Provide a web-based interface.

## 3. System Architecture

### Frontend
HTML, CSS and JavaScript provide the user interface.

### Backend
Python and Flask manage file operations, encryption requests, decryption requests and security logging.

### Parallel Processing
C++ implements four processing approaches:
1. Sequential
2. OpenMP
3. MPI
4. Hybrid MPI + OpenMP

## 4. Security Implementation

### AES-256-GCM
Provides authenticated file encryption.

### SHA-256
Generates hash values for integrity verification.

### Tampering Detection
Detects unauthorized modifications through authentication verification.

### Security Logging
Records important security events.

## 5. Processing Approaches

Sequential processing uses one processing flow.

OpenMP distributes work among threads in shared memory.

MPI distributes work among multiple processes.

Hybrid MPI + OpenMP combines distributed processes with multiple threads.

## 6. Workflow

1. User selects a file.
2. Backend receives the file.
3. Selected processing approach executes.
4. Encrypted file is generated.
5. Decryption verifies authenticity.
6. Security events are logged.

## 7. Testing

The project report identifies tests for encryption, decryption, SHA-256 verification, tampering detection and all four processing approaches.

## 8. Future Enhancements

- Support for larger files.
- Additional processing configurations.
- Performance graphs.
- Additional user authentication features.

## 9. Academic Project Team

- Laiba Imran
- Rida Fatima
- Rabia Ameen

Course: Parallel and Distributed Computing Lab  
Class: INFT-6A  
University: KFUEIT
