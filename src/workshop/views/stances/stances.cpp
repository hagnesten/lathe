#include "workshop/views/stances/stances.h"
#include "workshop/views/controls/controls.h"
#include "workshop/views/machine/machine.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "play/stances/stances.h"
#include "world/cells/cells.h"
#include "stock/strings/writer/writer.h"

void workshop::views_stances_line ( shell& made, const char* key, const char* title ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space );
	int32_t name = gui::label ( ui, title, gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;

}

void workshop::views_stances_edit ( shell& made, const animation::shelf_stances& shown, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text file = stock::writer ( ).add ( " path=" ).add ( actions_quoted ( shown.path ) ).take ( );
	stock::text character = stock::writer ( ).add ( " id=@" ).natural ( made.selected ).take ( );
	stock::list < stock::text > names;
	stock::list < stock::text > ways;
	int32_t picked = animation::stances_find ( shown.made, made.stance.get ( ) );

	for ( const animation::stance& one : shown.made.stances )
		names.push ( one.name );

	if ( !names.empty ( ) ) {

		int32_t was = picked;

		views_stances_line ( made, "stance picked", "Edit" );

		int32_t place = ui.nodes.count ( );

		if ( gui::choice ( ui, "stance choice", picked >= 0 ? names [ picked ].get ( ) : "Pick a stance", names, picked ) && picked != was && picked >= 0 && picked < names.count ( ) )
			made.stance = names [ picked ];

		gui::grow ( ui, place, 1.0f );
		gui::end ( ui );

	}

	if ( picked >= 0 && picked < names.count ( ) ) {

		const animation::stance& one = shown.made.stances [ picked ];
		stock::text target = stock::writer ( ).add ( file ).add ( " stance=" ).add ( actions_quoted ( one.name ) ).take ( );
		stock::text typed;
		int32_t way = static_cast < int32_t > ( one.way );
		int32_t was = way;

		views_stances_line ( made, "stance name", "Name" );

		int32_t place = ui.nodes.count ( );

		if ( views_machine_typed ( made, "stance typed", one.name.get ( ), false, 0, typed ) && !typed.empty ( ) ) {

			pending = stock::writer ( ).add ( "stance_set" ).add ( target ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );
			made.stance = typed;

		}

		gui::grow ( ui, place, 1.0f );
		gui::end ( ui );
		ways.push ( stock::text ( "Adds to the pose" ) );
		ways.push ( stock::text ( "Holds its pose" ) );
		views_stances_line ( made, "stance way", "Way" );
		place = ui.nodes.count ( );

		if ( gui::choice ( ui, "stance ways", ways [ way ].get ( ), ways, way ) && way != was && way >= 0 && way < ways.count ( ) )
			pending = stock::writer ( ).add ( "stance_set" ).add ( target ).add ( way == 0 ? " way=add" : " way=hold" ).take ( );

		gui::grow ( ui, place, 1.0f );
		gui::end ( ui );
		views_stances_line ( made, "stance buttons", "" );

		if ( gui::button ( ui, "Take again" ) )
			pending = stock::writer ( ).add ( "stance_take" ).add ( target ).add ( character ).take ( );

		if ( gui::button ( ui, "Remove" ) )
			pending = stock::writer ( ).add ( "stance_remove" ).add ( target ).take ( );

		gui::end ( ui );

	}

	views_stances_line ( made, "stance new", "" );

	if ( gui::button ( ui, "Add shown pose" ) ) {

		stock::text name = views_machine_free_name ( "Stance ", names.count ( ) + 1, [ & ] ( const char* tried ) { return animation::stances_find ( shown.made, tried ) >= 0; } );

		pending = stock::writer ( ).add ( "stance_add" ).add ( file ).add ( character ).add ( " name=" ).add ( actions_quoted ( name ) ).take ( );
		made.stance = name;

	}

	gui::end ( ui );

}

void workshop::views_stances ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending ) {

	const animation::shelf_stances* shown = play::stances_of ( in, one );
	bool many = made.chosen.count ( ) > 1;
	bool any = shown && !shown->failed && !shown->made.stances.empty ( );
	lathe::stances_3d kept;

	if ( !world::cells_read ( in, one, in.types.stances_3d, kept ) )
		return;

	if ( !many && shown && !shown->problem.empty ( ) )
		views_controls_note ( made, shown->problem, shown->failed );

	if ( many || !shown || !shown->failed )
		views_parameters_title ( made, many ? "Select one character to see its stances" : !shown ? "Pick a stances file to see its stances" : any ? "Amounts" : "The file has no stances yet" );

	if ( many || !shown || shown->failed )
		return;

	for ( int32_t s = 0; s < shown->made.stances.count ( ); s++ ) {

		const animation::stance& stance = shown->made.stances [ s ];
		value_row row;

		row.name = stance.name;
		row.value = play::stances_value ( kept, stance.key );
		row.own = kept.find ( stance.key ) >= 0;
		row.index = s;
		row.action = "stance_weigh";
		row.reset = "Show none of it";
		views_controls_row ( made, in, one, "stances_3d", row, keying, pending );

	}

	if ( !made.play.playing )
		views_stances_edit ( made, *shown, pending );

}