#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/scenes/scenes.h"

#define JOURNAL_LOST -1

namespace workshop {

	typedef bool ( *journal_writer ) ( const stock::text& path, const stock::text& text, stock::text& why );

	struct journal_op {

		uint64_t id = 0;
		stock::text type;
		stock::text before;
		stock::text after;
		stock::text file;
		journal_writer write = nullptr;

	};

	struct journal_step {

		stock::text title;
		stock::text actor;
		stock::list < journal_op > ops;

	};

	struct document {

		stock::text name;
		world::world* in = nullptr;
		world::scene_set* set = nullptr;
		uint32_t scene = 0;
		stock::list < journal_step > steps;
		int32_t at = 0;
		int32_t saved = 0;
		bool open = false;
		journal_step pending;
		stock::text problem;

	};

	void journal_open ( document& doc, const char* name, world::world& in, world::scene_set& set, uint32_t scene );

	void journal_begin ( document& doc, const char* title, const char* actor );

	bool journal_end ( document& doc );

	void journal_cancel ( document& doc );

	stock::text journal_capture ( const world::world& in, world::entity one, int32_t type );

	bool journal_record ( document& doc, uint64_t id, int32_t type, const stock::text& before, const char* title );

	uint64_t journal_create ( document& doc );

	bool journal_destroy ( document& doc, uint64_t id );

	bool journal_set ( document& doc, uint64_t id, const char* path, const char* values );

	bool journal_fill ( document& doc, uint64_t id, const char* type_name, const char* json );

	bool journal_add ( document& doc, uint64_t id, const char* type_name );

	bool journal_remove ( document& doc, uint64_t id, const char* type_name );

	bool journal_move ( document& doc, uint64_t id, uint64_t parent, int32_t order );

	bool journal_file ( document& doc, const char* path, const stock::text& before, const stock::text& after, journal_writer write, const char* title );

	bool journal_undo ( document& doc );

	bool journal_redo ( document& doc );

	bool journal_apply ( document& doc, const journal_op& op, bool forward );

	bool journal_dirty ( const document& doc );

	void journal_saved ( document& doc );

	void journal_merge ( journal_step& step );

	bool journal_fail ( document& doc, const char* what );

	world::entity journal_entity ( const document& doc, uint64_t id );

	int32_t journal_type ( const document& doc, const char* name );

}