#include "workshop/views/states/states.h"
#include "workshop/toolbar/toolbar.h"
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

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool wide = !before || before->width >= STATES_BESIDE;

	views_states_bar ( made, wanted );

	if ( kept.compared.empty ( ) ) {

		views_states_list ( made, wanted );

	} else if ( !wide ) {

		views_states_compared ( made, true, wanted );

	} else {

		gui::grow ( ui, gui::row ( ui, "states body", made.look.space_large ), 1.0f );

		int32_t left = gui::column ( ui, "states kept", made.look.space_small );

		ui.nodes [ left ].want_width = 1.0f;
		gui::grow ( ui, left, STATES_LIST_SHARE );
		views_states_list ( made, wanted );
		gui::end ( ui );

		int32_t right = gui::column ( ui, "states compared", made.look.space_small );

		ui.nodes [ right ].want_width = 1.0f;
		gui::grow ( ui, right, 1.0f - STATES_LIST_SHARE );
		views_states_compared ( made, false, wanted );
		gui::end ( ui );
		gui::end ( ui );

	}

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

	if ( kept.listed.empty ( ) && !versions ) {

		gui::label ( ui, "No states of this scene yet. A state keeps the scene as it is now, to compare with or go back to.", gui::tone::TEXT_DIM );

		return;

	}

	gui::grow ( ui, gui::scroller ( ui, "state rows", 0.0f ), 1.0f );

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

void workshop::views_states_compared ( shell& made, bool alone, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const shelving_state& kept = made.shelving;
	int32_t head = gui::row ( ui, "compared bar", made.look.space );
	int32_t count = kept.differences.count ( );
	stock::writer said;

	said.add ( kept.version_file.empty ( ) ? "Compared" : stock::path_name ( kept.version_file ).get ( ) ).add ( kept.version_file.empty ( ) ? " with " : " compared with " ).add ( kept.version ? "commit " : "" ).add ( kept.compared ).add ( ": " ).number ( count ).add ( count == 1 ? " difference" : " differences" );
	gui::align ( ui, head, gui::node_align::CENTER );

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	gui::tip ( ui, words, said.get ( ) );

	if ( alone && kept.version_file.empty ( ) && shell_icon_tool ( made, kept.version ? "Restore the scene to this commit" : "Restore the scene to this state", kept.version ? "scene_restore" : "state_restore", gui::glyph::UNDO, gui::tone::TEXT_DIM ) )
		wanted = kept.version ? action_line ( "scene_restore" ).text ( "version", kept.compared ).take ( ) : action_line ( "state_restore" ).text ( "name", kept.compared ).take ( );

	if ( shell_button ( made, "Stop comparing", "state_compare" ) )
		wanted = action_line ( "state_compare" ).text ( "name", "" ).take ( );

	gui::end ( ui );

	int32_t rows = gui::scroller ( ui, "difference rows", 0.0f );

	gui::grow ( ui, rows, 1.0f );

	for ( int32_t i = 0; i < kept.differences.count ( ); i++ ) {

		const compared_difference& one = kept.differences [ i ];

		if ( i == 0 || kept.differences [ i - 1 ].id != one.id || !( kept.differences [ i - 1 ].name == one.name ) )
			views_states_changed ( made, one, i );

		if ( !one.type.empty ( ) )
			views_states_difference ( made, one, i );

	}

	gui::end ( ui );

}

