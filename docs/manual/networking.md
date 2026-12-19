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