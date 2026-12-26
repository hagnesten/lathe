#pragma once

#include "play/session/session.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define TYPING_LINE_MOST 500

namespace play {

	struct typing_word {

		stock::text name;
		stock::text value;

	};

	struct typing_entry {

		stock::text name;
		stock::text tip;
		stock::text value;
		bool command = false;

	};

	struct typing_answer {

		bool fine = false;
		bool changed = false;
		stock::text words;

	};

	bool typing_split ( const stock::text& line, stock::list < typing_word >& out, stock::text& why );

	stock::text typing_short ( const stock::text& name );

	bool typing_named ( const world::type_record& record, const stock::text& name );

	int32_t typing_find ( const world::world& in, world::type_role role, const stock::text& name, stock::text& why );

	bool typing_put ( world::world& in, const world::type_record& record, const stock::text& path, const stock::text& value, uint8_t* bytes, stock::text& why );

	bool typing_command ( world::world& in, int32_t type, const stock::list < typing_word >& words, typing_answer& out );

	bool typing_setting ( world::world& in, const stock::list < typing_word >& words, typing_answer& out );

	const uint8_t* typing_held ( const world::world& in, int32_t type );

	stock::text typing_value ( const world::world& in, const world::field_record& field, const uint8_t* at );

	stock::text typing_takes ( const world::type_record& record );

	void typing_apply ( world::world& in, const stock::text& line, typing_answer& out );

	void typing_run ( play_state& state, const stock::text& line, typing_answer& out );

	void typing_entries ( const world::world& in, stock::list < typing_entry >& out );

	bool typing_sketches ( play_state& state, const stock::text& line, typing_answer& out );

	void typing_offers ( const play_state& state, const stock::text& begun, stock::list < typing_entry >& out );

	bool typing_before ( const typing_entry& a, const typing_entry& b );

}