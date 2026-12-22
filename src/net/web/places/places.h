#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define PLACES_ADDRESS_MOST 8192

namespace net {

	struct place {

		bool secure = false;
		bool socket = false;
		stock::text host;
		uint16_t port = 0;
		stock::text path;

	};

	bool place_read ( const stock::text& address, place& out );

	bool place_door ( const stock::text& from, place& out );

	bool place_onward ( const place& from, const stock::text& to, place& out );

	stock::text place_called ( const place& of );

	bool place_same_door ( const place& a, const place& b );

}