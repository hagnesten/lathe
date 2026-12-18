#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define ARCHIVES_MAGIC "!<arch>\n"
#define ARCHIVES_HEADER_SIZE 60
#define ARCHIVES_IMPORT_CODE 0
#define ARCHIVES_IMPORT_DATA 1
#define ARCHIVES_IMPORT_CONST 2
#define ARCHIVES_NAME_ORDINAL 0
#define ARCHIVES_NAME_PLAIN 1
#define ARCHIVES_NAME_NO_PREFIX 2
#define ARCHIVES_NAME_UNDECORATE 3
#define ARCHIVES_NAME_EXPORT_AS 4

namespace code {

	struct archive_member {

		stock::text name;
		int64_t header = 0;
		int64_t offset = 0;
		int64_t size = 0;
		bool loaded = false;

	};

	struct archive_file {

		stock::text path;
		stock::list < uint8_t > bytes;
		stock::list < archive_member > members;
		stock::table < stock::text, int32_t > symbols;

	};

	struct import_entry {

		stock::text symbol;
		stock::text dll;
		stock::text name;
		uint16_t hint = 0;
		uint16_t machine = 0;
		bool by_ordinal = false;
		uint8_t kind = ARCHIVES_IMPORT_CODE;

	};

	bool archive_is ( const uint8_t* bytes, int64_t size );

	bool archive_read ( stock::list < uint8_t >& bytes, const char* path, archive_file& out, stock::writer& why );

	bool archive_index_members ( archive_file& out, stock::writer& why );

	int32_t archive_member_at ( const archive_file& from, int64_t header );

	bool import_read ( const uint8_t* bytes, int64_t size, import_entry& out, stock::writer& why );

	stock::text import_strip ( const stock::text& symbol, bool undecorate );

	int64_t archive_decimal ( const uint8_t* bytes, int32_t width, bool& fine );

}