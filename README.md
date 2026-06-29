# HTTP Server & Client

A minimal HTTP/1.1 server and client written in C from scratch, with no external dependencies beyond the standard POSIX networking APIs.

## Overview

This project implements a basic HTTP/1.1 file server and an accompanying command-line client. The server serves static files from its working directory, and the client sends GET requests and prints the full response to stdout.

## Features

- HTTP/1.1 GET request handling
- Static file serving from the working directory
- Proper HTTP response codes: `200 OK`, `404 Not Found`, `500 Internal Server Error`
- `Content-Type`, `Content-Length`, and `Connection: close` response headers
- Lightweight client for making requests and printing responses

## Project Structure

```
.
├── server.c      # HTTP server implementation
├── client.c      # HTTP client implementation
├── index.html    # Default page served at /
└── Makefile      # Build configuration
```

## Requirements

- GCC
- POSIX-compatible OS (Linux or macOS)
- GNU Make

## Building

```bash
make
```

This compiles both `server` and `client` binaries. To clean up build artifacts:

```bash
make clean
```

## Usage

### Server

Start the server from the directory containing your files (e.g. `index.html`):

```bash
./server
```

The server will listen on port `8080` and serve files relative to its working directory. Requests to `/` default to `index.html`.

### Client

```bash
./client [path]
```

| Argument | Description | Default |
|---|---|---|
| `path` | The URL path to request | `/` |

**Examples:**

```bash
# Request the default index page
./client

# Request a specific file
./client /index.html
```

The full HTTP response (headers + body) is printed to stdout.

## How It Works

### Server

1. Binds to `0.0.0.0:8080` and listens for incoming TCP connections.
2. Reads and parses the raw HTTP request, extracting the method, path, and headers.
3. Maps the request path to a file on disk relative to the working directory.
4. Responds with the appropriate HTTP status and streams the file content as the body.
5. Closes the connection after each response (`Connection: close`).

### Client

1. Connects to `127.0.0.1:8080` via TCP.
2. Builds and sends an HTTP/1.1 GET request for the specified path.
3. Reads the response in chunks and prints it to stdout.

## Limitations

- Single-threaded; handles one connection at a time.
- Only supports GET requests.
- No MIME type detection beyond `text/html`.
- No support for directory listing.
- Hardcoded to `127.0.0.1:8080` on the client side.
