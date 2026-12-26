#include "workshop/views/enacting/enacting.h"
#include "workshop/calling/calling.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/deciding/deciding.h"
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
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_enacting ( shell& made ) {

	gui::context& ui = made.ui;

	views_enacting_follow ( made );

	enacting_sheet& sheet = made.enacting;
	const play::enacted_file* file = play::enacting_find ( sheet.path.get ( ) );
	int32_t box = gui::panel ( ui, "deeds", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !file || !file->problem.empty ( ) ) {

		int32_t said = gui::label_name ( ui, file ? file->problem.get ( ) : "Select an entity with deeds, or give one deeds with Component, Logic, Deeds", file ? gui::tone::DANGER : gui::tone::TEXT_DIM );

		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].tip = file ? file->problem : stock::text ( );
		gui::end ( ui );

		return;

	}

	const play::deed_book& of = file->made;
	lathe::deeds now;
	bool live = views_enacting_live ( made, now );
	bool editing = !made.play.playing;

	sheet.deed = stock::clamp ( sheet.deed, 0, stock::max ( of.deeds.count ( ) - 1, 0 ) );

	if ( of.deeds.empty ( ) || sheet.step >= of.deeds [ sheet.deed ].steps.count ( ) )
		sheet.step = ENACTING_WHOLE;

	views_enacting_bar ( made, of, editing, wanted );

	int32_t body = gui::row ( ui, "deeds body", made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float width = room ? stock::clamp ( stock::round ( room->width * MINDS_SIDE_SHARE ), MINDS_SIDE_LEAST, MINDS_SIDE ) : MINDS_SIDE;

	gui::grow ( ui, body, 1.0f );
	views_enacting_rows ( made, of );

	int32_t side = gui::scroller ( ui, "deeds side", made.look.space_small, made.look.space_small );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );

	if ( editing && !of.deeds.empty ( ) && sheet.step == ENACTING_WHOLE ) {

		views_enacting_deed ( made, of, wanted );
		views_enacting_tests ( made, of, wanted );

	} else if ( editing && !of.deeds.empty ( ) ) {

		views_enacting_step ( made, of, wanted );

	}

	views_enacting_values ( made, of, live ? &now : nullptr, editing, wanted );
	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_enacting_follow ( shell& made ) {

	enacting_sheet& sheet = made.enacting;
	const world::world* in = shell_world ( made );
	stock::text path = in ? views_enacting_path ( *in, made.selected ) : stock::text ( );

	if ( made.selected != sheet.followed ) {

		sheet.followed = made.selected;

		if ( !path.empty ( ) ) {

			sheet.holder = made.selected;
			sheet.deed = path == sheet.path ? sheet.deed : 0;
			sheet.step = path == sheet.path ? sheet.step : ENACTING_WHOLE;
			sheet.path = path;

		}

	}

	if ( in && !sheet.path.empty ( ) && !( views_enacting_path ( *in, sheet.holder ) == sheet.path ) )
		sheet.holder = !path.empty ( ) && path == sheet.path ? made.selected : 0;

}

stock::text workshop::views_enacting_path ( const world::world& in, uint64_t id ) {

	world::entity one = id ? world::scenes_find ( in, id ) : world::entity ( );
	lathe::deeds deeds;

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.deeds, deeds ) )
		return stock::text ( );

	return stock::text ( world::cells_text ( in, deeds.file ) );

}

gui::glyph workshop::views_enacting_glyph ( play::deed_start start ) {

	switch ( start ) {

		case play::deed_start::START: return gui::glyph::PLAY;
		case play::deed_start::EVERY: return gui::glyph::MOON;
		case play::deed_start::TOUCH: return gui::glyph::LAYERS;
		case play::deed_start::LEAVE: return gui::glyph::SCATTER;
		case play::deed_start::HEAR: return gui::glyph::ROUTE;
		case play::deed_start::BECOME: return gui::glyph::BRANCH;
		default: return gui::glyph::PERSON;

	}

}

