#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/scenes/scenes.h"

#define JOURNAL_LOST -1
#define JOURNAL_CROSSES "the two are in different scenes; a scene has to open on its own, so it cannot point into another"

namespace workshop {

	typedef bool ( *journal_writer ) ( const stock::text& path, const stock::text& text, stock::text& why );

	struct document;

	typedef void ( *journal_raiser ) ( void* self, document& doc );

	struct journal_op {

		uint64_t id = 0;
		stock::text type;
		stock::text before;
		stock::text after;
		stock::text file;
		journal_writer write = nullptr;
		uint32_t scene = 0;
		int32_t head = 0;
		int32_t tail = 0;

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

	struct scene_beside {

		uint32_t scene = 0;
		stock::text path;
		stock::text text;

	};

	struct journal_lost {

		uint64_t owner = 0;
		uint32_t key = 0;

	};

	struct document {

		stock::text name;
		world::world* in = nullptr;
		world::scene_set* set = nullptr;
		uint32_t scene = 0;
		uint32_t active = 0;
		stock::list < scene_beside > beside;
		stock::list < journal_step > steps;
		int32_t at = 0;
		int32_t saved = 0;
		bool open = false;
		bool follows = false;
		journal_step pending;
		stock::text problem;
		bool shared = false;
		stock::list < journal_step > sent;
		journal_raiser raise = nullptr;
		void* raise_for = nullptr;
		stock::list < uint64_t > raised;
		stock::list < uint64_t > reuse;
		stock::list < journal_lost > lost;
		bool raising = false;
		stock::text trouble;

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

	void journal_trim ( world::world& in, world::entity one, uint64_t id, const stock::text& text );

	void journal_apply_all ( document& doc, const stock::list < journal_op >& ops, bool forward );

	void journal_apply_run ( document& doc, const stock::list < const journal_op* >& run, bool forward );

	int32_t journal_turned ( const document& doc, bool forward );

	bool journal_turn ( document& doc, bool forward );

	bool journal_rebase ( document& doc, journal_step& step, bool careful );

	bool journal_allowed ( const document& doc, const journal_op& op );

	stock::text journal_words ( const document& doc, uint64_t id, const stock::text& type_name );

	stock::text journal_now ( const document& doc, const journal_op& op );

	bool journal_holds ( const document& doc, uint32_t scene );

	bool journal_shows ( const document& doc, world::entity one );

	uint32_t journal_into ( const document& doc );

	uint32_t journal_span ( const document& doc );

	uint32_t journal_home ( const document& doc, uint64_t id );

	bool journal_fresh ( const document& doc, world::entity one, stock::list < uint64_t >& family );

	bool journal_follow ( document& doc, world::entity one, uint32_t scene );

	uint32_t journal_reaches ( const document& doc, uint64_t id, const stock::text& lines );

	bool journal_crosses ( const document& doc, uint64_t id, const stock::text& lines );

	bool journal_stays ( document& doc, uint64_t id, int32_t type, const stock::text& before );

	bool journal_touched ( const document& doc, uint32_t scene );

	bool journal_dirty ( const document& doc );

	void journal_saved ( document& doc );

	void journal_merge ( journal_step& step );

	void journal_mark_gone ( document& doc, int32_t which );

	void journal_mark_changes ( document& doc );

	void journal_unlink ( document& doc, world::entity target, stock::list < journal_op >& out );

	bool journal_links ( world::world& in, const world::type_record& record, const uint8_t* cell, world::entity target, uint8_t* into );

	bool journal_fail ( document& doc, const char* what );

	world::entity journal_entity ( const document& doc, uint64_t id );

	int32_t journal_type ( const document& doc, const char* name );

}