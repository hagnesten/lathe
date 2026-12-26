#include "workshop/views/deciding/deciding.h"
#include "workshop/calling/calling.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/scene/scene.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tree/tree.h"
#include "play/characters/characters.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_deciding ( shell& made ) {

	gui::context& ui = made.ui;

	views_deciding_follow ( made );

	deciding_sheet& sheet = made.deciding;
	const play::decided_file* file = play::deciding_find ( sheet.path.get ( ) );
	int32_t box = gui::panel ( ui, "mind", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !file || file->plain.nodes.empty ( ) ) {

		int32_t said = gui::label_name ( ui, file ? file->problem.get ( ) : "Select an entity with a mind, or give one a mind with Component, Character, Mind", file ? gui::tone::DANGER : gui::tone::TEXT_DIM );

		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].tip = file ? file->problem : stock::text ( );
		gui::end ( ui );

		return;

	}

	lathe::mind now;
	play::mind_state state;
	bool live = views_deciding_live ( made, *file, now, state );
	bool editing = !made.play.playing;

	sheet.step = stock::clamp ( sheet.step, 0, file->plain.nodes.count ( ) - 1 );
	views_deciding_bar ( made, *file, editing, wanted );

	if ( !file->problem.empty ( ) ) {

		int32_t said = gui::label_name ( ui, file->problem.get ( ), gui::tone::DANGER );

		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].tip = file->problem;

	}

	int32_t body = gui::row ( ui, "mind body", made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * MINDS_SIDE_SHARE ), MINDS_SIDE_LEAST, MINDS_SIDE ) : MINDS_SIDE;

	gui::grow ( ui, body, 1.0f );
	views_deciding_steps ( made, *file, live ? &state : nullptr );
	views_deciding_side ( made, *file, live ? &now : nullptr, side, editing, wanted );
	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_deciding_follow ( shell& made ) {

	deciding_sheet& sheet = made.deciding;
	const world::world* in = shell_world ( made );
	stock::text path = in ? views_deciding_path ( *in, made.selected ) : stock::text ( );

	if ( made.selected != sheet.followed ) {

		sheet.followed = made.selected;

		if ( !path.empty ( ) ) {

			sheet.character = made.selected;
			sheet.step = path == sheet.path ? sheet.step : 0;
			sheet.path = path;

		}

	}

	if ( in && !sheet.path.empty ( ) && !( views_deciding_path ( *in, sheet.character ) == sheet.path ) )
		sheet.character = !path.empty ( ) && path == sheet.path ? made.selected : 0;

}

stock::text workshop::views_deciding_path ( const world::world& in, uint64_t id ) {

	world::entity one = id ? world::scenes_find ( in, id ) : world::entity ( );
	lathe::mind mind;

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.mind, mind ) )
		return stock::text ( );

	return stock::text ( world::cells_text ( in, mind.file ) );

}

gui::glyph workshop::views_deciding_glyph ( play::mind_kind kind ) {

	switch ( kind ) {

		case play::mind_kind::FIRST: return gui::glyph::BRANCH;
		case play::mind_kind::EACH: return gui::glyph::COLUMNS;
		case play::mind_kind::TOGETHER: return gui::glyph::LAYERS;
		case play::mind_kind::BEST: return gui::glyph::CHART;
		case play::mind_kind::ANY: return gui::glyph::SCATTER;
		case play::mind_kind::PLAN: return gui::glyph::TARGET;
		case play::mind_kind::FIND: return gui::glyph::SEARCH;
		case play::mind_kind::TAKE: return gui::glyph::PIN;
		case play::mind_kind::LEAVE: return gui::glyph::LEAVE;
		case play::mind_kind::ACT: return gui::glyph::PERSON;
		case play::mind_kind::GO: return gui::glyph::ROUTE;
		case play::mind_kind::WAIT: return gui::glyph::MOON;
		case play::mind_kind::SET: return gui::glyph::FLAG;
		default: return gui::glyph::TREE;

	}

}

stock::writer workshop::views_deciding_line ( const shell& made, const char* action ) {

	stock::writer line;

	line.add ( action_line ( action ).text ( "path", made.deciding.path ).take ( ) );

	return line;

}

