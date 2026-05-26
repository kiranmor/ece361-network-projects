# ECE361 — UDP File Transfer

**Course:** ECE361 — Computer Networks, University of Toronto  
**Language:** C  

A UDP-based file transfer system implemented in C on UNIX, built using 
Berkeley socket API. Transfers binary and text files between a client 
and server with packet fragmentation and stop-and-wait acknowledgement.

## How it Works
1. Client sends `ftp` handshake to server
2. Server replies `yes` to confirm transfer can start
3. Client fragments the file into 1000-byte packets
4. Each packet is sent and acknowledged before the next is sent
5. Server reassembles and saves the file

## Packet Format
Each packet is serialized as a colon-separated string:
total_frag:frag_no:size:filename:filedata
- `total_frag` — total number of fragments the file is split into
- `frag_no` — sequence number of this fragment (starting from 1)
- `size` — size of the data in this packet (0 to 1000 bytes)
- `filename` — name of the file being transferred
- `filedata` — up to 1000 bytes of binary file data

Binary data is handled with `memcpy` to avoid null-termination issues.

## How to Run
```bash
# On server machine
./server <port>

# On client machine  
./deliver <server-address> <port>
ftp <filename>
```

## Files
- `deliver.c` — client program
- `server.c` — server program