gui::glyph workshop::views_enacting_glyph ( play::deed_act act ) {

	switch ( act ) {

		case play::deed_act::MAKE: return gui::glyph::ADD;
		case play::deed_act::REMOVE: return gui::glyph::REMOVE;
		case play::deed_act::GIVE: return gui::glyph::BRING;
		case play::deed_act::TAKE: return gui::glyph::SEND;
		case play::deed_act::SEND: return gui::glyph::ROUTE;
		case play::deed_act::WAIT: return gui::glyph::MOON;
		case play::deed_act::SET:
		case play::deed_act::ADD: return gui::glyph::CHART;
		default: return gui::glyph::FLAG;

	}

}

stock::writer workshop::views_enacting_line ( const shell& made, const char* action, bool deed ) {

	stock::writer line;

	line.add ( action_line ( action ).text ( "path", made.enacting.path ).take ( ) );

	if ( deed )
		line.add ( " deed=" ).number ( made.enacting.deed );

	return line;

}

bool workshop::views_enacting_live ( const shell& made, lathe::deeds& now ) {

	const world::world* in = made.play.playing ? shell_world ( made ) : nullptr;
	world::entity one = in && made.enacting.holder ? world::scenes_find ( *in, made.enacting.holder ) : world::entity ( );

	return one.valid ( ) && world::cells_read ( *in, one, in->types.deeds, now );

}

void workshop::views_enacting_bar ( shell& made, const play::deed_book& of, bool editing, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const enacting_sheet& sheet = made.enacting;
	bool whole = sheet.step == ENACTING_WHOLE;
	bool any = !of.deeds.empty ( );
	int32_t count = !any ? 0 : whole ? of.deeds.count ( ) : of.deeds [ sheet.deed ].steps.count ( );
	int32_t place = whole ? sheet.deed : sheet.step;
	int32_t bar = gui::row ( ui, "deeds bar", made.look.space_small );
	stock::list < stock::text > starts;
	stock::list < stock::text > acts;
	int32_t picked = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	int32_t name = gui::label_name ( ui, stock::path_name ( sheet.path ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ name ].tip = sheet.path;
	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );

	if ( !editing ) {

		gui::end ( ui );

		return;

	}

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::deed_start::COUNT ); i++ )
		if ( static_cast < play::deed_start > ( i ) != play::deed_start::BECOME || !of.values.empty ( ) )
			starts.push ( stock::text ( play::deeds_start_name ( static_cast < play::deed_start > ( i ) ) ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::deed_act::COUNT ); i++ )
		if ( ( static_cast < play::deed_act > ( i ) != play::deed_act::SET && static_cast < play::deed_act > ( i ) != play::deed_act::ADD ) || !of.values.empty ( ) )
			acts.push ( stock::text ( play::deeds_act_name ( static_cast < play::deed_act > ( i ) ) ) );

	if ( gui::choice ( ui, "deed add", "Add deed", starts, picked ) && picked >= 0 && picked < starts.count ( ) )
		wanted = views_enacting_line ( made, "deed_add", false ).add ( " when=" ).add ( starts [ picked ] ).take ( );

	if ( any && gui::choice ( ui, "deed step add", "Add step", acts, picked ) && picked >= 0 && picked < acts.count ( ) )
		wanted = views_enacting_line ( made, "deed_step_add", true ).add ( " act=" ).add ( acts [ picked ] ).add ( " at=" ).number ( whole ? of.deeds [ sheet.deed ].steps.count ( ) : sheet.step + 1 ).take ( );

	const char* move = whole ? "deed_move" : "deed_step_move";
	const char* remove = whole ? "deed_remove" : "deed_step_remove";
	stock::text step = whole ? stock::text ( ) : stock::writer ( ).add ( " step=" ).number ( sheet.step ).take ( );

	if ( shell_icon_tool ( made, "Move up", move, gui::glyph::FRONT, gui::tone::NONE, any && place > 0 ) )
		wanted = views_enacting_line ( made, move, true ).add ( step ).add ( " to=" ).number ( place - 1 ).take ( );

	if ( shell_icon_tool ( made, "Move down", move, gui::glyph::BACK, gui::tone::NONE, any && place < count - 1 ) )
		wanted = views_enacting_line ( made, move, true ).add ( step ).add ( " to=" ).number ( place + 1 ).take ( );

	if ( shell_icon_tool ( made, "Remove", remove, gui::glyph::REMOVE, gui::tone::NONE, any ) )
		wanted = views_enacting_line ( made, remove, true ).add ( step ).take ( );

	gui::end ( ui );

}

