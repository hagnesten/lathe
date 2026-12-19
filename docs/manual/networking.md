# Networking

Lathe's networking is written here, from the sockets up (`src/os/network` for the system side, `src/net` for everything above it). Games are server-authoritative: the server runs the world on the fixed tick and the clients send input and draw what the server says.

## Addresses

Addresses are written the usual way, with the port after a colon and IPv6 in brackets:

| Text | Meaning |
| --- | --- |
| `127.0.0.1:27015` | IPv4 loopback, port 27015 |
| `10.0.0.5` | an IPv4 address with no port (port 0) |
| `[::1]:27015` | IPv6 loopback, port 27015 |
| `[fe80::1%3]:27015` | an IPv6 link-local address on interface 3 |
| `::1` | IPv6 with no port; without brackets an IPv6 address cannot take a port |

IPv6 addresses print in the short form of RFC 5952: lowercase, leading zeros dropped, and the longest run of zero groups written as `::`. Host names are not looked up; give the address itself.

Port 0 asks the system for a free port. Everything Lathe opens on its own binds loopback only (`127.0.0.1` or `::1`), so no firewall prompt appears while you work.

Datagrams are at most 65507 bytes. Lathe keeps its own packets near 1200 bytes so they pass every path without being split by the network.

## Connections

Lathe's transport runs over UDP. A client connects in four packets:

1. The client sends a request with the game's protocol id, its version and a random salt, padded to 256 bytes.
2. The server answers with a challenge: a 16-byte token made from its secret, the client's address, the salt and the current ten-second window. The server keeps nothing for a request, and its answer is smaller than the request, so a forged sender address gains an attacker nothing.
3. The client sends the token back, padded to 256 bytes again.
4. The server checks the token against the sender's address and, if it holds and a slot is free, accepts with a session key and the client's slot number. A full server or a different version answers with a refusal that says why; a different protocol id gets no answer at all.

After that every packet carries a sequence number, the newest sequence it has received and a 32-bit field for the 32 before that, and ends in a CRC-32C seeded with the session key. A packet whose check fails, that is too short or too long, that names an unknown kind, or whose messages do not add up exactly is dropped whole and counted; nothing in it is used. Connected packets come only from the address that connected.

| Setting | Default | Meaning |
| --- | --- | --- |
| `protocol` | Lathe's id | a number of your own, so another game's clients are never answered |
| `version` | 1 | raise it when the messages your game sends change; older clients are told the server runs another version |
| `links_most` | 64 | connections a server takes |
| `timeout` | 5 s | a connection that hears nothing this long ends |
| `keep_alive` | 100 ms | an idle connection sends an empty packet this often |
| `retry`, `connect_most` | 100 ms, 5 s | how often a connecting client repeats itself, and when it gives up |
| `rate_least`, `rate_start`, `rate_most` | 4, 32, 128 KB/s | the sending budget of each connection |
| `message_most` | 1 MB | the largest reliable message |

A connection ends because the other side said goodbye (sent three times, so it arrives through loss), because it timed out, or because it was closed here. Each end is told to the game with the reason.

## Channels

Each connection has three channels:

| Channel | Use | Rules |
| --- | --- | --- |
| Unreliable | effects, voice-like streams | may be lost, repeated or arrive out of order; a message must fit one packet (about 1180 bytes); messages the budget cannot carry this tick are dropped |
| Sequenced | the newest state of one thing | may be lost; an older message never arrives after a newer one, and a message replaced before it was sent is never sent |
| Reliable | spawns, chat, commands, anything that must arrive | arrives exactly once and in order; resent when not acknowledged within about 1.25 round trips; messages over 1024 bytes are split into parts and put back together, up to `message_most` |

Round-trip time and loss are measured from acknowledgments. Each connection has a sending budget, a token bucket refilled at its rate: when more than a tenth of the packets in a round trip go missing the rate drops to 70%, at most once per round trip, and while nothing is lost and the game wants to send more it grows by 3% of `rate_most` each round trip. Packets carrying only acknowledgments are never held back by the budget and never ask for an answer.

## Network simulation

Every connection can run through a simulator that sits between the transport and the socket and acts on what is sent:

| Setting | Meaning |
| --- | --- |
| `delay` | added one-way delay |
| `jitter` | up to this much more or less delay for each packet, so packets cross |
| `loss` | the share of packets dropped |
| `duplicate` | the share sent twice |
| `reorder` | the share held back behind later ones |
| `rate`, `queue_most` | a bandwidth cap in bytes a second, and how much may wait in its queue before packets are dropped |
| `seed` | the random stream; the same seed and the same traffic give the same deliveries at the same times on every system |

Set it on both ends to simulate a path in both directions.