bool workshop::views_deciding_live ( const shell& made, const play::decided_file& file, lathe::mind& now, play::mind_state& state ) {

	const world::world* in = made.play.playing ? shell_world ( made ) : nullptr;
	world::entity one = in && made.deciding.character ? world::scenes_find ( *in, made.deciding.character ) : world::entity ( );

	return one.valid ( ) && world::cells_read ( *in, one, in->types.mind, now ) && play::deciding_state_read ( *in, now, file.made, state );

}

void workshop::views_deciding_bar ( shell& made, const play::decided_file& file, bool editing, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const play::mind_tree& of = file.plain;
	int32_t step = made.deciding.step;
	const play::mind_node& one = of.nodes [ step ];
	int32_t bar = gui::row ( ui, "mind bar", made.look.space_small );
	stock::list < stock::text > kinds;
	int32_t picked = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	int32_t name = gui::label_name ( ui, stock::path_name ( made.deciding.path ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ name ].tip = made.deciding.path;
	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );

	if ( !editing ) {

		gui::end ( ui );

		return;

	}

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::mind_kind::COUNT ); i++ )
		kinds.push ( stock::text ( play::minds_kind_name ( static_cast < play::mind_kind > ( i ) ) ) );

	if ( gui::choice ( ui, "mind add", "Add step", kinds, picked ) && picked >= 0 && picked < kinds.count ( ) )
		wanted = views_deciding_line ( made, "mind_step_add" ).add ( " under=" ).number ( step ).add ( " kind=" ).add ( kinds [ picked ] ).take ( );

	int32_t place = 0;
	int32_t count = 0;

	for ( int32_t i = one.parent + 1; one.parent >= 0 && i < of.nodes [ one.parent ].end; i = of.nodes [ i ].end, count++ )
		place = i < step ? count + 1 : place;

	if ( shell_icon_tool ( made, "Move step up", "mind_step_move", gui::glyph::FRONT, gui::tone::NONE, step > 0 && place > 0 ) )
		wanted = views_deciding_line ( made, "mind_step_move" ).add ( " step=" ).number ( step ).add ( " under=" ).number ( one.parent ).add ( " at=" ).number ( place - 1 ).take ( );

	if ( shell_icon_tool ( made, "Move step down", "mind_step_move", gui::glyph::BACK, gui::tone::NONE, step > 0 && place < count - 1 ) )
		wanted = views_deciding_line ( made, "mind_step_move" ).add ( " step=" ).number ( step ).add ( " under=" ).number ( one.parent ).add ( " at=" ).number ( place + 1 ).take ( );

	if ( shell_icon_tool ( made, "Remove step", "mind_step_remove", gui::glyph::REMOVE, gui::tone::NONE, step > 0 ) )
		wanted = views_deciding_line ( made, "mind_step_remove" ).add ( " step=" ).number ( step ).take ( );

	gui::end ( ui );

}

void workshop::views_deciding_steps ( shell& made, const play::decided_file& file, const play::mind_state* state ) {

	gui::context& ui = made.ui;
	const play::mind_tree& of = file.plain;
	int32_t list = gui::scroller ( ui, "mind steps", 0.0f );

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < of.nodes.count ( ); i++ ) {

		const play::mind_node& one = of.nodes [ i ];
		int32_t row = ui.nodes.count ( );
		int32_t place = i < file.places.count ( ) ? file.places [ i ] : -1;
		bool active = state && place >= 0 && place < state->nodes.count ( ) && state->nodes [ place ].active;
		stock::writer words;

		words.add ( play::minds_title ( of, i ) );

		for ( const play::mind_test& test : one.when ) {

			words.add ( "  \xC2\xB7  " ).add ( test.fact ).letter ( ' ' ).add ( play::minds_check_name ( test.check ) );

			if ( test.check != play::mind_check::SET && test.check != play::mind_check::UNSET )
				words.letter ( ' ' ).real ( test.value );

		}

		if ( gui::tree_row ( ui, words.get ( ), views_deciding_glyph ( one.kind ), one.depth, one.end > i + 1 ? TREE_OPEN : TREE_LEAF, i == made.deciding.step, i ) == TREE_PICKED )
			made.deciding.step = i;

		ui.nodes [ row ].tip = stock::text ( play::minds_kind_name ( one.kind ) );

		if ( !active )
			continue;

		ui.nodes [ row ].ink = gui::tone::ACCENT;
		ui.nodes [ row ].icon_ink = gui::tone::ACCENT;

	}

	gui::end ( ui );

}