void workshop::views_enacting_rows ( shell& made, const play::deed_book& of ) {

	gui::context& ui = made.ui;
	enacting_sheet& sheet = made.enacting;
	int32_t list = gui::scroller ( ui, "deeds rows", 0.0f );

	gui::grow ( ui, list, 1.0f );

	if ( of.deeds.empty ( ) )
		gui::label ( ui, "No deeds yet", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < of.deeds.count ( ); i++ ) {

		const play::deed& one = of.deeds [ i ];
		int32_t row = ui.nodes.count ( );
		stock::writer words;

		words.add ( play::deeds_title ( one ) );

		for ( const play::mind_test& test : one.tests.when ) {

			words.add ( "  \xC2\xB7  " ).add ( test.fact ).letter ( ' ' ).add ( play::minds_check_name ( test.check ) );

			if ( test.check != play::mind_check::SET && test.check != play::mind_check::UNSET )
				words.letter ( ' ' ).real ( test.value );

		}

		if ( gui::tree_row ( ui, words.get ( ), views_enacting_glyph ( one.start ), 0, one.steps.empty ( ) ? TREE_LEAF : TREE_OPEN, i == sheet.deed && sheet.step == ENACTING_WHOLE, i * DEEDS_ROWS_EACH ) == TREE_PICKED ) {

			sheet.deed = i;
			sheet.step = ENACTING_WHOLE;

		}

		ui.nodes [ row ].tip = stock::text ( play::deeds_start_name ( one.start ) );

		for ( int32_t s = 0; s < one.steps.count ( ); s++ ) {

			if ( gui::tree_row ( ui, play::deeds_step_title ( one.steps [ s ] ).get ( ), views_enacting_glyph ( one.steps [ s ].act ), 1, TREE_LEAF, i == sheet.deed && sheet.step == s, i * DEEDS_ROWS_EACH + s + 1 ) == TREE_NONE )
				continue;

			sheet.deed = i;
			sheet.step = s;

		}

	}

	gui::end ( ui );

}

void workshop::views_enacting_deed ( shell& made, const play::deed_book& of, stock::text& wanted ) {

	const play::deed& one = of.deeds [ made.enacting.deed ];
	stock::writer line = views_enacting_line ( made, "deed_set", true );
	stock::list < stock::text > starts;
	stock::text typed;
	int32_t picked = -1;
	float seconds = 0.0f;
	const char* label = one.start == play::deed_start::PRESS ? "Input" : one.start == play::deed_start::HEAR ? "Word" : "Touching";

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::deed_start::COUNT ); i++ )
		if ( static_cast < play::deed_start > ( i ) != play::deed_start::BECOME || !one.tests.when.empty ( ) )
			starts.push ( stock::text ( play::deeds_start_name ( static_cast < play::deed_start > ( i ) ) ) );

	if ( views_deciding_choice ( made, "When", play::deeds_start_name ( one.start ), starts, DEEDS_DEED_INDEX, picked ) )
		wanted = line.add ( " when=" ).add ( starts [ picked ] ).take ( );

	if ( play::deeds_start_worded ( one.start ) && views_deciding_field ( made, label, one.word, DEEDS_DEED_INDEX + 1, typed ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( one.start == play::deed_start::EVERY && views_deciding_field ( made, "Seconds", stock::writer ( ).real ( one.seconds ).take ( ), DEEDS_DEED_INDEX + 2, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), seconds ).fine && stock::is_finite ( seconds ) )
		wanted = line.add ( " seconds=" ).real ( seconds ).take ( );

	if ( views_deciding_field ( made, "Name", one.name, DEEDS_DEED_INDEX + 3, typed ) )
		wanted = line.add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

}

