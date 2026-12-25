#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/decoding/decoding.h"
#include "workshop/actions/actions.h"

#define SHEETS_PIXELS 16
#define SHEETS_PIXELS_LEAST 0.01
#define SHEETS_PIXELS_MOST 100000
#define SHEETS_FILE_MOST 268435456ll

namespace workshop {

	void sheets_register ( action_registry& registry );

	bool sheets_bytes ( const stock::text& path, stock::list < uint8_t >& out, stock::text& why );

	bool sheets_moves ( const stock::text& path );

	bool sheets_find_picture ( const stock::text& root, stock::text& relative, stock::text& why );

	bool sheets_load ( const stock::text& root, stock::text& relative, image::aseprite_file& file, image::aseprite_sheet& sheet, stock::text& why );

	bool sheets_beside ( const stock::text& picture, const stock::text& part, stock::list < image::decoding_file >& out, stock::text& why );

	bool sheets_load_atlas ( const stock::text& picture, const stock::text& part,image::aseprite_file& out, stock::text& why );

	bool sheets_pixels ( const action_values& given, double fallback, double& out, stock::text& why );

	stock::text sheets_quoted ( const stock::text& value );

	bool sheets_flipbook ( document& doc, uint64_t id, const image::aseprite_clip& clip );

	bool sheets_create ( action_context& at, const action_values& given, action_result& out );

	bool sheets_clip ( action_context& at, const action_values& given, action_result& out );

	bool sheets_list ( action_context& at, const action_values& given, action_result& out );

}