void workshop::views_deciding_side ( shell& made, const play::decided_file& file, const lathe::mind* now, float width, bool editing, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t side = gui::scroller ( ui, "mind side", made.look.space_small, made.look.space_small );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );

	if ( editing ) {

		views_deciding_step ( made, file.plain, wanted );
		views_deciding_tests ( made, file.plain, wanted );

	}

	views_deciding_facts ( made, file.plain, now, editing, wanted );
	gui::end ( ui );

}

bool workshop::views_deciding_field ( shell& made, const char* label, const stock::text& shown, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "mind line", made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, index ), MINDS_LABEL_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );
	bool kept = gui::field_kept ( gui::text_field ( ui, "mind value", shown.get ( ), typed, index ) ) && !( typed == shown );

	gui::grow ( ui, field, 1.0f );
	gui::end ( ui );

	return kept;

}

bool workshop::views_deciding_choice ( shell& made, const char* label, const char* shown, const stock::list < stock::text >& names, int32_t index, int32_t& picked ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "mind line", made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, index ), MINDS_LABEL_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );
	bool result = gui::choice ( ui, "mind choice", shown, names, picked, index ) && picked >= 0 && picked < names.count ( );

	gui::grow ( ui, field, 1.0f );
	gui::end ( ui );

	return result;

}

bool workshop::views_deciding_cross ( shell& made, const char* words, int32_t index ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::button ( ui, words, index );

	gui::with_icon ( ui, at, gui::glyph::REMOVE, gui::tone::TEXT_DIM );
	gui::flat ( ui, at );
	gui::icon_only ( ui, at );
	ui.nodes [ at ].padding = made.look.space_small;
	ui.nodes [ at ].want_width = SHELL_TOOL_SIDE;
	ui.nodes [ at ].want_height = SHELL_TOOL_SIDE;

	return clicked;

}

