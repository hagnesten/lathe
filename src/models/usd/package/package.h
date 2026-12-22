#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define PACKAGE_ALIGN 64
#define PACKAGE_END 22
#define PACKAGE_END_REACH 65536
#define PACKAGE_ENTRY 46
#define PACKAGE_LOCAL 30
#define PACKAGE_END_MARK 0x06054B50u
#define PACKAGE_ENTRY_MARK 0x02014B50u
#define PACKAGE_LOCAL_MARK 0x04034B50u

namespace models {

	struct package_entry {

		int64_t from = 0;
		int64_t size = 0;

	};

	struct package {

		stock::list < uint8_t > bytes;
		stock::table < stock::text, package_entry > entries;
		stock::text first;

	};

	bool package_is ( const uint8_t* bytes, int64_t size );

	uint32_t package_number ( const package& held, int64_t at, int32_t bytes );

	bool package_open ( package& out, stock::text& why );

	void package_put ( stock::list < uint8_t >& out, uint64_t value, int32_t bytes );

	void package_write ( const stock::list < stock::text >& names, const stock::list < stock::list < uint8_t > >& files, stock::list < uint8_t >& out );

	bool package_file ( const package& held, const stock::text& name, stock::list < uint8_t >& out );

}