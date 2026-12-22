#include "workshop/views/weighing/weighing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/listing/listing.h"
#include "workshop/views/content/content.h"
#include "workshop/views/ship/ship.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_weighing ( shell& made ) {

	gui::context& ui = made.ui;
	weighed_state& state = made.weighed;

	weighing_refresh ( state, browsing_root ( *made.at->game ), made.shipped.count );

	if ( state.places.empty ( ) )
		return;

	gui::column ( ui, "weights", made.look.space_small );
	views_weighing_bar ( made );

	if ( !state.problem.empty ( ) )
		gui::label ( ui, state.problem.get ( ), gui::tone::ACCENT );

	if ( state.now.made != 0 ) {

		views_weighing_steps ( made );
		views_weighing_files ( made );

	}

	gui::end ( ui );

}

void workshop::views_weighing_bar ( shell& made ) {

	gui::context& ui = made.ui;
	weighed_state& state = made.weighed;
	stock::list < stock::text > ships;
	stock::list < stock::text > others;
	int32_t picked = -1;
	int32_t against = -1;

	others.push ( stock::text ( "nothing" ) );

	for ( const ship::history_place& one : state.places ) {

		ships.push ( weighing_named ( one, made.hub_offset ) );
		others.push ( ships.back ( ) );

	}

	views_weighing_choice ( made, "Sizes of" );

	bool turned = gui::choice ( ui, "ship", ships [ state.picked ].get ( ), ships, picked ) && picked >= 0;

	views_weighing_filled ( made );
	views_weighing_choice ( made, "Against" );

	bool compared = gui::choice ( ui, "against", others [ state.against + 1 ].get ( ), others, against ) && against >= 0;

	views_weighing_filled ( made );
	views_weighing_choice ( made, "Find" );

	int32_t find = ui.nodes.count ( );
	stock::text typed;

	if ( gui::field_kept ( gui::text_field ( ui, "find", state.find.get ( ), typed ) ) )
		state.find = typed;

	state.sought = ui.nodes [ find ].focused ? ui.editing : state.find;
	gui::field_hint ( ui, find, "Search" );
	gui::with_icon ( ui, find, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	views_weighing_filled ( made );
	if ( turned || compared )
		weighing_pick ( state, turned ? picked : state.picked, compared ? against - 1 : state.against );

}

void workshop::views_weighing_choice ( shell& made, const char* name ) {

	gui::context& ui = made.ui;

	gui::row ( ui, name, made.look.space );
	gui::size ( ui, gui::label ( ui, name, gui::tone::TEXT_DIM ), SHIP_NAME_WIDTH, 0.0f );

}

void workshop::views_weighing_filled ( shell& made ) {

	gui::context& ui = made.ui;

	gui::grow ( ui, ui.nodes.count ( ) - 1, 1.0f );
	gui::end ( ui );

}

void workshop::views_weighing_row ( shell& made, const char* key, const stock::text& name, const stock::text& size, const stock::text& change, gui::tone ink, int32_t index ) {

	gui::context& ui = made.ui;

	gui::row ( ui, key, made.look.space, 0.0f, index );

	int32_t shown = gui::label ( ui, name.get ( ), ink );

	gui::keep_end ( ui, shown );
	gui::grow ( ui, shown, 1.0f );
	gui::size ( ui, gui::label ( ui, size.get ( ), ink == gui::tone::TEXT_DIM ? ink : gui::tone::TEXT ), WEIGHING_NUMBER_WIDTH, 0.0f );

	if ( made.weighed.against >= 0 )
		gui::size ( ui, gui::label ( ui, change.get ( ), gui::tone::TEXT_DIM ), WEIGHING_NUMBER_WIDTH, 0.0f );

	gui::end ( ui );

}

void workshop::views_weighing_steps ( shell& made ) {

	weighed_state& state = made.weighed;
	bool compared = state.against >= 0;

	views_weighing_row ( made, "step names", stock::text ( "Step" ), stock::text ( "Time" ), stock::text ( "Before" ), gui::tone::TEXT_DIM, 0 );

	for ( int32_t i = 0; i < state.now.steps.count ( ); i++ ) {

		const ship::history_step& step = state.now.steps [ i ];
		stock::text before = compared ? stock::writer ( ).duration ( weighing_step ( state.before, step.name ) ).take ( ) : stock::text ( );

		views_weighing_row ( made, "step", step.name, stock::writer ( ).duration ( step.seconds ).take ( ), before, gui::tone::TEXT, i );

	}

}

void workshop::views_weighing_files ( shell& made ) {

	gui::context& ui = made.ui;
	weighed_state& state = made.weighed;
	stock::text opened;
	bool compared = state.against >= 0;
	bool started = ui.pointer.down && !ui.was_down;
	int32_t shown = 0;
	int32_t left = 0;

	views_weighing_row ( made, "file names", stock::text ( compared ? "What changed" : "File" ), stock::text ( "Size" ), stock::text ( "Change" ), gui::tone::TEXT_DIM, 0 );

	for ( const weighed_file& one : state.files ) {

		if ( !state.sought.empty ( ) && !stock::contains_folded ( one.path.get ( ), state.sought.get ( ) ) )
			continue;

		if ( shown == WEIGHING_SHOWN ) {

			left++;

			continue;

		}

		int32_t row = ui.nodes.count ( );

		views_weighing_row ( made, "file", one.path, one.has ? stock::writer ( ).bytes ( one.size ).take ( ) : stock::text ( ), weighing_change ( one ), gui::tone::TEXT, shown );
		shown++;

		if ( started && ui.pointer.twice && ui.nodes [ row ].hovered && one.inside && one.has )
			opened = one.path;

	}

	if ( shown == 0 )
		gui::label ( ui, state.files.empty ( ) ? "Every file is the same" : "No file has that name", gui::tone::TEXT_DIM );

	if ( left > 0 )
		gui::label ( ui, stock::writer ( ).add ( "and " ).number ( left ).add ( " smaller ones; type part of a name to find one" ).get ( ), gui::tone::TEXT_DIM );

	int64_t change = state.now.total - state.before.total;
	stock::text turned = stock::writer ( ).letter ( change < 0 ? '-' : '+' ).bytes ( stock::max ( change, -change ) ).take ( );

	views_weighing_row ( made, "all of it", stock::text ( "The whole folder" ), stock::writer ( ).bytes ( state.now.total ).take ( ), compared && change != 0 ? turned : stock::text ( ), gui::tone::TEXT, 0 );

	if ( opened.empty ( ) )
		return;

	stock::text path = stock::path_join ( state.root, opened );

	made.content.folder = stock::path_parent ( path );
	views_content_pick ( made, path, listing_kind_of ( path, false ) );
	shell_show ( made, dock_view::CONTENT );

}