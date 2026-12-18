# Installation and Setup Guide

## Project: SecureFile – Hybrid Parallel File Encryption System

### Requirements
- Kali Linux or compatible Linux distribution
- Python 3
- C++ compiler (G++)
- OpenMP
- MPI / OpenMPI
- OpenSSL
- Flask
- Required Python packages

### 1. Update Linux packages

```bash
sudo apt update
sudo apt upgrade
```

### 2. Install development tools

```bash
sudo apt install python3 python3-pip python3-venv g++ make libomp-dev openmpi-bin libopenmpi-dev libssl-dev
```

### 3. Set up the project

Navigate to the project directory.

### 4. Install Python dependencies

Install the packages listed in the project's dependency file, if provided.

### 5. Configure the application

Review the backend configuration and ensure that secret keys are stored securely and are not committed to the public repository.

### 6. Run the application

Follow the Flask application entry point and configuration provided in the backend source code.

### 7. Compile C++ modules

Use the appropriate compiler and flags for each processing module:
- Sequential
- OpenMP
- MPI
- Hybrid MPI + OpenMP

Refer to the actual source files and project configuration for exact build commands.

### 8. Testing

Test encryption, decryption, integrity verification, and tampering detection using non-sensitive sample files.

## Note

Exact execution commands depend on the source code and dependencies included in the repository. This guide should be updated after validating the installation on a Linux system.
