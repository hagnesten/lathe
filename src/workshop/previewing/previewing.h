#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "gui/game/stage/stage.h"
#include "code/live/screen/screen.h"
#include "workshop/actions/actions.h"

#define PREVIEWING_SIZES 9
#define PREVIEWING_MARKS 3
#define PREVIEWING_FACES 4096u
#define PREVIEWING_NONE -1

namespace workshop {

	struct preview_size {

		const char* name = "";
		const char* title = "";
		int32_t width = 0;
		int32_t height = 0;

	};

	struct previewing_state {

		gui::stage stage;
		code::live_screen screen;
		int32_t size = 0;
		bool safe = true;
		bool boxes = false;
		bool picking = true;
		bool active = false;
		stock::text picked;
		int32_t hovered = PREVIEWING_NONE;
		stock::list < stock::text > folded;
		float fit [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float scale = 1.0f;
		int32_t width = 0;
		int32_t height = 0;

	};

	extern const preview_size previewing_sizes [ PREVIEWING_SIZES ];

	void previewing_register ( action_registry& registry );

	void previewing_place ( previewing_state& kept, const project* game, float x, float y, float width, float height );

	const gui::stage* previewing_shown ( const action_context& at );

	int32_t previewing_find ( const gui::stage& on, const stock::text& path );

	int32_t previewing_under ( const previewing_state& kept, float x, float y );

	void previewing_match ( gui::stage& to, const gui::stage& from );

	void previewing_pair ( float first, const char* between, float second, stock::writer& out );

	void previewing_write ( const gui::stage& on, int32_t trace, stock::writer& out );

	bool previewing_size ( action_context& at, const action_values& given, action_result& out );

	bool previewing_show ( action_context& at, const action_values& given, action_result& out );

	bool previewing_pick ( action_context& at, const action_values& given, action_result& out );

	bool previewing_tree ( action_context& at, const action_values& given, action_result& out );

	bool previewing_audit ( action_context& at, const action_values& given, action_result& out );

}