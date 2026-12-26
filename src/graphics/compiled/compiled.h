#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "os/threading/locks/locks.h"
#include "shade/program/program.h"

#define COMPILED_MARK 0x44414853
#define COMPILED_VERSION 1
#define COMPILED_FILE "shaders.kept"
#define COMPILED_IDLE_MOST 20
#define COMPILED_BYTES_MOST 268435456ll

namespace graphics {

	struct compiled_head {

		uint32_t mark = COMPILED_MARK;
		uint32_t version = COMPILED_VERSION;
		uint32_t sum = 0;
		int32_t bytes = 0;
		int64_t program_size = 0;
		int64_t program_modified = 0;

	};

	struct compiled_piece {

		shade::compile_key key;
		int32_t idle = 0;
		stock::list < uint8_t > bytes;

	};

	struct compiled_shelf {

		stock::list < compiled_piece > pieces;
		stock::lookup at;
		stock::text path;
		int32_t found = 0;
		int32_t made = 0;

	};

	struct compiled_state {

		os::lock lock;
		compiled_shelf* shelf = nullptr;

	};

	extern compiled_state compiled_now;

	extern const shade::compile_keeper compiled_keeper;

	bool compiled_find ( const shade::compile_key& key, shade::result& into );

	void compiled_add ( const shade::compile_key& key, const shade::result& from );

	int32_t compiled_at ( const compiled_shelf& shelf, const shade::compile_key& key );

	bool compiled_program ( compiled_head& head );

	bool compiled_read ( compiled_shelf& shelf );

	void compiled_open ( const stock::text& folder );

	void compiled_told ( int32_t& found, int32_t& made );

	bool compiled_write ( const compiled_shelf& shelf );

	void compiled_close ( );

}