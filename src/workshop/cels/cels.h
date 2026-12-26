#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"
#include "image/aseprite/sheet/sheet.h"
#include "play/cels/shelf/shelf.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct cels_view {

		stock::text clip;
		stock::text point = stock::text ( "pivot" );
		int32_t step = 0;
		int32_t held = 0;
		int64_t began = 0;
		float scroll = 0.0f;
		float turn = 0.0f;
		stock::vector2 drag;
		bool still = false;
		bool dragging = false;

	};

	struct cels_seen {

		const world::world* in = nullptr;
		int32_t at = 0;
		int32_t steps = 0;
		int64_t forgotten = 0;

	};

	struct cels_edit {

		uint64_t id = 0;
		world::entity one;
		stock::text file;
		stock::text before;
		play::cel_sheet made;

	};

	void cels_register ( action_registry& registry );

	world::entity cels_sprite ( action_context& at, const action_values& given, uint64_t& id, action_result& out );

	bool cels_open ( action_context& at, const action_values& given, cels_edit& out, action_result& said );

	bool cels_store ( action_context& at, cels_edit& edit, const char* title, action_result& out );

	void cels_show ( action_context& at, const cels_edit& edit, const char* title );

	void cels_settle ( document& doc, cels_seen& seen );

	bool cels_write ( const stock::text& path, const stock::text& text, stock::text& why );

	stock::text cels_text ( const play::cel_sheet& from );

	bool cels_number ( const action_values& given, const char* name, float& into );

	void cels_from_aseprite ( const image::aseprite_file& file, const image::aseprite_sheet& sheet, play::cel_sheet& out );

	void cels_slices ( const image::aseprite_file& file, play::cel_sheet& out );

	bool cels_frames ( const char* letters, int32_t most, const stock::list < play::cel_step >& before, stock::list < play::cel_step >& out );

	void cels_carry ( const stock::list < play::cel_step >& before, stock::list < play::cel_step >& into );

	stock::text cels_frames_text ( const play::cel_clip& clip );

	play::cel_clip* cels_clip_find ( cels_edit& edit, const char* name, action_result& out );

	bool cels_create ( action_context& at, const action_values& given, action_result& out );

	bool cels_clip ( action_context& at, const action_values& given, action_result& out );

	bool cels_step ( action_context& at, const action_values& given, action_result& out );

	bool cels_look ( action_context& at, const action_values& given, action_result& out );

	bool cels_point ( action_context& at, const action_values& given, action_result& out );

	bool cels_pivot ( action_context& at, const action_values& given, action_result& out );

	bool cels_trace ( action_context& at, const action_values& given, action_result& out );

	bool cels_trace_frame ( play::cel_sheet& into, int32_t frame, const image::picture& from, float tolerance );

	bool cels_remove ( action_context& at, const action_values& given, action_result& out );

	bool cels_use ( action_context& at, const action_values& given, action_result& out );

	bool cels_list ( action_context& at, const action_values& given, action_result& out );

}