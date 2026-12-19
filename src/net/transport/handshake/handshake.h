#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/network/addresses/addresses.h"
#include "net/transport/packets/packets.h"

#define HANDSHAKE_SECRET_BYTES 32
#define HANDSHAKE_WINDOW 10000000000ll

namespace net {

	void handshake_token ( const uint8_t* secret, const os::net_address& from, uint64_t salt, int64_t window, uint8_t* out );

	bool handshake_token_fine ( const uint8_t* secret, const os::net_address& from, uint64_t salt, int64_t now, const uint8_t* token );

	bool handshake_same ( const uint8_t* a, const uint8_t* b, int32_t size );

}