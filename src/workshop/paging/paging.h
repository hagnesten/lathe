#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/pages/pages.h"
#include "play/presenting/presenting.h"
#include "workshop/actions/actions.h"
#include "workshop/drafting/drafting.h"
#include "workshop/previewing/previewing.h"

#define PAGING_NONE -1
#define PAGING_SCREENS 3
#define PAGING_FACES 8192u

namespace workshop {

	enum class paging_grip : int32_t {

		NONE,
		HOLD,
		MOVE,
		SIZE,
		CARRY

	};

	struct paging_sheet {

		stock::text path;
		uint64_t followed = 0;
		uint64_t holder = 0;
		int32_t node = PAGING_NONE;
		int32_t hovered = PAGING_NONE;
		bool beside = false;
		bool boxes = false;
		previewing_state shown [ PAGING_SCREENS ];
		stock::list < play::page_place > places [ PAGING_SCREENS ];
		play::page_sheet draft;
		paging_grip grip = paging_grip::NONE;
		int32_t screen = 0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float now_x = 0.0f;
		float now_y = 0.0f;
		int32_t into = PAGING_NONE;
		int32_t place = 0;
		bool drops = false;

	};

	struct page_edit {

		stock::text path;
		stock::text before;
		play::page_sheet made;

	};

	extern const draft_kind paging_draft;

	void paging_register ( action_registry& registry );

	bool paging_open ( const action_values& given, page_edit& out, stock::text& why );

	bool paging_keep ( action_context& at, page_edit& edit, const char* title, int32_t node, action_result& out );

	bool paging_which ( const page_edit& edit, const action_values& given, const char* name, bool top, int32_t& node, action_result& out );

	int32_t paging_parent ( const play::page_sheet& of, int32_t node );

	int32_t paging_rank ( const play::page_sheet& of, int32_t node );

	int32_t paging_count ( const play::page_sheet& of, int32_t parent );

	void paging_cut ( play::page_sheet& of, int32_t node, stock::list < play::page_node >& out );

	int32_t paging_insert ( play::page_sheet& into, int32_t parent, int32_t place, const stock::list < play::page_node >& from );

	bool paging_create ( action_context& at, const action_values& given, action_result& out );

	bool paging_panel ( action_context& at, const action_values& given, action_result& out );

	bool paging_add ( action_context& at, const action_values& given, action_result& out );

	bool paging_set ( action_context& at, const action_values& given, action_result& out );

	bool paging_place ( action_context& at, const action_values& given, action_result& out );

	bool paging_move ( action_context& at, const action_values& given, action_result& out );

	bool paging_copy ( action_context& at, const action_values& given, action_result& out );

	bool paging_wrap ( action_context& at, const action_values& given, action_result& out );

	bool paging_part ( action_context& at, const action_values& given, action_result& out );

	bool paging_remove ( action_context& at, const action_values& given, action_result& out );

	bool paging_given ( action_context& at, const action_values& given, action_result& out );

	bool paging_read ( action_context& at, const action_values& given, action_result& out );

	bool paging_show ( action_context& at, const action_values& given, action_result& out );

}