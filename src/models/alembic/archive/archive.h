#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define ARCHIVE_HEAD 16
#define ARCHIVE_DEEPEST 64
#define ARCHIVE_OBJECTS_MOST 1000000
#define ARCHIVE_WORK_MOST 268435456ll
#define ARCHIVE_DATA 0x8000000000000000ull
#define ARCHIVE_HASHES 32
#define ARCHIVE_KEY 16
#define ARCHIVE_EXTENT_MOST 255
#define ARCHIVE_ACYCLIC 1.0e300

namespace models {

	enum class archive_kind : uint8_t {

		COMPOUND,
		SCALAR,
		ARRAY

	};

	enum class archive_pod : uint8_t {

		TRUTH,
		UINT8,
		INT8,
		UINT16,
		INT16,
		UINT32,
		INT32,
		UINT64,
		INT64,
		REAL16,
		REAL32,
		REAL64,
		WORDS,
		WIDE_WORDS,
		COUNT

	};

	struct archive_piece {

		int64_t at = 0;
		int64_t size = 0;

	};

	struct archive_timing {

		double cycle = 0.0;
		stock::list < double > times;

	};

	struct archive_property {

		stock::text name;
		stock::text notes;
		uint64_t group = 0;
		int32_t samples = 0;
		int32_t first = 0;
		int32_t last = 0;
		int32_t timing = 0;
		int32_t extent = 1;
		archive_kind kind = archive_kind::COMPOUND;
		archive_pod pod = archive_pod::TRUTH;

	};

	struct archive_object {

		stock::text name;
		stock::text schema;
		uint64_t values = 0;
		int32_t parent = -1;

	};

	struct archive {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t work = 0;
		stock::list < uint8_t > kept;
		stock::list < stock::text > notes;
		stock::list < archive_timing > timings;
		stock::list < archive_object > objects;
		stock::text why;

	};

	struct archive_reader {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool bad = false;

	};

	bool archive_open ( const uint8_t* bytes, int64_t size, archive& out );

	bool archive_fail ( archive& from, const char* why );

	bool archive_group ( archive& from, uint64_t at, stock::list < uint64_t >& out );

	bool archive_child ( const archive& from, uint64_t group, int32_t which, uint64_t& out );

	bool archive_data ( archive& from, uint64_t at, archive_piece& out );

	bool archive_timings ( archive& from, const archive_piece& piece );

	bool archive_notes ( archive& from, const archive_piece& piece );

	bool archive_objects ( archive& from, uint64_t group, int32_t parent, int32_t depth );

	stock::text archive_note ( const stock::text& notes, const char* key );

	bool archive_properties ( archive& from, uint64_t group, stock::list < archive_property >& out );

	const archive_property* archive_find ( const stock::list < archive_property >& in, const char* name );

	int32_t archive_stored ( const archive_property& one, int32_t sample );

	bool archive_sample ( archive& from, const archive_property& one, int32_t sample, archive_piece& out );

	double archive_time ( const archive& from, const archive_property& one, int32_t sample );

	int32_t archive_width ( archive_pod pod );

	bool archive_reals ( archive& from, const archive_property& one, int32_t sample, stock::list < float >& out );

	bool archive_wholes ( archive& from, const archive_property& one, int32_t sample, stock::list < int32_t >& out );

	bool archive_doubles ( archive& from, const archive_property& one, int32_t sample, stock::list < double >& out );

	double archive_real_at ( const uint8_t* at, archive_pod pod );

	uint64_t archive_take ( archive_reader& from, int32_t bytes );

	stock::text archive_take_text ( archive_reader& from, uint64_t size );

}