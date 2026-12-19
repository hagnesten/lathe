#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "content/turned/turned.h"
#include "graphics/turning/turning.h"
#include "image/picture/picture.h"
#include "gpu/device/device.h"

#define TURNING_SHEETS_MOST 256
#define TURNING_FLAT_NORMAL 128
#define TURNING_SHOWN_COLOR 0
#define TURNING_SHOWN_NORMALS 1
#define TURNING_SHOWN_DEPTH 2

namespace workshop {

	struct turning_state {

		bool ready = false;
		stock::text path;
		stock::text loaded_for;
		stock::text model;
		stock::text clips;
		stock::text angles;
		stock::text pitch;
		stock::text rate;
		stock::text cell;
		bool lit = true;
		stock::text palette;
		stock::text outline;
		content::turned_sheet sheet;
		bool exists = false;
		bool checked = false;
		bool stale = true;
		stock::text status;
		int32_t row = 0;
		int32_t shown = TURNING_SHOWN_COLOR;
		stock::text browse;
		bool processor = false;

	};

	stock::text turning_root ( const action_context& at );

	stock::text turning_full ( const stock::text& root, const stock::text& path );

	bool turning_device ( bool processor, gpu::device& out, stock::text& why );

	void turning_words ( const char* letters, bool spaces, stock::list < stock::text >& out );

	stock::text turning_joined ( const stock::list < stock::text >& words, const char* between );

	bool turning_palette ( const stock::text& root, const content::turned_sheet& sheet, stock::list < uint32_t >& out, stock::text& why );

	bool turning_outline ( const stock::text& value, uint32_t& out );

	void turning_finish ( const content::turned_sheet& sheet, const graphics::turning_sheet& drawn, const stock::list < uint32_t >& palette, image::picture& color, image::picture& normals, image::picture& depth );

	bool turning_write ( const stock::text& file, const image::picture& made, stock::text& why );

	bool turning_run ( gpu::device on, const stock::text& root, const stock::text& path, content::turned_sheet& sheet, stock::text& why );

	bool turning_turn ( bool processor, const stock::text& root, const stock::text& path, content::turned_sheet& sheet, stock::text& why );

	void turning_list ( const stock::text& root, stock::list < stock::text >& out );

	bool turning_settings ( const action_values& given, content::turned_sheet& sheet, stock::text& why );

	void turning_register ( action_registry& registry );

	bool turning_make ( action_context& at, const action_values& given, action_result& out );

	bool turning_update ( action_context& at, const action_values& given, action_result& out );

	bool turning_check ( action_context& at, const action_values& given, action_result& out );

	bool turning_use ( action_context& at, const action_values& given, action_result& out );

	bool turning_open ( action_context& at, const action_values& given, action_result& out );

	void turning_state_load ( turning_state& kept, const stock::text& root );

	void turning_state_check ( turning_state& kept, const stock::text& root );

	stock::text turning_command ( const turning_state& kept );

}