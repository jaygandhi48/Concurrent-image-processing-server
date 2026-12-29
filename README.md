# Concurrent Image Processing Server

A multithreaded TCP client-server application written in C for network-based image processing. This project explores systems programming, concurrency, network communication, memory management and computer vision using OpenCV.

## Features

- TCP client-server communication using POSIX sockets.
- Concurrent client handling using POSIX threads.
- Mutex-based shared-resource synchronisation.
- Semaphore-based connection limiting.
- Binary communication protocol parsing and serialisation.
- Face detection and replacement using OpenCV Haar cascade classifiers.
- Signal-driven server statistics using SIGHUP.
- Dynamic memory allocation and resource management.
- Input validation and communication error handling.

## Architecture

```mermaid
flowchart TD
    A[Client 1] --> S[TCP Server]
    B[Client 2] --> S
    C[Client N] --> S

    S --> L[Connection Limiter]

    L --> T1[Worker Thread 1]
    L --> T2[Worker Thread 2]
    L --> T3[Worker Thread N]

    T1 --> M[Shared Resource Synchronisation]
    T2 --> M
    T3 --> M

    M --> P[OpenCV Image Processing]
    P --> R[Response Generation]

    S --> ST[Server Statistics]
```

The server follows a thread-per-client architecture, allowing multiple clients to communicate with the server concurrently.

Mutexes protect shared resources, while semaphores control the number of simultaneous client connections.

## Technology Stack

| Technology | Purpose |
|---|---|
| C | Core application development |
| POSIX Threads | Concurrent client handling |
| TCP/IP | Network communication |
| Mutexes | Shared-resource synchronisation |
| Semaphores | Connection management |
| OpenCV | Image processing and face detection |
| POSIX Signals | Runtime statistics reporting |
| Make | Build automation |
| Linux | Target development environment |

## Project Structure

```text
.
├── uqfaceclient.c    # TCP client implementation
├── uqfacedetect.c    # Multithreaded server implementation
├── Makefile          # Build configuration
└── README.md
```

## Building

### Prerequisites

- Linux environment
- GCC
- Make
- POSIX thread support
- OpenCV 3.4.x with legacy C API support

### Compilation

```bash
make
```

The original build configuration was designed for a university Linux environment. OpenCV dependencies, classifier paths and other environment-specific resources may require modification before building independently.

## Usage

### Start the server

```bash
./uqfacedetect 10 10000000 8080
```

| Argument | Description |
|---|---|
| `10` | Maximum simultaneous client connections |
| `10000000` | Maximum accepted image size in bytes |
| `8080` | TCP listening port |

### Detect faces

```bash
./uqfaceclient 8080 --detect input.jpg --outputimage output.jpg
```

### Replace detected faces

```bash
./uqfaceclient 8080 --detect input.jpg --replaceimage replacement.jpg --outputimage output.jpg
```

### Request server statistics

```bash
kill -SIGHUP <server-pid>
```

The server implements reporting for:

- Currently connected clients.
- Completed client connections.
- Face detection requests.
- Face replacement requests.
- Invalid requests.

## Engineering Concepts

This project provided practical experience in:

- Low-level systems programming.
- Concurrent software architecture.
- Thread synchronisation and mutual exclusion.
- Network socket programming.
- Binary data representation and communication protocols.
- Operating system signals.
- Dynamic memory management.
- Resource allocation and cleanup.
- Integration with external C libraries.
- Software debugging and error handling.

## Current Status

This project is an academic prototype. Core functionality has been implemented, although some bugs and edge cases remain.

## Future Improvements

- [ ] Improve handling of partial TCP reads and writes.
- [ ] Resolve remaining bugs and edge cases.
- [ ] Conduct memory safety analysis using Valgrind.
- [ ] Add automated integration and regression tests.
- [ ] Benchmark performance under concurrent workloads.
- [ ] Improve build portability and dependency management.
- [ ] Explore a thread-pool architecture for improved scalability.
- [ ] Implement graceful server shutdown.

## Academic Context

Originally developed as part of CSSE2310 — Computer Systems Principles and Programming at the University of Queensland in 2025.

The project demonstrates the practical application of operating systems, networking, concurrent programming and computer vision concepts.

## Author

**Jay Gandhi**

Bachelor of Computer Science / Mathematics  
The University of Queensland

[GitHub](https://github.com/jaygandhi48) | [LinkedIn](https://www.linkedin.com/in/jay-gandhi-44jg)
