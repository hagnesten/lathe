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
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_weighing ( shell& made ) {

	gui::context& ui = made.ui;
	weighed_state& state = made.weighed;

	weighing_refresh ( state, browsing_root ( *made.at->game ), made.shipped.count );

	if ( state.places.empty ( ) )
		return;

	int32_t box = gui::column ( ui, "weights", made.look.space_small );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool wide = !before || before->width >= WEIGHING_TRACK_LEAST;

	views_weighing_bar ( made, wide );

	if ( !state.problem.empty ( ) )
		gui::label ( ui, state.problem.get ( ), gui::tone::ACCENT );

	if ( state.now.made != 0 ) {

		views_weighing_steps ( made, wide );
		views_weighing_files ( made, wide );

	}

	gui::end ( ui );

}

void workshop::views_weighing_named ( shell& made, const char* name, bool wide ) {

	gui::context& ui = made.ui;

	if ( !wide ) {

		gui::end ( ui );
		views_ship_row ( made, name, 0 );

	}

	if ( !wide || *name )
		gui::size ( ui, gui::label ( ui, name, gui::tone::TEXT_DIM ), wide ? 0.0f : SHIP_NAME_WIDTH, 0.0f );

}

void workshop::views_weighing_bar ( shell& made, bool wide ) {

	gui::context& ui = made.ui;
	weighed_state& state = made.weighed;
	stock::list < stock::text > ships;
	stock::list < stock::text > others;
	stock::text typed;
	int32_t picked = -1;
	int32_t against = -1;

	others.push ( stock::text ( "nothing" ) );

	for ( const ship::history_place& one : state.places ) {

		ships.push ( weighing_named ( one, made.hub_offset ) );
		others.push ( ships.back ( ) );

	}

	views_ship_row ( made, "weights bar", 0 );
	gui::size ( ui, gui::label ( ui, "Compare", gui::tone::TEXT_DIM ), wide ? 0.0f : SHIP_NAME_WIDTH, 0.0f );

	int32_t first = ui.nodes.count ( );
	bool turned = gui::choice ( ui, "ship", ships [ state.picked ].get ( ), ships, picked ) && picked >= 0;

	gui::grow ( ui, first, 1.0f );
	views_weighing_named ( made, "with", wide );

	int32_t second = ui.nodes.count ( );
	bool compared = gui::choice ( ui, "against", others [ state.against + 1 ].get ( ), others, against ) && against >= 0;

	gui::grow ( ui, second, 1.0f );
	views_weighing_named ( made, "", wide );

	int32_t find = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "find", state.find.get ( ), typed ) ) )
		state.find = typed;

	state.sought = ui.nodes [ find ].focused ? ui.editing : state.find;
	gui::field_hint ( ui, find, "Search" );
	gui::with_icon ( ui, find, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, find, 1.0f );
	gui::end ( ui );

	if ( turned || compared )
		weighing_pick ( state, turned ? picked : state.picked, compared ? against - 1 : state.against );

}

void workshop::views_weighing_steps ( shell& made, bool wide ) {

	weighed_state& state = made.weighed;
	bool compared = state.against >= 0;
	double longest = 0.0;
	double all = 0.0;

	for ( const ship::history_step& step : state.now.steps ) {

		longest = stock::max ( longest, step.seconds );
		all += step.seconds;

	}

	if ( !views_ship_fold ( made, ship_group::STEPS, "Steps", "How long each one took", stock::writer ( ).duration ( all ).take ( ) ) )
		return;

	views_weighing_head ( made, "step names", "Step", "Time", "Before", wide );

	for ( int32_t i = 0; i < state.now.steps.count ( ); i++ ) {

		const ship::history_step& step = state.now.steps [ i ];
		weighing_line line;

		line.key = "step";
		line.index = i;
		line.kind = views_weighing_glyph ( step.name );
		line.name = step.name;
		line.size = stock::writer ( ).duration ( step.seconds ).take ( );
		line.share = longest > 0.0 ? static_cast < float > ( step.seconds / longest ) : 0.0f;

		if ( compared )
			line.change = stock::writer ( ).duration ( weighing_step ( state.before, step.name ) ).take ( );

		views_weighing_row ( made, line, wide );
		gui::end ( made.ui );

	}

}

gui::glyph workshop::views_weighing_glyph ( const stock::text& step ) {

	if ( step.find ( "code" ) >= 0 )
		return gui::glyph::CODE;

	if ( step.find ( "parts" ) >= 0 )
		return gui::glyph::LAYERS;

	if ( step.find ( "files" ) >= 0 )
		return gui::glyph::SEARCH;

	if ( step.find ( "pack" ) >= 0 )
		return gui::glyph::SHIP;

	return step.find ( "runs" ) >= 0 ? gui::glyph::PLAY : gui::glyph::SETTINGS;

}

void workshop::views_weighing_head ( shell& made, const char* key, const char* name, const char* size, const char* change, bool wide ) {

	gui::context& ui = made.ui;

	views_ship_row ( made, key, 0 );
	gui::grow ( ui, gui::label ( ui, name, gui::tone::TEXT_DIM ), 1.0f );

	if ( wide )
		gui::size ( ui, gui::label ( ui, "", gui::tone::TEXT_DIM ), WEIGHING_TRACK_WIDTH, 0.0f );

	gui::size ( ui, gui::label ( ui, size, gui::tone::TEXT_DIM ), WEIGHING_NUMBER_WIDTH, 0.0f );

	if ( made.weighed.against >= 0 )
		gui::size ( ui, gui::label ( ui, change, gui::tone::TEXT_DIM ), WEIGHING_NUMBER_WIDTH, 0.0f );

	gui::end ( ui );

	int32_t rule = gui::row ( ui, "weights rule", 0.0f, 0.0f, ui.nodes.count ( ) );

	gui::size ( ui, rule, 0.0f, 1.0f );
	ui.nodes [ rule ].fill = gui::tone::BORDER;
	gui::end ( ui );

}

