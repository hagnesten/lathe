#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/guests/sheets/sheets.h"

#define UNSEALING_OLDEST 14
#define UNSEALING_NEWEST 64
#define UNSEALING_LONG 22
#define UNSEALING_HEAD 20
#define UNSEALING_HEAD_LONG 48
#define UNSEALING_FIELDS_MOST 1048576
#define UNSEALING_NODES_MOST 67108864
#define UNSEALING_SHARED 0x80000000u
#define UNSEALING_ALIGNED 0x4000u
#define UNSEALING_SCRIPT 114
#define UNSEALING_WORDS 1188

namespace content {

	enum class seal_kind : uint8_t {

		GROUP,
		WHOLE,
		NATURAL,
		REAL,
		WORDS,
		LINK,
		OTHERS

	};

	struct seal_field {

		int32_t name = 0;
		int32_t name_size = 0;
		int32_t type = 0;
		int32_t type_size = 0;
		int32_t size = 0;
		int32_t end = 0;
		uint32_t flags = 0;
		uint8_t level = 0;
		bool many = false;
		seal_kind kind = seal_kind::GROUP;

	};

	struct seal_type {

		int32_t kind = 0;
		int32_t first = 0;
		int32_t count = 0;
		bool stripped = false;

	};

	struct seal_object {

		int64_t id = 0;
		int64_t from = 0;
		int64_t size = 0;
		int32_t type = 0;
		bool stripped = false;

	};

	struct seal_reader {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int64_t start = 0;
		int32_t version = 0;
		int32_t depth = 0;
		bool turned = false;
		bool ended = false;
		const char* wrong = nullptr;
		stock::list < seal_field > fields;
		stock::list < seal_type > types;
		stock::list < seal_object > objects;
		stock::list < stock::text > beside;
		sheet& out;

	};

	extern constinit const char unsealing_words [ UNSEALING_WORDS ];

	bool unsealing_is ( const uint8_t* bytes, int64_t size );

	bool unsealing_read ( const uint8_t* bytes, int64_t size, sheet& out, stock::text& why );

	bool unsealing_head ( seal_reader& reader );

	bool unsealing_type ( seal_reader& reader );

	bool unsealing_fields ( seal_reader& reader, seal_type& into );

	bool unsealing_word ( seal_reader& reader, uint32_t place, int64_t words, int64_t size, int32_t& at, int32_t& length );

	seal_kind unsealing_kind ( const seal_reader& reader, const seal_field& field );

	bool unsealing_objects ( seal_reader& reader );

	bool unsealing_beside ( seal_reader& reader );

	bool unsealing_object ( seal_reader& reader, const seal_object& from );

	bool unsealing_value ( seal_reader& reader, int32_t field, int32_t into );

	bool unsealing_list ( seal_reader& reader, int32_t field, int32_t into );

	bool unsealing_entry ( seal_reader& reader, int32_t field, int32_t into );

	bool unsealing_group ( seal_reader& reader, int32_t field, int32_t into );

	bool unsealing_link ( seal_reader& reader, int32_t field, int32_t into );

	void unsealing_plain ( seal_reader& reader, const seal_field& field, int32_t into );

	void unsealing_text ( seal_reader& reader, int32_t into, const char* letters, int32_t size );

	void unsealing_hex ( seal_reader& reader, int32_t into, int64_t count, int32_t step );

	int32_t unsealing_named ( seal_reader& reader, int32_t into, const char* name );

	bool unsealing_called ( const seal_reader& reader, int32_t at, int32_t size, const char* name );

	uint64_t unsealing_take ( seal_reader& reader, int32_t size );

	int64_t unsealing_whole ( seal_reader& reader, int32_t size );

	bool unsealing_has ( seal_reader& reader, int64_t size );

	void unsealing_even ( seal_reader& reader );

	bool unsealing_fail ( seal_reader& reader, const char* wrong );

}