#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "play/deciding/deciding.h"
#include "workshop/shell/shell.h"

#define MINDS_LABEL_WIDTH 80.0f
#define MINDS_SIDE_SHARE 0.42f
#define MINDS_SIDE_LEAST 220.0f
#define MINDS_SIDE 320.0f
#define MINDS_STEP_INDEX 100
#define MINDS_TEST_INDEX 200
#define MINDS_FACT_INDEX 300
#define MINDS_VALUE_WIDTH 72.0f

namespace workshop {

	void views_deciding ( shell& made );

	void views_deciding_follow ( shell& made );

	stock::text views_deciding_path ( const world::world& in, uint64_t id );

	gui::glyph views_deciding_glyph ( play::mind_kind kind );

	stock::writer views_deciding_line ( const shell& made, const char* action );

	bool views_deciding_live ( const shell& made, const play::decided_file& file, lathe::mind& now, play::mind_state& state );

	void views_deciding_bar ( shell& made, const play::decided_file& file, bool editing, stock::text& wanted );

	void views_deciding_steps ( shell& made, const play::decided_file& file, const play::mind_state* state );

	void views_deciding_side ( shell& made, const play::decided_file& file, const lathe::mind* now, float width, bool editing, stock::text& wanted );

	bool views_deciding_field ( shell& made, const char* label, const stock::text& shown, int32_t index, stock::text& typed );

	bool views_deciding_choice ( shell& made, const char* label, const char* shown, const stock::list < stock::text >& names, int32_t index, int32_t& picked );

	bool views_deciding_cross ( shell& made, const char* words, int32_t index );

	void views_deciding_step ( shell& made, const play::mind_tree& of, stock::text& wanted );

	void views_deciding_more ( shell& made, const play::mind_node& one, play::mind_kind above, stock::text& wanted );

	void views_deciding_tests ( shell& made, const play::mind_tree& of, stock::text& wanted );

	void views_deciding_facts ( shell& made, const play::mind_tree& of, const lathe::mind* now, bool editing, stock::text& wanted );

}