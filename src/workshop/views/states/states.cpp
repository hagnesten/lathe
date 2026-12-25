#include "workshop/views/states/states.h"
#include "workshop/contrasting/contrasting.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "stock/math/scalar/scalar.h"
#include "stock/calendar/dates/dates.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_states ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "states", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.doc || !made.at ) {

		gui::label ( ui, "No scene is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	stock::text folder = shelving_folder ( *made.at );

	if ( folder.empty ( ) ) {

		gui::label ( ui, "States are kept in a project; open one to save states of its scenes", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	shelving_state& kept = made.shelving;

	if ( kept.listed_stale || !( kept.listed_for == folder ) ) {

		shelving_list ( folder, kept.listed );
		kept.listed_for = folder;
		kept.listed_stale = false;

	}

	if ( !kept.compared.empty ( ) && ( kept.compared_at != made.doc->at || kept.compared_steps != made.doc->steps.count ( ) ) ) {

		stock::text ignored;

		shelving_refresh ( *made.at, ignored );

	}

	views_states_bar ( made, wanted );
	views_states_list ( made, wanted );

	if ( !kept.compared.empty ( ) )
		views_states_compared ( made, wanted );

	gui::end ( ui );

	if ( !wanted.empty ( ) ) {

		if ( wanted.starts ( "state_save" ) )
			made.state_typed = stock::text ( );

		shell_act ( made, wanted.get ( ) );

	}

}

void workshop::views_states_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "states bar", made.look.space );
	stock::text typed;

	gui::align ( ui, bar, gui::node_align::CENTER );

	int32_t field = ui.nodes.count ( );
	gui::field_end named = gui::text_field ( ui, "state name", made.state_typed.get ( ), typed );

	gui::field_hint ( ui, field, "Name of a new state" );
	gui::grow ( ui, field, 1.0f );

	if ( gui::field_kept ( named ) )
		made.state_typed = typed;

	if ( ( shell_button ( made, "Save state", "state_save" ) || named == gui::field_end::ENTERED ) && !made.state_typed.empty ( ) )
		wanted = action_line ( "state_save" ).text ( "name", made.state_typed ).take ( );

	if ( shell_icon_tool ( made, "List the commits that changed this scene", "scene_versions", gui::glyph::BRANCH, gui::tone::TEXT_DIM ) )
		wanted = stock::text ( "scene_versions" );

	gui::end ( ui );

}

