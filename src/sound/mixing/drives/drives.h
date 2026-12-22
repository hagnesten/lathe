#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/desk/desk.h"

namespace sound {

	bool drives_read ( desk_reader& reader );

	bool drives_read_target ( desk_reader& reader, desk_drive& made );

	bool drives_read_source ( desk_reader& reader, desk_drive& made );

	bool drives_read_point ( desk_reader& reader, desk_drive& made );

	void drives_write ( const desk_drive& one, stock::lines_writer& out );

	bool drives_range ( const desk& in, const desk_drive& one, float& least, float& most );

	bool drives_even ( const desk& in, const desk_drive& one );

	int32_t drives_find ( const desk& in, const char* bus, const char* effect, const char* setting );

	void drives_put ( desk_drive& one, const desk_point& point );

	float drives_value ( const desk_drive& one, float at, bool even );

	stock::text drives_name ( const desk_drive& one );

}