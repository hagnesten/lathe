#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/text/text.h"

#define RIGHTS_MOST 64
#define RIGHTS_NAME_MOST 64

namespace net {

	struct rights_held {

		bool every = false;
		stock::list < stock::text > names;

	};

	int32_t rights_find ( const rights_held& of, const char* name );

	bool rights_has ( const rights_held& of, const char* name );

	bool rights_set ( rights_held& of, const char* name, bool on );

	void rights_write ( const rights_held& of, stock::pack_writer& out );

	bool rights_read ( stock::pack_reader& in, rights_held& out );

}