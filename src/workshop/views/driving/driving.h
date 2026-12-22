#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/desk/desk.h"
#include "workshop/shell/shell.h"

#define DRIVING_FOLLOWS 3

namespace workshop {

	extern const char* const driving_follows [ DRIVING_FOLLOWS ];

	extern const char* const driving_follows_shown [ DRIVING_FOLLOWS ];

	void views_driving ( shell& made, stock::text& wanted );

	void views_driving_add ( shell& made, stock::text& wanted );

	void views_driving_one ( shell& made, const sound::desk_drive& one, stock::text& wanted );

	void views_driving_source ( shell& made, const sound::desk_drive& one, const stock::text& change, stock::text& wanted );

	void views_driving_points ( shell& made, const sound::desk_drive& one, stock::text& wanted );

	stock::text views_driving_target ( const char* action, const sound::desk_drive& one );

	stock::text views_driving_label ( const sound::desk_drive& one );

}