void workshop::views_deciding_step ( shell& made, const play::mind_tree& of, stock::text& wanted ) {

	int32_t step = made.deciding.step;
	const play::mind_node& one = of.nodes [ step ];
	const play::mind_kind above = one.parent >= 0 ? of.nodes [ one.parent ].kind : play::mind_kind::FIRST;
	const char* labels [ 9 ] = { "Value", "Seconds", "Spread", "Limit", "Rest", "Scores 0 at", "Scores 1 at", "Keep", "Chance" };
	const char* names [ 9 ] = { "value", "seconds", "spread", "limit", "rest", "from", "to", "keep", "chance" };
	const float values [ 9 ] = { one.value, one.seconds, one.spread, one.limit, one.rest, one.from, one.to, one.keep, one.chance };
	stock::list < stock::text > scored;
	const bool used [ 9 ] = { one.kind == play::mind_kind::SET, one.kind == play::mind_kind::WAIT, one.kind == play::mind_kind::WAIT, true, true, above == play::mind_kind::BEST && !one.score.empty ( ), above == play::mind_kind::BEST && !one.score.empty ( ), one.kind == play::mind_kind::BEST, above == play::mind_kind::ANY };
	stock::writer line = views_deciding_line ( made, "mind_step_set" );
	stock::writer weigh = views_deciding_line ( made, "mind_step_weigh" );
	stock::list < stock::text > kinds;
	stock::list < stock::text > ends;
	stock::list < stock::text > facts;
	stock::text typed;
	int32_t picked = -1;

	line.add ( " step=" ).number ( step );
	weigh.add ( " step=" ).number ( step );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::mind_kind::COUNT ); i++ )
		if ( one.end == step + 1 || play::minds_holds ( static_cast < play::mind_kind > ( i ) ) )
			kinds.push ( stock::text ( play::minds_kind_name ( static_cast < play::mind_kind > ( i ) ) ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::mind_ends::COUNT ); i++ )
		ends.push ( stock::text ( play::minds_ends_name ( static_cast < play::mind_ends > ( i ) ) ) );

	for ( const play::mind_fact& fact : of.facts )
		facts.push ( fact.name );

	if ( views_deciding_choice ( made, "Kind", play::minds_kind_name ( one.kind ), kinds, MINDS_STEP_INDEX, picked ) ) {

		play::mind_kind kind = one.kind;

		play::minds_kind_find ( kinds [ picked ].get ( ), kind );
		wanted = line.add ( " kind=" ).add ( kinds [ picked ] ).take ( );

		if ( kind == play::mind_kind::ACT && one.word.empty ( ) )
			wanted = stock::writer ( ).add ( wanted ).add ( " word=act" ).take ( );

		if ( kind == play::mind_kind::SET && !facts.empty ( ) && facts.find ( one.word ) < 0 )
			wanted = stock::writer ( ).add ( wanted ).add ( " word=" ).add ( actions_quoted ( facts [ 0 ] ) ).take ( );

		if ( kind == play::mind_kind::GO || kind == play::mind_kind::FIND || kind == play::mind_kind::TAKE || kind == play::mind_kind::LEAVE )
			wanted = stock::writer ( ).add ( wanted ).add ( " word=" ).add ( actions_quoted ( stock::text ( ) ) ).take ( );

		if ( kind == play::mind_kind::PLAN && one.want.empty ( ) && !facts.empty ( ) )
			wanted = stock::writer ( ).add ( views_deciding_line ( made, "mind_step_plan" ).take ( ) ).add ( " step=" ).number ( step ).add ( " want=" ).add ( actions_quoted ( facts [ 0 ] ) ).add ( " kind=plan" ).take ( );

		return;

	}

	if ( views_deciding_field ( made, "Name", one.name, MINDS_STEP_INDEX + 1, typed ) )
		wanted = line.add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( one.kind == play::mind_kind::ACT && views_deciding_field ( made, "Act", one.word, MINDS_STEP_INDEX + 2, typed ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( one.kind == play::mind_kind::MIND && views_deciding_field ( made, "File", one.word, MINDS_STEP_INDEX + 3, typed ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( one.kind == play::mind_kind::SET && views_deciding_choice ( made, "Fact", one.word.get ( ), facts, MINDS_STEP_INDEX + 4, picked ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( facts [ picked ] ) ).take ( );

	scored.push ( stock::text ( "none" ) );

	for ( const stock::text& fact : facts )
		scored.push ( fact );

	if ( above == play::mind_kind::BEST && views_deciding_choice ( made, "Scored by", one.score.empty ( ) ? "none" : one.score.get ( ), scored, MINDS_STEP_INDEX + 5, picked ) )
		wanted = weigh.add ( " score=" ).add ( actions_quoted ( picked ? scored [ picked ] : stock::text ( ) ) ).take ( );

	if ( above == play::mind_kind::BEST && !one.score.empty ( ) ) {

		stock::list < stock::text > curves;
		stock::text also;

		for ( int32_t i = 0; i < static_cast < int32_t > ( play::mind_curve::COUNT ); i++ )
			curves.push ( stock::text ( play::minds_curve_name ( static_cast < play::mind_curve > ( i ) ) ) );

		play::minds_say_scores ( one.also, also );

		if ( views_deciding_choice ( made, "Curve", play::minds_curve_name ( one.curve ), curves, MINDS_STEP_INDEX + 22, picked ) )
			wanted = weigh.add ( " curve=" ).add ( curves [ picked ] ).take ( );

		if ( views_deciding_field ( made, "Times", also, MINDS_STEP_INDEX + 23, typed ) )
			wanted = weigh.add ( " also=" ).add ( actions_quoted ( typed ) ).take ( );

	}

	views_deciding_more ( made, one, above, wanted );

	for ( int32_t v = 0; v < 9; v++ ) {

		float value = 0.0f;

		if ( used [ v ] && views_deciding_field ( made, labels [ v ], stock::writer ( ).real ( values [ v ] ).take ( ), MINDS_STEP_INDEX + 10 + v, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
			wanted = ( v >= 5 ? weigh : line ).letter ( ' ' ).add ( names [ v ] ).letter ( '=' ).real ( value ).take ( );

	}

	float times = 0.0f;

	if ( views_deciding_field ( made, "Repeat", stock::writer ( ).number ( one.repeat ).take ( ), MINDS_STEP_INDEX + 20, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), times ).fine && stock::is_finite ( times ) )
		wanted = line.add ( " repeat=" ).number ( static_cast < int32_t > ( stock::clamp ( times, -1.0f, 60000.0f ) ) ).take ( );

	if ( views_deciding_choice ( made, "Ends", play::minds_ends_name ( one.ends ), ends, MINDS_STEP_INDEX + 21, picked ) )
		wanted = line.add ( " ends=" ).add ( ends [ picked ] ).take ( );

}

void workshop::views_deciding_more ( shell& made, const play::mind_node& one, play::mind_kind above, stock::text& wanted ) {

	const char* labels [ 7 ] = { "Cost", "Nearest", "Farthest", "Near itself", "Near about", "Hidden", "Apart" };
	const char* names [ 7 ] = { "cost", "least", "most", "near_self", "near_about", "hidden", "apart" };
	const float values [ 7 ] = { one.cost, one.least, one.most, one.near_self, one.near_about, one.hidden, one.apart };
	bool finds = one.kind == play::mind_kind::FIND;
	const bool used [ 7 ] = { above == play::mind_kind::PLAN, finds, finds || one.kind == play::mind_kind::TAKE, finds, finds, finds, finds };
	stock::writer line = views_deciding_line ( made, "mind_step_set" );
	stock::writer plan = views_deciding_line ( made, "mind_step_plan" );
	stock::writer find = views_deciding_line ( made, "mind_step_find" );
	stock::list < stock::text > places;
	stock::text shown;
	stock::text typed;
	int32_t picked = -1;

	line.add ( " step=" ).number ( made.deciding.step );
	plan.add ( " step=" ).number ( made.deciding.step );
	find.add ( " step=" ).number ( made.deciding.step );

	if ( one.kind == play::mind_kind::TAKE && views_deciding_field ( made, "Place", one.word, MINDS_STEP_INDEX + 24, typed ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( finds || one.kind == play::mind_kind::GO ) {

		if ( finds )
			places.push ( stock::text ( "self" ) );

		places.push ( stock::text ( "about" ) );
		places.push ( stock::text ( "goal" ) );

		if ( views_deciding_choice ( made, finds ? "Around" : "To", !one.word.empty ( ) ? one.word.get ( ) : finds ? "self" : "about", places, MINDS_STEP_INDEX + 25, picked ) )
			wanted = line.add ( " word=" ).add ( places [ picked ] ).take ( );

	}

	if ( one.kind == play::mind_kind::PLAN ) {

		play::minds_say_tests ( one.want, shown );

		if ( views_deciding_field ( made, "Wants", shown, MINDS_STEP_INDEX + 26, typed ) )
			wanted = plan.add ( " want=" ).add ( actions_quoted ( typed ) ).take ( );

	}

	if ( above == play::mind_kind::PLAN ) {

		play::minds_say_gives ( one.gives, shown );

		if ( views_deciding_field ( made, "Gives", shown, MINDS_STEP_INDEX + 27, typed ) )
			wanted = plan.add ( " gives=" ).add ( actions_quoted ( typed ) ).take ( );

	}

	for ( int32_t v = 0; v < 7; v++ ) {

		float value = 0.0f;

		if ( used [ v ] && views_deciding_field ( made, labels [ v ], stock::writer ( ).real ( values [ v ] ).take ( ), MINDS_STEP_INDEX + 30 + v, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
			wanted = ( v == 0 ? plan : find ).letter ( ' ' ).add ( names [ v ] ).letter ( '=' ).real ( value ).take ( );

	}

}

void workshop::views_deciding_tests ( shell& made, const play::mind_tree& of, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t step = made.deciding.step;
	const play::mind_node& one = of.nodes [ step ];
	stock::list < stock::text > facts;
	stock::list < stock::text > checks;
	stock::text target = stock::writer ( ).add ( " step=" ).number ( step ).take ( );
	int32_t head = gui::row ( ui, "mind tests", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, "Only while" ), 1.0f );

	if ( shell_icon_tool ( made, "Add test", "mind_test_set", gui::glyph::ADD, gui::tone::NONE, !of.facts.empty ( ) && one.when.count ( ) < MINDS_WHEN_MOST ) )
		wanted = views_deciding_line ( made, "mind_test_set" ).add ( target ).take ( );

	gui::end ( ui );

	for ( const play::mind_fact& fact : of.facts )
		facts.push ( fact.name );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::mind_check::COUNT ); i++ )
		checks.push ( stock::text ( play::minds_check_name ( static_cast < play::mind_check > ( i ) ) ) );

	for ( int32_t t = 0; t < one.when.count ( ); t++ ) {

		const play::mind_test& test = one.when [ t ];
		stock::writer line = views_deciding_line ( made, "mind_test_set" );
		stock::text shown = stock::writer ( ).real ( test.value ).take ( );
		stock::text typed;
		int32_t picked = -1;
		float value = 0.0f;
		int32_t row = gui::row ( ui, "mind test", made.look.space_small, 0.0f, t );

		line.add ( target ).add ( " test=" ).number ( t );
		gui::align ( ui, row, gui::node_align::CENTER );

		int32_t fact = ui.nodes.count ( );

		if ( gui::choice ( ui, "mind test fact", test.fact.get ( ), facts, picked, MINDS_TEST_INDEX + t ) && picked >= 0 && picked < facts.count ( ) )
			wanted = line.add ( " fact=" ).add ( actions_quoted ( facts [ picked ] ) ).take ( );

		gui::grow ( ui, fact, 1.0f );

		int32_t check = ui.nodes.count ( );

		if ( gui::choice ( ui, "mind test check", play::minds_check_name ( test.check ), checks, picked, MINDS_TEST_INDEX + t ) && picked >= 0 && picked < checks.count ( ) )
			wanted = line.add ( " check=" ).add ( checks [ picked ] ).take ( );

		gui::grow ( ui, check, 1.0f );

		if ( test.check != play::mind_check::SET && test.check != play::mind_check::UNSET ) {

			int32_t field = ui.nodes.count ( );

			if ( gui::field_kept ( gui::text_field ( ui, "mind test value", shown.get ( ), typed, MINDS_TEST_INDEX + t ) ) && !( typed == shown ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
				wanted = line.add ( " value=" ).real ( value ).take ( );

			gui::size ( ui, field, MINDS_VALUE_WIDTH, 0.0f );

		}

		if ( views_deciding_cross ( made, "Remove test", MINDS_TEST_INDEX + t ) )
			wanted = views_deciding_line ( made, "mind_test_remove" ).add ( target ).add ( " test=" ).number ( t ).take ( );

		gui::end ( ui );

	}

}

void workshop::views_deciding_facts ( shell& made, const play::mind_tree& of, const lathe::mind* now, bool editing, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, "mind facts", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, "Facts" ), 1.0f );

	if ( editing && shell_icon_tool ( made, "Add fact", "mind_fact_set", gui::glyph::ADD, gui::tone::NONE, of.facts.count ( ) < MINDS_FACTS_MOST ) ) {

		stock::text name;

		for ( int32_t n = 1; name.empty ( ); n++ ) {

			stock::text tried = stock::writer ( ).add ( "fact" ).number ( n ).take ( );
			bool taken = false;

			for ( const play::mind_fact& one : of.facts )
				taken = taken || one.name == tried;

			name = taken ? stock::text ( ) : tried;

		}

		wanted = views_deciding_line ( made, "mind_fact_set" ).add ( " name=" ).add ( name ).take ( );

	}

	gui::end ( ui );

	if ( of.facts.empty ( ) )
		gui::label ( ui, "No facts yet", gui::tone::TEXT_DIM );

	for ( int32_t f = 0; f < of.facts.count ( ); f++ ) {

		const play::mind_fact& one = of.facts [ f ];
		stock::text shown = stock::writer ( ).real ( now ? now->get ( one.name.get ( ), one.value ) : one.value ).take ( );
		stock::text typed;
		float value = 0.0f;
		int32_t row = gui::row ( ui, "mind fact", made.look.space_small, 0.0f, f );

		gui::align ( ui, row, gui::node_align::CENTER );

		int32_t name = gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT );

		ui.nodes [ name ].cut_end = true;
		ui.nodes [ name ].tip = one.name;
		gui::grow ( ui, name, 1.0f );

		if ( editing ) {

			int32_t field = ui.nodes.count ( );

			if ( gui::field_kept ( gui::text_field ( ui, "mind fact value", shown.get ( ), typed, MINDS_FACT_INDEX + f ) ) && !( typed == shown ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
				wanted = views_deciding_line ( made, "mind_fact_set" ).add ( " name=" ).add ( actions_quoted ( one.name ) ).add ( " value=" ).real ( value ).take ( );

			gui::size ( ui, field, MINDS_VALUE_WIDTH, 0.0f );

			if ( views_deciding_cross ( made, "Remove fact", MINDS_FACT_INDEX + f ) )
				wanted = views_deciding_line ( made, "mind_fact_remove" ).add ( " name=" ).add ( actions_quoted ( one.name ) ).take ( );

		} else {

			gui::size ( ui, gui::label_name ( ui, shown.get ( ), gui::tone::TEXT_DIM ), MINDS_VALUE_WIDTH, 0.0f );

		}

		gui::end ( ui );

	}

}