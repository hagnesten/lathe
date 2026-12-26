#include "workshop/views/proving/proving.h"
#include "workshop/browsing/browsing.h"
#include "workshop/calling/calling.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/deciding/deciding.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tree/tree.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"

void workshop::views_proving ( shell& made ) {

	gui::context& ui = made.ui;
	proving_sheet& sheet = made.proving;
	bool editing = made.doc && made.at && made.at->game && !made.play.playing;
	int32_t box = gui::panel ( ui, "trials", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !made.at->game ) {

		gui::label ( ui, "No project is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	views_proving_look ( made, browsing_root ( *made.at->game ) );
	views_proving_bar ( made, editing, wanted );

	if ( sheet.files.empty ( ) ) {

		gui::label ( ui, "No trials yet", gui::tone::TEXT_DIM );

	} else {

		int32_t body = gui::row ( ui, "trials body", made.look.space_small );
		const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
		float width = room ? stock::clamp ( stock::round ( room->width * MINDS_SIDE_SHARE ), MINDS_SIDE_LEAST, MINDS_SIDE ) : MINDS_SIDE;

		gui::grow ( ui, body, 1.0f );
		views_proving_rows ( made );

		int32_t side = gui::scroller ( ui, "trials side", made.look.space_small, made.look.space_small );

		gui::size ( ui, side, width, 0.0f );
		gui::grow ( ui, side, 0.0f );

		if ( !sheet.problem.empty ( ) ) {

			int32_t said = gui::label_name ( ui, sheet.problem.get ( ), gui::tone::DANGER );

			ui.nodes [ said ].cut_end = true;
			ui.nodes [ said ].tip = sheet.problem;

		} else if ( editing && !sheet.path.empty ( ) && sheet.step == PROVING_WHOLE ) {

			views_proving_trial ( made, wanted );

		} else if ( editing && !sheet.path.empty ( ) ) {

			views_proving_step ( made, wanted );

		}

		gui::end ( ui );
		gui::end ( ui );

	}

	gui::end ( ui );

	if ( wanted.empty ( ) )
		return;

	sheet.looked = 0;
	shell_act ( made, wanted.get ( ) );

}

void workshop::views_proving_look ( shell& made, const stock::text& root ) {

	proving_sheet& sheet = made.proving;
	int64_t now = os::clock_now ( );
	stock::text letters;
	stock::text why;

	if ( sheet.looked != 0 && now - sheet.looked < PROVING_LOOK )
		return;

	sheet.looked = now;
	proving_files ( root, sheet.files );

	if ( sheet.files.find ( sheet.path ) < 0 ) {

		sheet.path = sheet.files.empty ( ) ? stock::text ( ) : sheet.files [ 0 ];
		sheet.step = PROVING_WHOLE;
		sheet.letters = stock::text ( );

	}

	if ( sheet.path.empty ( ) || ( drafting_load ( proving_draft, sheet.path.get ( ), letters, why ) && letters == sheet.letters ) )
		return;

	sheet.letters = letters;
	sheet.problem = why;

	if ( why.empty ( ) && !play::trials_read ( letters.get ( ), letters.size ( ), sheet.shown, sheet.problem ) )
		sheet.shown = play::trial ( );

	if ( sheet.step >= sheet.shown.steps.count ( ) )
		sheet.step = PROVING_WHOLE;

}

const play::proof* workshop::views_proving_proof ( const proving_sheet& sheet, const stock::text& path ) {

	for ( const play::proof& one : sheet.proofs )
		if ( one.path == path )
			return &one;

	return nullptr;

}

stock::writer workshop::views_proving_line ( const shell& made, const char* action ) {

	stock::writer line;

	line.add ( action_line ( action ).text ( "path", made.proving.path ).take ( ) );

	return line;

}

void workshop::views_proving_bar ( shell& made, bool editing, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const proving_sheet& sheet = made.proving;
	const play::proof* proof = views_proving_proof ( sheet, sheet.path );
	bool any = editing && !sheet.path.empty ( );
	int32_t bar = gui::row ( ui, "trials bar", made.look.space_small );
	stock::list < stock::text > acts;
	int32_t picked = -1;
	int32_t held = 0;
	int32_t ran = 0;

	for ( const play::proof& one : sheet.proofs ) {

		ran += sheet.files.find ( one.path ) >= 0 ? 1 : 0;
		held += sheet.files.find ( one.path ) >= 0 && one.fine ? 1 : 0;

	}

	gui::align ( ui, bar, gui::node_align::CENTER );

	stock::text said = proof && !proof->fine ? proof->why : ran > 0 ? stock::writer ( ).number ( held ).add ( " / " ).number ( ran ).take ( ) : stock::text ( );
	int32_t name = gui::label_name ( ui, said.get ( ), ran > held ? gui::tone::DANGER : gui::tone::TEXT_DIM );

	ui.nodes [ name ].tip = said;
	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::trial_act::COUNT ); i++ )
		acts.push ( stock::text ( play::trials_act_name ( static_cast < play::trial_act > ( i ) ) ) );

	if ( any && gui::choice ( ui, "trial step add", "Add step", acts, picked ) && picked >= 0 && picked < acts.count ( ) ) {

		stock::writer line = views_proving_line ( made, "trial_step_add" );
		float at = sheet.step >= 0 && sheet.step < sheet.shown.steps.count ( ) ? sheet.shown.steps [ sheet.step ].until : 0.0f;

		wanted = line.add ( " act=" ).add ( acts [ picked ] ).add ( " at=" ).real ( at ).take ( );

	}

	if ( shell_icon_tool ( made, "Remove step", "trial_step_remove", gui::glyph::REMOVE, gui::tone::NONE, any && sheet.step != PROVING_WHOLE ) )
		wanted = views_proving_line ( made, "trial_step_remove" ).add ( " step=" ).number ( sheet.step ).take ( );

	if ( shell_icon_tool ( made, "Create trial", "trial_create", gui::glyph::ADD, gui::tone::NONE, editing ) ) {

		for ( int32_t n = 1; wanted.empty ( ); n++ ) {

			stock::text tried = stock::writer ( ).add ( PROVING_FOLDER "/trial" ).number ( n ).add ( TRIALS_EXTENSION ).take ( );

			if ( sheet.files.find ( tried ) < 0 )
				wanted = action_line ( "trial_create" ).text ( "path", tried ).take ( );

		}

	}

	if ( shell_icon_tool ( made, "Run this trial", "trial_run", gui::glyph::PLAY, gui::tone::NONE, any ) )
		wanted = views_proving_line ( made, "trial_run" ).take ( );

	if ( shell_icon_tool ( made, "Run every trial", "trial_run", gui::glyph::REPLAY, gui::tone::NONE, any ) )
		wanted = stock::text ( "trial_run" );

	gui::end ( ui );

}