void workshop::views_states_changed ( shell& made, const compared_difference& one, int32_t index ) {

	gui::context& ui = made.ui;
	bool entities = contrasting_entities ( made.shelving.version_file );
	bool whole = one.type.empty ( );
	compared_change change = whole ? one.change : compared_change::CHANGED;
	int32_t bar = gui::row ( ui, stock::writer ( ).add ( "changed " ).number ( index ).take ( ).get ( ), made.look.space, made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].fill = gui::tone::RAISED;
	ui.nodes [ bar ].radius = made.look.radius;
	ui.nodes [ bar ].want_height = made.look.control_height;
	gui::icon ( ui, "mark", entities ? gui::glyph::ENTITY : gui::glyph::NETWORK, ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t name = gui::label ( ui, one.name.empty ( ) ? "Entity" : one.name.get ( ), gui::tone::TEXT );

	ui.nodes [ name ].cut_end = true;

	int32_t number = gui::label ( ui, entities ? stock::writer ( ).letter ( '@' ).natural ( one.id ).take ( ).get ( ) : "", gui::tone::TEXT_DIM );

	gui::grow ( ui, number, 1.0f );
	ui.nodes [ number ].cut_end = true;
	gui::label ( ui, comparing_change_name ( change ), change == compared_change::CHANGED ? gui::tone::TEXT_DIM : gui::tone::ACCENT );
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

	int32_t named = gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT );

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
	stock::text title = naming_label ( one.type.get ( ) );
	stock::list < states_value > values;

	views_states_values ( one.type, one.before, false, values );
	views_states_values ( one.type, one.after, true, values );

	for ( int32_t i = 0; i < values.count ( ); i++ ) {

		const states_value& value = values [ i ];
		stock::writer named;

		named.add ( title );

		if ( !value.field.empty ( ) )
			named.add ( "  " ).add ( naming_label ( value.field.get ( ) ) );

		int32_t row = gui::row ( ui, stock::writer ( ).add ( "difference " ).number ( index ).letter ( ' ' ).number ( i ).take ( ).get ( ), made.look.space, made.look.space_small );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		gui::size ( ui, gui::row ( ui, "gap" ), ICON_SIZE, 0.0f );
		gui::end ( ui );

		int32_t field = gui::label ( ui, named.get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ field ].want_width = STATES_FIELD_WIDTH;
		ui.nodes [ field ].cut_end = true;
		gui::tip ( ui, field, named.get ( ) );
		views_states_value ( made, "then", value.before, "Not there then", gui::tone::TEXT_DIM );
		gui::icon ( ui, "to", gui::glyph::RIGHT, ICON_SIZE, gui::tone::TEXT_DIM );
		views_states_value ( made, "now", value.after, "Not there now", gui::tone::TEXT );
		gui::end ( ui );

	}

}

void workshop::views_states_value ( shell& made, const char* key, const stock::text& words, const char* missing, gui::tone tone ) {

	gui::context& ui = made.ui;
	int32_t box = gui::row ( ui, key );

	gui::align ( ui, box, gui::node_align::CENTER );
	ui.nodes [ box ].want_width = 1.0f;
	gui::grow ( ui, box, 1.0f );

	int32_t said = gui::label ( ui, words.empty ( ) ? "-" : words.get ( ), words.empty ( ) ? gui::tone::TEXT_DIM : tone );

	ui.nodes [ said ].want_width = 1.0f;
	ui.nodes [ said ].cut_end = true;
	gui::grow ( ui, said, 1.0f );
	gui::tip ( ui, said, words.empty ( ) ? missing : words.get ( ) );
	gui::end ( ui );

}

void workshop::views_states_values ( const stock::text& type, const stock::text& lines, bool now, stock::list < states_value >& out ) {

	stock::text head = stock::writer ( ).add ( type ).letter ( '.' ).take ( );
	int32_t start = 0;

	while ( start < lines.size ( ) ) {

		int32_t end = lines.find ( "\n", start );

		if ( end < 0 )
			end = lines.size ( );

		stock::text value = views_states_compact ( lines.part ( start, end - start ) );
		stock::text field;

		start = end + 1;

		if ( value.empty ( ) )
			continue;

		int32_t space = value.find ( " " );

		if ( value.starts ( head.get ( ) ) && space > head.size ( ) ) {

			field = value.part ( head.size ( ), space - head.size ( ) );
			value = value.part ( space + 1, value.size ( ) - space - 1 );

		} else if ( space == type.size ( ) && value.starts ( type.get ( ) ) ) {

			value = value.part ( space + 1, value.size ( ) - space - 1 );

		}

		int32_t at = 0;

		while ( at < out.count ( ) && !( out [ at ].field == field ) )
			at++;

		if ( at == out.count ( ) ) {

			states_value fresh;

			fresh.field = field;
			out.push ( stock::move ( fresh ) );

		}

		stock::text& side = now ? out [ at ].after : out [ at ].before;

		side = side.empty ( ) ? value : stock::writer ( ).add ( side ).add ( ", " ).add ( value ).take ( );

	}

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