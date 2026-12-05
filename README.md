# RemoteShell: Remote Command Execution Using TCP Sockets in C

## Aim

To demonstrate client-server communication and remote command execution over TCP/IP sockets using standard POSIX C, without any external libraries. Terminal output is coloured with ANSI escape codes.

---

## How It Works

- **Server (`server.c`):** Creates a TCP socket (`socket`), enables address reuse (`setsockopt`), binds to a port on `INADDR_ANY` (`bind`), listens for incoming connections (`listen`), and accepts one client at a time (`accept`). For each received command, it runs the command via `popen(cmd, "r")`, reads the output with `fread()`, sends it back over the socket (or `[no output]` if empty), and appends a `<<END>>\n` marker.
- **Client (`client.c`):** Creates a TCP socket (`socket`), connects to the server's IP and port (`connect`), prompts the user with `remoteshell> `, sends commands to the server, and prints the response until `<<END>>` arrives. Typing `exit` closes the connection.

---

## Flow Diagram

```text
+-----------------------+                        +-----------------------+
|        SERVER         |                        |        CLIENT         |
+-----------------------+                        +-----------------------+
| socket()              |                        |                       |
| setsockopt()          |                        |                       |
| bind(INADDR_ANY:port) |                        |                       |
| listen(backlog=5)     |                        |                       |
| accept()  <-----------|-- TCP Handshake -------| socket()              |
|                       |                        | connect(ip, port)     |
|                       |                        |                       |
| recv(cmd) <-----------|-- "ls" ----------------| fgets() -> send(cmd)  |
| popen(cmd, "r")       |                        |                       |
| fread() -> send(out)  |-- output + <<END>> --->| recv() -> print       |
|                       |                        |                       |
| recv(cmd) <-----------|-- "exit" --------------| send("exit")          |
| close(client_fd)      |                        | close(sock)           |
| (loop to accept())    |                        | exit                  |
+-----------------------+                        +-----------------------+
```

---

## Build and Run

> **Note:** Uses standard POSIX C headers (`<sys/socket.h>`, `<netinet/in.h>`, `<arpa/inet.h>`, `<unistd.h>`). Run on Linux, macOS, or Windows via WSL.

### Build
```bash
make
```
*(Or build individually with `make server` / `make client`, and clean binaries with `make clean`.)*

### Run (in two separate terminals)

**Terminal 1 — Start the Server:**
```bash
./server 5003
```

**Terminal 2 — Start the Client:**
```bash
./client 127.0.0.1 5003
```

---

## Sample Output

### Client Terminal
```text
Connected to RemoteShell server
remoteshell> pwd
/mnt/c/Users/chait/OneDrive/Desktop/RemoteShell
remoteshell> ls
Makefile
README.md
client
client.c
server
server.c
remoteshell> date
Wed Dec  2 13:33:24 UTC 2026
remoteshell> whoami
chaithanya
remoteshell> echo hello
hello
remoteshell> exit
```

### Server Terminal
```text
SERVER waiting for CLIENT on port 5003...
Client connected: 127.0.0.1
[client 127.0.0.1] pwd
[client 127.0.0.1] ls
[client 127.0.0.1] date
[client 127.0.0.1] whoami
[client 127.0.0.1] echo hello
[client 127.0.0.1] exit
Client disconnected: 127.0.0.1
```

---

## Socket Functions Used

| Function | Description |
| :--- | :--- |
| `socket()` | Creates a new TCP/IP communication endpoint (`AF_INET`, `SOCK_STREAM`). |
| `setsockopt()` | Configures socket options such as `SO_REUSEADDR` to allow quick port reuse. |
| `bind()` | Associates the server socket with a local IP address (`INADDR_ANY`) and port. |
| `listen()` | Marks the server socket as passive to accept incoming connection requests. |
| `accept()` | Blocks until a client connects and returns a new socket descriptor for that client. |
| `connect()` | Establishes a TCP connection from the client socket to the server's IP and port. |
| `send()` | Transmits data (commands or command output) over a connected TCP socket. |
| `recv()` | Receives incoming bytes from a connected TCP socket. |
| `close()` | Closes a socket file descriptor and releases associated resources. |
| `htons()` | Converts a 16-bit port number from host byte order to network byte order. |
| `inet_addr()` | Converts a dotted-quad IPv4 string into a network-byte-order binary address. |
| `inet_ntop()` | Converts a binary IPv4 address into a human-readable string. |

---

## Limitations

- **Single client at a time:** The server handles one client sequentially without threads or `fork()`, so other clients wait until the active client sends `exit`.
- **No authentication or encryption:** Commands are sent in plaintext with no login, password, or access control.
- **Demo use only:** Intended strictly for educational/demo use on `localhost` (`127.0.0.1`), not for untrusted networks.