void workshop::views_states_heading ( shell& made, const char* words, int32_t count ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, words, made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].radius = made.look.radius;
	gui::grow ( ui, gui::label ( ui, words, gui::tone::TEXT ), 1.0f );
	gui::label ( ui, stock::writer ( ).number ( count ).take ( ).get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::views_states_version ( shell& made, const scene_version& one, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const shelving_state& kept = made.shelving;
	bool compared = kept.version && kept.version_file.empty ( ) && kept.compared == one.commit;
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "version " ).add ( one.commit ).take ( ).get ( ), made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = compared ? gui::tone::ACCENT_SOFT : ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	gui::icon ( ui, "mark", gui::glyph::BRANCH, ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t message = gui::label ( ui, one.message.get ( ), gui::tone::TEXT );

	gui::grow ( ui, message, 1.0f );
	ui.nodes [ message ].cut_end = true;
	gui::tip ( ui, message, one.message.get ( ) );

	int32_t when = gui::label ( ui, stock::writer ( ).add ( one.commit ).add ( "  " ).add ( one.day ).take ( ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ when ].want_width = STATES_VERSION_WIDTH;
	ui.nodes [ when ].cut_end = true;

	if ( shell_icon_tool ( made, compared ? "Stop comparing" : "Compare this commit with the scene now", "scene_compare", gui::glyph::SEARCH, compared ? gui::tone::ACCENT : gui::tone::TEXT_DIM ) )
		wanted = compared ? action_line ( "state_compare" ).text ( "name", "" ).take ( ) : action_line ( "scene_compare" ).text ( "version", one.commit ).take ( );

	if ( shell_icon_tool ( made, "Restore the scene to this commit", "scene_restore", gui::glyph::UNDO, gui::tone::TEXT_DIM ) )
		wanted = action_line ( "scene_restore" ).text ( "version", one.commit ).take ( );

	gui::end ( ui );

}

void workshop::views_states_list ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const shelving_state& kept = made.shelving;
	bool versions = !kept.versions.empty ( ) && kept.versions_for == made.doc->name;
	int32_t rows = kept.listed.count ( ) + ( versions ? kept.versions.count ( ) + ( kept.listed.empty ( ) ? 1 : 2 ) : 0 );

	if ( rows == 0 ) {

		gui::label ( ui, "No states of this scene yet. A state keeps the scene as it is now, to compare with or go back to.", gui::tone::TEXT_DIM );

		return;

	}

	int32_t list = gui::scroller ( ui, "state rows", 0.0f );

	if ( kept.compared.empty ( ) )
		gui::grow ( ui, list, 1.0f );
	else
		ui.nodes [ list ].want_height = stock::min ( STATES_LIST_MOST, static_cast < float > ( rows ) * ( SHELL_TOOL_SIDE + made.look.space_small * 2.0f ) );

	if ( versions && !kept.listed.empty ( ) )
		views_states_heading ( made, "Saved states", kept.listed.count ( ) );

	for ( const shelved_state& one : kept.listed )
		views_states_row ( made, one, wanted );

	if ( versions ) {

		views_states_heading ( made, "Commits", kept.versions.count ( ) );

		for ( const scene_version& one : kept.versions )
			views_states_version ( made, one, wanted );

	}

	gui::end ( ui );

}

void workshop::views_states_compared ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const shelving_state& kept = made.shelving;
	int32_t head = gui::row ( ui, "compared bar", made.look.space );
	int32_t count = kept.differences.count ( );
	stock::writer said;

	said.add ( kept.version_file.empty ( ) ? "Compared" : stock::path_name ( kept.version_file ).get ( ) ).add ( kept.version_file.empty ( ) ? " with " : " compared with " ).add ( kept.version ? "commit " : "" ).add ( kept.compared ).add ( ": " ).number ( count ).add ( count == 1 ? " difference" : " differences" ).add ( count > 0 ? ", then on the left and now on the right" : "" );
	gui::align ( ui, head, gui::node_align::CENTER );

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;

	if ( shell_button ( made, "Stop comparing", "state_compare" ) )
		wanted = action_line ( "state_compare" ).text ( "name", "" ).take ( );

	gui::end ( ui );

	int32_t rows = gui::scroller ( ui, "difference rows", 0.0f );

	gui::grow ( ui, rows, 1.0f );

	for ( int32_t i = 0; i < kept.differences.count ( ); i++ )
		views_states_difference ( made, kept.differences [ i ], i );

	gui::end ( ui );

}

