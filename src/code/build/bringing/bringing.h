#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define BRINGING_MARK 0x4B4453454854414Cull
#define BRINGING_FOLDER "sdk"
#define BRINGING_INSIDE "lathe"
#define BRINGING_HEADER "lathe.h"
#define BRINGING_BASICS "basics.h"
#define BRINGING_VERSION "LATHE_SDK_VERSION "
#define BRINGING_NAME_MOST 1024u
#define BRINGING_MOST 0x4000000

namespace code {

	struct bringing_end {

		uint64_t mark = 0;
		uint64_t size = 0;
		uint64_t hash = 0;

	};

	struct bringing_head {

		uint32_t name = 0;
		uint32_t size = 0;

	};

	bool bringing_fits ( const stock::text& sdk );

	bool bringing_pack ( const stock::text& folder, stock::list < uint8_t >& out );

	bool bringing_look ( const stock::text& program, bringing_end& end, int64_t& from );

	bool bringing_drop ( const stock::text& program );

	bool bringing_add ( const stock::text& program, const stock::text& folder );

	bool bringing_unpack ( const stock::list < uint8_t >& packed, const stock::text& folder );

	bool bringing_open ( const stock::text& program, const stock::text& home, stock::text& sdk );

}