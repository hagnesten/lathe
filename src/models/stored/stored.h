#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

#define STORED_MARK 0x364C444D4854414Cull
#define STORED_MARK_BEFORE_FAR 0x354C444D4854414Cull
#define STORED_MARK_BEFORE_FLAKES 0x344C444D4854414Cull
#define STORED_MARK_BEFORE_TINTS 0x334C444D4854414Cull
#define STORED_MARK_BEFORE_FACES 0x324C444D4854414Cull
#define STORED_MARK_BEFORE_THIN 0x314C444D4854414Cull
#define STORED_BARE_VERTEX 48
#define STORED_NAME_MOST 65536
#define STORED_BYTES_MOST 0x70000000

namespace models {

	struct stored_tape {

		stock::list < uint8_t >* out = nullptr;
		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool bad = false;
		bool thin = true;
		bool faces = true;
		bool tints = true;
		bool flakes = true;
		bool far = true;

	};

	bool stored_is ( const uint8_t* bytes, int64_t size );

	bool stored_write ( const model& from, stock::list < uint8_t >& out );

	bool stored_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	bool stored_sound ( const model& made );

	void stored_bytes ( stored_tape& tape, void* data, int64_t size );

	int32_t stored_count ( stored_tape& tape, int32_t count, int64_t least );

	void stored_text ( stored_tape& tape, stock::text& value );

	void stored_flag ( stored_tape& tape, bool& value );

	void stored_model ( stored_tape& tape, model& one );

	void stored_bare_vertices ( stored_tape& tape, stock::list < model_vertex >& values );

	void stored_part ( stored_tape& tape, model_part& one );

	void stored_node ( stored_tape& tape, model_node& one );

	void stored_clip ( stored_tape& tape, model_clip& one );

	template < typename type >
	void stored_value ( stored_tape& tape, type& value ) {

		stored_bytes ( tape, &value, sizeof ( type ) );

	}

	template < typename type >
	void stored_plain ( stored_tape& tape, stock::list < type >& values ) {

		values.resize ( stored_count ( tape, values.count ( ), sizeof ( type ) ) );
		stored_bytes ( tape, values.data ( ), static_cast < int64_t > ( values.count ( ) ) * static_cast < int64_t > ( sizeof ( type ) ) );

	}

}