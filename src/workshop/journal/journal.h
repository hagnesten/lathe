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

	enum class journal_state : uint8_t {

		DONE,
		TAKEN_BACK,
		PAST

	};

	struct journal_step {

		stock::text title;
		stock::text actor;
		stock::list < journal_op > ops;
		journal_state state = journal_state::DONE;
		bool turning = false;
		bool own = true;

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
		bool shared = false;
		stock::list < journal_step > sent;

	};

	void journal_open ( document& doc, const char* name, world::world& in, world::scene_set& set, uint32_t scene );

	void journal_begin ( document& doc, const char* title, const char* actor );

	bool journal_end ( document& doc );

	void journal_cancel ( document& doc );

	stock::text journal_capture ( const world::world& in, world::entity one, int32_t type );

	bool journal_record ( document& doc, uint64_t id, int32_t type, const stock::text& before, const char* title );

	void journal_place_last ( document& doc, uint64_t id );

	bool journal_order ( document& doc, uint64_t id, int32_t order );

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

	int32_t journal_turned ( const document& doc, bool forward );

	bool journal_turn ( document& doc, bool forward );

	bool journal_rebase ( document& doc, journal_step& step, bool careful );

	bool journal_allowed ( const document& doc, const journal_op& op );

	stock::text journal_words ( const document& doc, uint64_t id, const stock::text& type_name );

	stock::text journal_now ( const document& doc, const journal_op& op );

	bool journal_dirty ( const document& doc );

	void journal_saved ( document& doc );

	void journal_merge ( journal_step& step );

	void journal_mark_changes ( document& doc );

	void journal_unlink ( document& doc, world::entity target, stock::list < journal_op >& out );

	bool journal_links ( const world::world& in, const world::type_record& record, const uint8_t* cell, world::entity target, stock::list < int32_t >& out, int32_t base );

	bool journal_fail ( document& doc, const char* what );

	world::entity journal_entity ( const document& doc, uint64_t id );

	int32_t journal_type ( const document& doc, const char* name );

}