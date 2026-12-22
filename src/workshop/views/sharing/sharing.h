#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define SHARING_NAME_WIDTH 160.0f
#define SHARING_TOOL_WIDTH 160.0f
#define SHARING_WIDE 640.0f

namespace workshop {

	void views_sharing ( shell& made );

	void views_sharing_start ( shell& made, stock::text& wanted );

	void views_sharing_people ( shell& made, stock::text& wanted );

	void views_sharing_person ( shell& made, const share_person& one, stock::text& wanted );

	void views_sharing_activity ( shell& made );

	void views_sharing_look ( shell& made, const share_place& at, bool show );

	stock::text views_sharing_choosers ( const shell& made, uint64_t id );

}