void workshop::views_states_row ( shell& made, const shelved_state& one, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::writer key;
	stock::writer when;
	bool compared = !made.shelving.version && made.shelving.compared == one.name.get ( );

	key.add ( "state " ).add ( one.name );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = compared ? gui::tone::ACCENT_SOFT : ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	gui::icon ( ui, "mark", gui::glyph::SCENE, ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t named = gui::label ( ui, one.name.get ( ), gui::tone::TEXT );

	gui::grow ( ui, named, 1.0f );
	ui.nodes [ named ].cut_end = true;

	if ( one.modified > 0 ) {

		stock::date_parts parts = stock::dates_split ( one.modified + made.hub_offset );

		stock::dates_write_day ( parts, when );
		when.letter ( ' ' );
		stock::dates_write_time ( parts, when );

	}

	int32_t date = gui::label ( ui, when.get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ date ].want_width = STATES_WHEN_WIDTH;
	ui.nodes [ date ].cut_start = true;

	if ( shell_icon_tool ( made, compared ? "Stop comparing" : "Compare with the scene now", "state_compare", gui::glyph::SEARCH, compared ? gui::tone::ACCENT : gui::tone::TEXT_DIM ) )
		wanted = action_line ( "state_compare" ).text ( "name", compared ? stock::text ( ) : one.name ).take ( );

	if ( shell_icon_tool ( made, "Restore the scene to this state", "state_restore", gui::glyph::UNDO, gui::tone::TEXT_DIM ) )
		wanted = action_line ( "state_restore" ).text ( "name", one.name ).take ( );

	if ( shell_icon_tool ( made, "Delete this state", "state_delete", gui::glyph::REMOVE, gui::tone::TEXT_DIM ) )
		wanted = action_line ( "state_delete" ).text ( "name", one.name ).take ( );

	gui::end ( ui );

}

void workshop::views_states_difference ( shell& made, const compared_difference& one, int32_t index ) {

	gui::context& ui = made.ui;
	stock::writer key;
	stock::writer who;

	key.add ( "difference " ).number ( index );
	who.add ( one.name.empty ( ) ? "Entity" : one.name.get ( ) );

	if ( contrasting_entities ( made.shelving.version_file ) )
		who.add ( " @" ).natural ( one.id );

	gui::column ( ui, key.get ( ), made.look.space_small, made.look.space_small );

	int32_t head = gui::row ( ui, "head", made.look.space );

	gui::align ( ui, head, gui::node_align::CENTER );

	int32_t change = gui::label ( ui, comparing_change_name ( one.change ), one.change == compared_change::CHANGED ? gui::tone::TEXT_DIM : gui::tone::ACCENT );
	int32_t name = gui::label ( ui, who.get ( ), gui::tone::TEXT );
	int32_t type = gui::label ( ui, one.type.empty ( ) ? contrasting_entities ( made.shelving.version_file ) ? "Whole entity" : "All of it" : naming_label ( one.type.get ( ) ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ change ].want_width = STATES_CHANGE_WIDTH;
	ui.nodes [ name ].want_width = 1.0f;
	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );
	ui.nodes [ type ].want_width = STATES_TYPE_WIDTH;
	ui.nodes [ type ].cut_end = true;
	gui::end ( ui );

	gui::row ( ui, "lines", made.look.space );

	int32_t gap = gui::column ( ui, "gap" );

	gui::size ( ui, gap, STATES_CHANGE_WIDTH, 0.0f );
	gui::end ( ui );

	int32_t before = gui::label ( ui, one.before.empty ( ) ? "-" : views_states_compact ( one.before ).get ( ), gui::tone::TEXT_DIM );
	int32_t after = gui::label ( ui, one.after.empty ( ) ? "-" : views_states_compact ( one.after ).get ( ), gui::tone::TEXT );

	ui.nodes [ before ].want_width = 1.0f;
	ui.nodes [ after ].want_width = 1.0f;
	gui::grow ( ui, before, 1.0f );
	gui::grow ( ui, after, 1.0f );
	ui.nodes [ before ].cut_end = true;
	ui.nodes [ after ].cut_end = true;
	gui::tip ( ui, before, one.before.empty ( ) ? "Not there then" : one.before.get ( ) );
	gui::tip ( ui, after, one.after.empty ( ) ? "Not there now" : one.after.get ( ) );
	gui::end ( ui );
	gui::end ( ui );

}

stock::text workshop::views_states_compact ( const stock::text& lines ) {

	stock::writer out;
	int32_t start = 0;

	while ( start < lines.size ( ) ) {

		int32_t end = start;

		while ( end < lines.size ( ) && lines [ end ] != '\n' )
			end++;

		int32_t at = start;

		if ( at < end && lines [ at ] == '@' ) {

			while ( at < end && lines [ at ] != ' ' )
				at++;

			while ( at < end && lines [ at ] == ' ' )
				at++;

		}

		if ( end > at ) {

			stock::text line = lines.part ( at, end - at );

			if ( !( line == "entity" ) && !line.starts ( "entity " ) ) {

				if ( out.size ( ) > 0 )
					out.add ( "   " );

				out.add ( line );

			}

		}

		start = end + 1;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}