int32_t workshop::views_weighing_row ( shell& made, const weighing_line& line, bool wide ) {

	gui::context& ui = made.ui;
	int32_t row = views_ship_row ( made, line.key, line.index );

	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].want_height = made.look.control_height;
	ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	gui::icon ( ui, "kind", line.kind, SHIP_ICON, gui::tone::TEXT_DIM );

	int32_t name = gui::label_name ( ui, line.name.get ( ) );

	gui::keep_end ( ui, name );
	gui::grow ( ui, name, 1.0f );
	gui::tip ( ui, name, line.name.get ( ) );

	if ( wide )
		views_weighing_track ( made, line.share, line.fill );

	gui::size ( ui, gui::label ( ui, line.size.get ( ) ), WEIGHING_NUMBER_WIDTH, 0.0f );

	if ( made.weighed.against >= 0 )
		gui::size ( ui, gui::label ( ui, line.change.get ( ), line.ink ), WEIGHING_NUMBER_WIDTH, 0.0f );

	return row;

}

void workshop::views_weighing_track ( shell& made, float share, gui::tone fill ) {

	gui::context& ui = made.ui;
	int32_t track = gui::row ( ui, "weight track" );
	float part = stock::clamp ( share, WEIGHING_BAR_LEAST, 1.0f );

	gui::size ( ui, track, WEIGHING_TRACK_WIDTH, WEIGHING_BAR );
	ui.nodes [ track ].fill = gui::tone::CONTROL;
	ui.nodes [ track ].radius = WEIGHING_BAR_RADIUS;

	int32_t bar = gui::row ( ui, "weight bar" );

	gui::grow ( ui, bar, part );
	ui.nodes [ bar ].fill = fill;
	ui.nodes [ bar ].radius = WEIGHING_BAR_RADIUS;
	gui::end ( ui );

	if ( part < 1.0f )
		gui::space ( ui, "rest", 1.0f - part );

	gui::end ( ui );

}

void workshop::views_weighing_files ( shell& made, bool wide ) {

	gui::context& ui = made.ui;
	weighed_state& state = made.weighed;
	stock::text opened;
	stock::writer total;
	bool compared = state.against >= 0;
	bool started = ui.pointer.down && !ui.was_down;
	int64_t change = state.now.total - state.before.total;
	int64_t most = 1;
	int32_t shown = 0;
	int32_t left = 0;

	total.bytes ( state.now.total );

	if ( compared && change != 0 )
		total.add ( change < 0 ? ", " : ", +" ).add ( change < 0 ? "-" : "" ).bytes ( stock::max ( change, -change ) );

	if ( !views_ship_fold ( made, ship_group::FILES, compared ? "What changed" : "Files", compared ? "The largest change first" : "The largest first", total.take ( ) ) )
		return;

	for ( const weighed_file& one : state.files )
		most = stock::max ( most, compared ? stock::max ( one.size - one.before, one.before - one.size ) : one.size );

	views_weighing_head ( made, "file names", "File", "Size", "Change", wide );

	for ( const weighed_file& one : state.files ) {

		if ( !state.sought.empty ( ) && !stock::contains_folded ( one.path.get ( ), state.sought.get ( ) ) )
			continue;

		if ( shown == WEIGHING_SHOWN ) {

			left++;

			continue;

		}

		int64_t moved = one.size - one.before;
		weighing_line line;

		line.key = "file";
		line.index = shown++;
		line.kind = views_content_glyph ( listing_kind_of ( one.path, false ) );
		line.name = one.path;
		line.size = one.has ? stock::writer ( ).bytes ( one.size ).take ( ) : stock::text ( );
		line.change = weighing_change ( one );
		line.share = static_cast < float > ( static_cast < double > ( compared ? stock::max ( moved, -moved ) : one.size ) / static_cast < double > ( most ) );
		line.fill = compared && moved > 0 ? gui::tone::WARNING : gui::tone::ACCENT;
		line.ink = compared && moved > 0 ? gui::tone::WARNING : gui::tone::TEXT_DIM;

		int32_t row = views_weighing_row ( made, line, wide );

		gui::end ( ui );

		if ( started && ui.pointer.twice && ui.nodes [ row ].hovered && one.inside && one.has )
			opened = one.path;

	}

	if ( shown == 0 )
		gui::label ( ui, state.files.empty ( ) ? "Every file is the same" : "No file has that name", gui::tone::TEXT_DIM );

	if ( left > 0 )
		gui::label ( ui, stock::writer ( ).add ( "and " ).number ( left ).add ( " smaller ones; type part of a name to find one" ).get ( ), gui::tone::TEXT_DIM );

	if ( opened.empty ( ) )
		return;

	stock::text path = stock::path_join ( state.root, opened );

	made.content.folder = stock::path_parent ( path );
	views_content_pick ( made, path, listing_kind_of ( path, false ) );
	shell_show ( made, dock_view::CONTENT );

}