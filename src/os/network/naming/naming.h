#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"

#define NAMING_NAME_MOST 253
#define NAMING_LABEL_MOST 63
#define NAMING_REPLY_MOST 1232
#define NAMING_LINKS_MOST 16
#define NAMING_FOUND_MOST 16
#define NAMING_SERVERS_MOST 3
#define NAMING_TRIES 2
#define NAMING_WAIT 2000000000ll
#define NAMING_PORT 53
#define NAMING_KIND_V4 1
#define NAMING_KIND_ALIAS 5
#define NAMING_KIND_V6 28
#define NAMING_UNKNOWN 3
#define NAMING_ENDINGS_MOST 6

namespace os {

	bool naming_allows ( const stock::text& name );

	void naming_ask ( const stock::text& name, uint16_t number, uint16_t kind, stock::list < uint8_t >& out );

	bool naming_name ( const uint8_t* bytes, int32_t size, int32_t& at, stock::text& out );

	bool naming_read ( const uint8_t* bytes, int32_t size, const stock::text& name, uint16_t number, uint16_t kind, stock::list < net_address >& out );

	void naming_hosts ( const char* letters, int32_t size, const stock::text& name, stock::list < net_address >& out );

	void naming_servers ( const char* letters, int32_t size, stock::list < net_address >& out );

	void naming_endings ( const char* letters, int32_t size, const stock::text& name, stock::list < stock::text >& out );

	bool naming_word ( const char* letters, int32_t size, int32_t& at, stock::text& out );

	bool naming_line_end ( const char* letters, int32_t size, int32_t& at );

	bool naming_find ( const stock::text& name, stock::list < net_address >& out );

	void naming_look ( const stock::text& name, stock::list < net_address >& out );

	bool naming_ask_server ( const net_address& server, const stock::text& name, uint16_t kind, stock::list < net_address >& out );

}