void workshop::views_proving_rows ( shell& made ) {

	gui::context& ui = made.ui;
	proving_sheet& sheet = made.proving;
	int32_t list = gui::scroller ( ui, "trials rows", 0.0f );

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < sheet.files.count ( ); i++ ) {

		const stock::text path = sheet.files [ i ];
		const play::proof* proof = views_proving_proof ( sheet, path );
		bool open = path == sheet.path;
		int32_t row = ui.nodes.count ( );

		int32_t picked = gui::tree_row ( ui, stock::path_stem ( path ).get ( ), !proof ? gui::glyph::FLAG : proof->fine ? gui::glyph::CHECK : gui::glyph::REMOVE, 0, open ? TREE_OPEN : TREE_CLOSED, open && sheet.step == PROVING_WHOLE, i * TRIALS_ROWS_EACH );

		if ( picked == TREE_PICKED || ( picked == TREE_FOLDED && ui.focus == 0 ) ) {

			sheet.path = path;
			sheet.step = PROVING_WHOLE;
			sheet.looked = 0;

		}

		ui.nodes [ row ].tip = proof && !proof->fine ? proof->why : path;

		if ( proof )
			ui.nodes [ row ].icon_ink = proof->fine ? gui::tone::ACCENT : gui::tone::DANGER;

		for ( int32_t s = 0; open && s < sheet.shown.steps.count ( ); s++ ) {

			const play::trial_step& one = sheet.shown.steps [ s ];
			stock::writer words;
			int32_t under = ui.nodes.count ( );

			words.real ( one.at ).add ( " s  \xC2\xB7  " ).add ( play::trials_title ( one ) );

			if ( gui::tree_row ( ui, words.get ( ), one.act == play::trial_act::HOLD ? gui::glyph::PERSON : one.act == play::trial_act::SEND ? gui::glyph::ROUTE : gui::glyph::EYE, 1, TREE_LEAF, sheet.step == s, i * TRIALS_ROWS_EACH + s + 1 ) != TREE_NONE )
				sheet.step = s;

			if ( proof && !proof->fine && proof->step == s )
				ui.nodes [ under ].ink = gui::tone::DANGER;

		}

	}

	gui::end ( ui );

}

