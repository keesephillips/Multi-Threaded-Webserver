# Multi-Threaded Web Server

## Developer: Keese Phillips

## About

A robust, userspace implementation of a concurrent HTTP web server written in C. This project simulates the behavior of a production-grade server, managing thread pools, request buffering, and concurrent file serving.

The system is designed to handle:

  - **Concurrent Request Handling:** Uses a fixed-size thread pool to serve multiple client requests simultaneously.
  - **Producer-Consumer Model:** Implements a bounded buffer to manage incoming HTTP requests between the main listener thread and worker threads.
  - **Synchronization:** Utilization of mutexes and condition variables to ensure thread safety and prevent race conditions.
  - **HTTP Protocol:** Parsing and processing of standard GET requests to serve static files (HTML, JPG, GIF, etc.).

## Installation & Compilation

**Prerequisites:**

  - GCC Compiler (or any standard C compiler)
  - Make
  - Linux/Unix environment (Ubuntu, MacOS, WSL)

**Build:** To compile the project, run the included Makefile:

```bash
make
```

**Clean:** To clean up build artifacts:

```bash
make clean
```

**Run:** To start the web server, run the executable with the required arguments:

```bash
./webserver <threads> <crash_rate>
```

*Example:* `./webserver 4 10`

## Supported Algorithms & Commands

The server uses a `FIFO` (First-In-First-Out) policy. Requests are processed in the exact order they arrive.

## File Structure

  - `webserver.c`: The main entry point. Sets up the listening socket, initializes the thread pool, and runs the main producer loop to accept connections.
  - `net.c`: Handles the logic for parsing HTTP requests and writing responses back to the client.
  - `client.c`: A simple client to test the server.
  - `webserver.h`: Header files defining the function prototypes and shared constants.
  - `Makefile`: Build script to compile the source code into the `webserver` and `client` executables and link necessary thread libraries (`-lpthread`).

## Technical Details

  - **Max Threads:** Configurable via command-line argument (defines the size of the worker pool).
  - **Crash Rate:** Configurable via command-line argument (defines the crash rate of the worker threads).
  - **Buffer Size:** Hardcoded to 10 requests.
  - **Protocol:** Supports HTTP/1.0 and HTTP/1.1 GET requests.