void workshop::views_enacting_step ( shell& made, const play::deed_book& of, stock::text& wanted ) {

	const play::deed_step& one = of.deeds [ made.enacting.deed ].steps [ made.enacting.step ];
	const char* words [ static_cast < int32_t > ( play::deed_act::COUNT ) ] = { "Value", "Value", "Field", "Field", "Pattern", "", "", "", "Word", "", "Scene", "", "Item", "Item" };
	bool counts = one.act == play::deed_act::SET || one.act == play::deed_act::ADD;
	stock::writer line = views_enacting_line ( made, "deed_step_set", true );
	stock::list < stock::text > acts;
	stock::list < stock::text > values;
	stock::text typed;
	int32_t picked = -1;
	float amount = 0.0f;

	line.add ( " step=" ).number ( made.enacting.step );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::deed_act::COUNT ); i++ )
		if ( ( static_cast < play::deed_act > ( i ) != play::deed_act::SET && static_cast < play::deed_act > ( i ) != play::deed_act::ADD ) || !of.values.empty ( ) )
			acts.push ( stock::text ( play::deeds_act_name ( static_cast < play::deed_act > ( i ) ) ) );

	for ( const play::mind_fact& value : of.values )
		values.push ( value.name );

	if ( views_deciding_choice ( made, "Do", play::deeds_act_name ( one.act ), acts, DEEDS_STEP_INDEX, picked ) )
		wanted = line.add ( " act=" ).add ( acts [ picked ] ).take ( );

	if ( play::deeds_act_who ( one.act ) && views_deciding_field ( made, "Entity", stock::text ( one.who.empty ( ) ? "self" : one.who.get ( ) ), DEEDS_STEP_INDEX + 1, typed ) )
		wanted = line.add ( " who=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( counts && views_deciding_choice ( made, "Value", one.word.get ( ), values, DEEDS_STEP_INDEX + 2, picked ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( values [ picked ] ) ).take ( );

	if ( !counts && play::deeds_act_word ( one.act ) && views_deciding_field ( made, words [ static_cast < int32_t > ( one.act ) ], one.word, DEEDS_STEP_INDEX + 3, typed ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( play::deeds_act_value ( one.act ) && views_deciding_field ( made, one.act == play::deed_act::SAY ? "Words" : "Becomes", one.value, DEEDS_STEP_INDEX + 4, typed ) )
		wanted = line.add ( " value=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( play::deeds_act_amount ( one.act ) && views_deciding_field ( made, one.act == play::deed_act::WAIT ? "Seconds" : "Amount", stock::writer ( ).real ( one.amount ).take ( ), DEEDS_STEP_INDEX + 5, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), amount ).fine && stock::is_finite ( amount ) )
		wanted = line.add ( " amount=" ).real ( amount ).take ( );

}

void workshop::views_enacting_tests ( shell& made, const play::deed_book& of, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const play::deed& one = of.deeds [ made.enacting.deed ];
	stock::list < stock::text > values;
	stock::list < stock::text > checks;
	int32_t head = gui::row ( ui, "deed tests", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, "Only if" ), 1.0f );

	if ( shell_icon_tool ( made, "Add test", "deed_test_set", gui::glyph::ADD, gui::tone::NONE, !of.values.empty ( ) && one.tests.when.count ( ) < MINDS_WHEN_MOST ) )
		wanted = views_enacting_line ( made, "deed_test_set", true ).take ( );

	gui::end ( ui );

	for ( const play::mind_fact& value : of.values )
		values.push ( value.name );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::mind_check::COUNT ); i++ )
		checks.push ( stock::text ( play::minds_check_name ( static_cast < play::mind_check > ( i ) ) ) );

	for ( int32_t t = 0; t < one.tests.when.count ( ); t++ ) {

		const play::mind_test& test = one.tests.when [ t ];
		stock::writer line = views_enacting_line ( made, "deed_test_set", true );
		stock::text shown = stock::writer ( ).real ( test.value ).take ( );
		stock::text typed;
		int32_t picked = -1;
		float value = 0.0f;
		int32_t row = gui::row ( ui, "deed test", made.look.space_small, 0.0f, t );

		line.add ( " test=" ).number ( t );
		gui::align ( ui, row, gui::node_align::CENTER );

		int32_t fact = ui.nodes.count ( );

		if ( gui::choice ( ui, "deed test value", test.fact.get ( ), values, picked, DEEDS_TEST_INDEX + t ) && picked >= 0 && picked < values.count ( ) )
			wanted = line.add ( " fact=" ).add ( actions_quoted ( values [ picked ] ) ).take ( );

		gui::grow ( ui, fact, 1.0f );

		int32_t check = ui.nodes.count ( );

		if ( gui::choice ( ui, "deed test check", play::minds_check_name ( test.check ), checks, picked, DEEDS_TEST_INDEX + t ) && picked >= 0 && picked < checks.count ( ) )
			wanted = line.add ( " check=" ).add ( checks [ picked ] ).take ( );

		gui::grow ( ui, check, 1.0f );

		if ( test.check != play::mind_check::SET && test.check != play::mind_check::UNSET ) {

			int32_t field = ui.nodes.count ( );

			if ( gui::field_kept ( gui::text_field ( ui, "deed test number", shown.get ( ), typed, DEEDS_TEST_INDEX + t ) ) && !( typed == shown ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
				wanted = line.add ( " value=" ).real ( value ).take ( );

			gui::size ( ui, field, MINDS_VALUE_WIDTH, 0.0f );

		}

		if ( views_deciding_cross ( made, "Remove test", DEEDS_TEST_INDEX + t ) )
			wanted = views_enacting_line ( made, "deed_test_remove", true ).add ( " test=" ).number ( t ).take ( );

		gui::end ( ui );

	}

}

void workshop::views_enacting_values ( shell& made, const play::deed_book& of, const lathe::deeds* now, bool editing, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, "deed values", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, "Values" ), 1.0f );

	if ( editing && shell_icon_tool ( made, "Add value", "deed_value_set", gui::glyph::ADD, gui::tone::NONE, of.values.count ( ) < MINDS_FACTS_MOST ) ) {

		stock::text name;

		for ( int32_t n = 1; name.empty ( ); n++ ) {

			stock::text tried = stock::writer ( ).add ( "value" ).number ( n ).take ( );

			name = play::deeds_known ( of, tried ) ? stock::text ( ) : tried;

		}

		wanted = views_enacting_line ( made, "deed_value_set", false ).add ( " name=" ).add ( name ).take ( );

	}

	gui::end ( ui );

	if ( of.values.empty ( ) )
		gui::label ( ui, "No values yet", gui::tone::TEXT_DIM );

	for ( int32_t v = 0; v < of.values.count ( ); v++ ) {

		const play::mind_fact& one = of.values [ v ];
		stock::text shown = stock::writer ( ).real ( now ? now->get ( one.name.get ( ), one.value ) : one.value ).take ( );
		stock::text typed;
		float value = 0.0f;
		int32_t row = gui::row ( ui, "deed value", made.look.space_small, 0.0f, v );

		gui::align ( ui, row, gui::node_align::CENTER );

		int32_t name = gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT );

		ui.nodes [ name ].cut_end = true;
		ui.nodes [ name ].tip = one.name;
		gui::grow ( ui, name, 1.0f );

		if ( editing ) {

			int32_t field = ui.nodes.count ( );

			if ( gui::field_kept ( gui::text_field ( ui, "deed value number", shown.get ( ), typed, DEEDS_VALUE_INDEX + v ) ) && !( typed == shown ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
				wanted = views_enacting_line ( made, "deed_value_set", false ).add ( " name=" ).add ( actions_quoted ( one.name ) ).add ( " value=" ).real ( value ).take ( );

			gui::size ( ui, field, MINDS_VALUE_WIDTH, 0.0f );

			if ( views_deciding_cross ( made, "Remove value", DEEDS_VALUE_INDEX + v ) )
				wanted = views_enacting_line ( made, "deed_value_remove", false ).add ( " name=" ).add ( actions_quoted ( one.name ) ).take ( );

		} else {

			gui::size ( ui, gui::label_name ( ui, shown.get ( ), gui::tone::TEXT_DIM ), MINDS_VALUE_WIDTH, 0.0f );

		}

		gui::end ( ui );

	}

}