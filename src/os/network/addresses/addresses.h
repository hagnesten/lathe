#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define ADDRESSES_GROUPS 8
#define ADDRESSES_TEXT_MOST 64

namespace os {

	enum class address_family : uint8_t {

		NONE,
		V4,
		V6

	};

	struct net_address {

		address_family family = address_family::NONE;
		uint8_t bytes [ 16 ] = { };
		uint16_t port = 0;
		uint32_t scope = 0;

	};

	bool address_parse ( const char* letters, int32_t size, net_address& out );

	bool address_parse ( const char* letters, net_address& out );

	bool address_parse_v4 ( const char* letters, int32_t size, uint8_t* out );

	bool address_parse_v6 ( const char* letters, int32_t size, uint8_t* out );

	bool address_parse_port ( const char* letters, int32_t size, uint16_t& out );

	stock::text address_print ( const net_address& of );

	bool address_same ( const net_address& a, const net_address& b );

	uint64_t address_hash ( const net_address& of );

	net_address address_loopback ( address_family family, uint16_t port );

	net_address address_toward ( const net_address& peer );

	net_address address_moved ( const net_address& from, uint16_t port );

	net_address address_every ( address_family family, uint16_t port );

	bool address_is_loopback ( const net_address& of );

	bool address_is_every ( const net_address& of );

}