void workshop::views_proving_trial ( shell& made, stock::text& wanted ) {

	const play::trial& of = made.proving.shown;
	stock::writer line = views_proving_line ( made, "trial_set" );
	stock::list < stock::text > truths;
	stock::text typed;
	int32_t picked = -1;
	float value = 0.0f;

	truths.push ( stock::text ( "false" ) );
	truths.push ( stock::text ( "true" ) );

	if ( views_deciding_field ( made, "Scene", of.scene, TRIALS_FIELD_INDEX, typed ) )
		wanted = line.add ( " scene=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( views_proving_number ( made, "Seconds", of.seconds, TRIALS_FIELD_INDEX + 1, value ) )
		wanted = line.add ( " seconds=" ).real ( value ).take ( );

	if ( views_deciding_choice ( made, "Allow faults", of.faults ? "true" : "false", truths, TRIALS_FIELD_INDEX + 2, picked ) )
		wanted = line.add ( " faults=" ).add ( truths [ picked ] ).take ( );

}

void workshop::views_proving_step ( shell& made, stock::text& wanted ) {

	const proving_sheet& sheet = made.proving;

	if ( sheet.step < 0 || sheet.step >= sheet.shown.steps.count ( ) )
		return;

	const play::trial_step& one = sheet.shown.steps [ sheet.step ];
	stock::writer line = views_proving_line ( made, "trial_step_set" );
	bool hold = one.act == play::trial_act::HOLD;
	bool expect = one.act == play::trial_act::EXPECT;
	bool valued = expect && one.test != play::trial_test::EXISTS && one.test != play::trial_test::GONE;
	stock::list < stock::text > acts;
	stock::list < stock::text > tests;
	stock::list < stock::text > truths;
	stock::text typed;
	int32_t picked = -1;
	float value = 0.0f;

	line.add ( " step=" ).number ( sheet.step );
	truths.push ( stock::text ( "false" ) );
	truths.push ( stock::text ( "true" ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::trial_act::COUNT ); i++ )
		acts.push ( stock::text ( play::trials_act_name ( static_cast < play::trial_act > ( i ) ) ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::trial_test::COUNT ); i++ )
		tests.push ( stock::text ( play::trials_test_name ( static_cast < play::trial_test > ( i ) ) ) );

	if ( views_deciding_choice ( made, "Do", play::trials_act_name ( one.act ), acts, TRIALS_FIELD_INDEX + 10, picked ) )
		wanted = line.add ( " act=" ).add ( acts [ picked ] ).take ( );

	if ( views_proving_number ( made, "At second", one.at, TRIALS_FIELD_INDEX + 11, value ) )
		wanted = line.add ( " at=" ).real ( value ).take ( );

	if ( one.act != play::trial_act::SEND && views_proving_number ( made, "Until", one.until, TRIALS_FIELD_INDEX + 12, value ) )
		wanted = line.add ( " until=" ).real ( value ).take ( );

	if ( !expect && views_deciding_field ( made, hold ? "Input" : "Word", one.word, TRIALS_FIELD_INDEX + 13, typed ) )
		wanted = line.add ( " word=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( !expect && views_proving_number ( made, hold ? "X" : "Amount", one.x, TRIALS_FIELD_INDEX + 14, value ) )
		wanted = line.add ( " x=" ).real ( value ).take ( );

	if ( hold && views_proving_number ( made, "Y", one.y, TRIALS_FIELD_INDEX + 15, value ) )
		wanted = line.add ( " y=" ).real ( value ).take ( );

	if ( hold && views_proving_number ( made, "Player", static_cast < float > ( one.player ), TRIALS_FIELD_INDEX + 16, value ) )
		wanted = line.add ( " player=" ).real ( value ).take ( );

	if ( expect && views_deciding_field ( made, "Entity", one.who, TRIALS_FIELD_INDEX + 17, typed ) )
		wanted = line.add ( " who=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( expect && views_deciding_choice ( made, "Test", play::trials_test_name ( one.test ), tests, TRIALS_FIELD_INDEX + 18, picked ) )
		wanted = line.add ( " test=" ).add ( tests [ picked ] ).take ( );

	if ( valued && views_deciding_field ( made, "Field", one.field, TRIALS_FIELD_INDEX + 19, typed ) )
		wanted = line.add ( " field=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( valued && views_deciding_field ( made, "Value", one.value, TRIALS_FIELD_INDEX + 20, typed ) )
		wanted = line.add ( " value=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( expect && one.until > one.at && views_deciding_choice ( made, "All the time", one.always ? "true" : "false", truths, TRIALS_FIELD_INDEX + 21, picked ) )
		wanted = line.add ( " always=" ).add ( truths [ picked ] ).take ( );

}

bool workshop::views_proving_number ( shell& made, const char* label, float shown, int32_t index, float& value ) {

	stock::text typed;

	return views_deciding_field ( made, label, stock::writer ( ).real ( shown ).take ( ), index, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value );

}