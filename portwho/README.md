## THIS VERSION HAS A PROBLEM OF SHELL INJECTION(FIXED IN V2)
WHY? because in the given code system() passes the strings passed on as argument directly to shell, so what an evil person can do it something like below
- `./portwho x;touch key.pem`

something like this, which opens your key(or any secure file) without you explicitly wanted to.

# portwho

`portwho` is a small command-line utility that uses `lsof` to find process names associated with network sockets. You can search all network sockets, filter by TCP or UDP, and optionally filter by port number or service name.

## Requirements

- A C compiler (the Makefile uses `gcc`)
- `make`
- `lsof`, `awk`, and `sort` available on your `PATH`

The program uses the `lsof -i` interface, which is available on common Unix-like systems such as Linux and macOS. Depending on your system permissions, `lsof` may show only sockets owned by your user. Run it with appropriate privileges if you need to inspect other users' processes.

## Build

From the project directory:

```sh
make
```

This creates the `portwho` executable in the current directory. To remove it:

```sh
make clean
```

You can also compile directly with the same options as the Makefile:

```sh
gcc main.c -o portwho -Wall -Wextra -std=c11
```

## Usage

```text
./portwho [port-or-service] [tcp|udp]
./portwho [tcp|udp]
```

The protocol is optional and case-insensitive. A port must be a decimal number from `1` through `65535`. If the first argument is neither a number nor `tcp`/`udp`, it is treated as a service name.

Examples:

```sh
# Show process names for all network sockets
./portwho

# Show processes using port 8080, regardless of protocol
./portwho 8080

# Show processes using TCP port 8080
./portwho 8080 tcp

# Show processes using UDP port 5353
./portwho 5353 udp

# Show processes using any TCP socket
./portwho tcp

# Search by service name (as understood by lsof)
./portwho http
./portwho http tcp
```

There is no `--help` flag; running `./portwho` without arguments performs an unfiltered search. Invalid argument counts or invalid port/protocol values print an error or usage information.

## Output

Before running the search, the program prints the `lsof` pipeline it is about to execute. It then prints unique process names from the matching sockets, sorted alphabetically. The output contains process names only—not PIDs, local/remote addresses, or socket details.

The underlying command is equivalent to:

```sh
lsof -nP -i[ TCP|UDP ][:port-or-service] | awk 'NR>1 {print $1}' | sort -u
```

`-nP` tells `lsof` not to resolve hostnames or port numbers. The `awk` and `sort` stages remove the header and produce a sorted, unique list of process names.

## Notes and limitations

- If `lsof` is not installed, the search cannot run. Install it using your system's package manager.
- Permission restrictions can result in incomplete results.
- Service names are inserted directly into a shell command by the current implementation. Use only conventional, trusted service names; do not pass untrusted input or shell metacharacters as a service name. Numeric ports and the `tcp`/`udp` protocol arguments are the safer options.
