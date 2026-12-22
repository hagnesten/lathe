#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/numbers/random/random.h"
#include "stock/formats/lines/lines.h"
#include "stock/formats/scanning/scanning.h"

#define SETS_VERSION 1
#define SETS_EXTENSION ".sounds"
#define SETS_EXTENSION_SIZE 7
#define SETS_ORDERS 4
#define SETS_ENTRIES_MOST 1024
#define SETS_WAIT_MOST 3600.0f
#define SETS_WEIGHT_MOST 1000.0f

namespace sound {

	enum class set_order : int32_t {

		RANDOM,
		SHUFFLE,
		SEQUENCE,
		TOGETHER

	};

	struct set_span {

		float least = 0.0f;
		float most = 0.0f;

	};

	struct set_entry {

		stock::text path;
		float weight = 1.0f;
		float decibels = 0.0f;
		float pitch = 1.0f;
		stock::text when;
		stock::text is;

	};

	struct sound_set {

		set_order order = set_order::RANDOM;
		int32_t avoid = 1;
		set_span decibels;
		set_span pitch = { 1.0f, 1.0f };
		set_span wait;
		stock::list < set_entry > entries;

	};

	struct set_memory {

		stock::list < int32_t > bag;
		stock::list < int32_t > past;
		int32_t next = 0;

	};

	struct set_choice {

		stock::text name;
		stock::text value;

	};

	struct set_pick {

		stock::text path;
		float gain = 1.0f;
		float pitch = 1.0f;

	};

	extern const char* const sets_orders [ SETS_ORDERS ];

	bool sets_known ( const stock::text& path );

	bool sets_read ( const char* letters, int32_t size, sound_set& out, stock::text& why );

	bool sets_read_line ( stock::lines_scan& reader, sound_set& out );

	bool sets_read_span ( stock::lines_scan& reader, float least, float most, const char* what, set_span& out );

	bool sets_read_entry ( stock::lines_scan& reader, sound_set& out );

	stock::text sets_text ( const sound_set& made );

	void sets_write_span ( const char* name, const set_span& span, stock::lines_writer& out );

	void sets_choose ( stock::list < set_choice >& choices, const char* name, const char* value );

	void sets_fitting ( const sound_set& from, const stock::list < set_choice >& choices, stock::list < int32_t >& out );

	void sets_pick ( const sound_set& from, set_memory& memory, stock::random_state& chance, const stock::list < set_choice >& choices, stock::list < set_pick >& out );

	int32_t sets_pick_random ( const sound_set& from, set_memory& memory, stock::random_state& chance, const stock::list < int32_t >& fitting );

	int32_t sets_pick_shuffled ( set_memory& memory, stock::random_state& chance, const stock::list < int32_t >& fitting );

	int32_t sets_pick_next ( const sound_set& from, set_memory& memory, const stock::list < int32_t >& fitting );

}