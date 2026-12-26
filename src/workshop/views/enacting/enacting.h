#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "play/enacting/enacting.h"
#include "workshop/shell/shell.h"

#define DEEDS_DEED_INDEX 400
#define DEEDS_STEP_INDEX 420
#define DEEDS_TEST_INDEX 440
#define DEEDS_VALUE_INDEX 460
#define DEEDS_ROWS_EACH 64

namespace workshop {

	void views_enacting ( shell& made );

	void views_enacting_follow ( shell& made );

	stock::text views_enacting_path ( const world::world& in, uint64_t id );

	gui::glyph views_enacting_glyph ( play::deed_start start );

	gui::glyph views_enacting_glyph ( play::deed_act act );

	stock::writer views_enacting_line ( const shell& made, const char* action, bool deed );

	bool views_enacting_live ( const shell& made, lathe::deeds& now );

	void views_enacting_bar ( shell& made, const play::deed_book& of, bool editing, stock::text& wanted );

	void views_enacting_rows ( shell& made, const play::deed_book& of );

	void views_enacting_deed ( shell& made, const play::deed_book& of, stock::text& wanted );

	void views_enacting_step ( shell& made, const play::deed_book& of, stock::text& wanted );

	void views_enacting_tests ( shell& made, const play::deed_book& of, stock::text& wanted );

	void views_enacting_values ( shell& made, const play::deed_book& of, const lathe::deeds* now, bool editing, stock::text& wanted );

}