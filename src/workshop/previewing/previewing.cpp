#include "workshop/previewing/previewing.h"
#include "gui/audit/audit.h"
#include "stock/math/scalar/scalar.h"

constinit const workshop::preview_size workshop::previewing_sizes [ PREVIEWING_SIZES ] = {
	{ "project", "Project window", 0, 0 },
	{ "1280x720", "1280 \xC3\x97 720", 1280, 720 },
	{ "1920x1080", "1920 \xC3\x97 1080", 1920, 1080 },
	{ "3840x2160", "3840 \xC3\x97 2160", 3840, 2160 },
	{ "2560x1080", "2560 \xC3\x97 1080", 2560, 1080 },
	{ "1280x800", "1280 \xC3\x97 800", 1280, 800 },
	{ "2048x1536", "2048 \xC3\x97 1536", 2048, 1536 },
	{ "2340x1080", "2340 \xC3\x97 1080", 2340, 1080 },
	{ "1080x2340", "1080 \xC3\x97 2340", 1080, 2340 }
};

void workshop::previewing_register ( action_registry& registry ) {

	stock::text sizes = actions_choices ( PREVIEWING_SIZES, [ ] ( int32_t i ) { return previewing_sizes [ i ].name; } );
	const action_row rows [ ] = {
		{
			.name = "interface_screen",
			.title = "Interface screen size",
			.description = "Sets the screen size the Interface view lays the game's interface out for; the picture is scaled to fit the view.",
			.keywords = "interface screen size resolution aspect phone tablet layout",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = previewing_size,
			.arguments = { { .name = "size", .kind = argument_kind::CHOICE, .tip = "project is the game's own window size", .required = true, .choices = sizes.get ( ) } }
		},
		{
			.name = "interface_show",
			.title = "Interface view marks",
			.description = "Shows or hides the safe area and the widgets' boxes in the Interface view, and says whether a click there picks a widget or uses it.",
			.keywords = "interface safe area boxes outlines pick use widgets layout",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = previewing_show,
			.arguments = {
				{ .name = "what", .kind = argument_kind::CHOICE, .tip = "safe shades what lies outside the safe area, boxes outlines every widget, pick makes clicks pick widgets instead of using them", .required = true, .choices = "safe boxes pick" },
				{ .name = "shown", .kind = argument_kind::CHOICE, .tip = "on or off; switches it over when left out", .choices = "on off" }
			}
		},
		{
			.name = "interface_pick",
			.title = "Pick a widget",
			.description = "Picks a widget of the game's interface by its path, outlines it in the Interface view, and returns its box, spacing, text size and state.",
			.keywords = "interface widget box size spacing color state",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = previewing_pick,
			.arguments = { { .name = "path", .tip = "The widget's keys from the outside in, such as menu/Resume, as interface_tree lists them; empty picks nothing" } }
		},
		{
			.name = "interface_tree",
			.title = "List the interface",
			.description = "Lists the widgets of the game's interface as last drawn, each with its path, place, size and state.",
			.keywords = "interface widgets tree layout places sizes list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = previewing_tree
		},
		{
			.name = "interface_audit",
			.title = "Check the interface",
			.description = "Checks the game's interface as last drawn for text cut short, widgets that overlap or spill out of their container, and parts off the screen.",
			.keywords = "interface check audit cut clipped text overlap spill off screen",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = previewing_audit
		}
	};

	actions_rows ( registry, rows );
}

void workshop::previewing_place ( previewing_state& kept, const project* game, float x, float y, float width, float height ) {

	const project plain;
	const project& from = game ? *game : plain;

	kept.width = kept.size == 0 ? from.width : previewing_sizes [ kept.size ].width;
	kept.height = kept.size == 0 ? from.height : previewing_sizes [ kept.size ].height;

	float wide = static_cast < float > ( kept.width );
	float tall = static_cast < float > ( kept.height );

	kept.scale = stock::min ( width / wide, height / tall );
	kept.fit [ 2 ] = stock::round ( wide * kept.scale );
	kept.fit [ 3 ] = stock::round ( tall * kept.scale );
	kept.fit [ 0 ] = stock::round ( x + ( width - kept.fit [ 2 ] ) * 0.5f );
	kept.fit [ 1 ] = stock::round ( y + ( height - kept.fit [ 3 ] ) * 0.5f );

}

const gui::stage* workshop::previewing_shown ( const action_context& at ) {

	const gui::stage* on = at.play ? &at.play->stage : nullptr;

	if ( at.previewing && at.layout && dock_is_shown ( *at.layout, static_cast < int32_t > ( dock_view::INTERFACE ) ) )
		on = &at.previewing->stage;

	return on && !on->ui.nodes.empty ( ) ? on : nullptr;

}

int32_t workshop::previewing_find ( const gui::stage& on, const stock::text& path ) {

	for ( int32_t i = 0; !path.empty ( ) && i < on.traces.count ( ); i++ )
		if ( on.traces [ i ].path == path )
			return i;

	return PREVIEWING_NONE;

}

int32_t workshop::previewing_under ( const previewing_state& kept, float x, float y ) {

	const gui::stage& on = kept.stage;
	gui::pointer_state pointer;
	int32_t found = PREVIEWING_NONE;

	pointer.inside = true;
	pointer.x = ( x - kept.fit [ 0 ] ) / kept.scale;
	pointer.y = ( y - kept.fit [ 1 ] ) / kept.scale;

	for ( int32_t i = 0; i < on.traces.count ( ); i++ )
		if ( on.traces [ i ].kind != lathe::ui_kind::SPACE && gui::nodes_hit ( pointer, on.ui.nodes [ on.traces [ i ].node ] ) )
			found = i;

	return found;

}

void workshop::previewing_match ( gui::stage& to, const gui::stage& from ) {

	to.screens = from.screens;
	to.steered_below = from.steered_below;

	if ( from.languages.current >= 0 )
		gui::strings_pick ( to.languages, from.languages.tables [ from.languages.current ].code.get ( ) );

}

void workshop::previewing_pair ( float first, const char* between, float second, stock::writer& out ) {

	out.number ( static_cast < int64_t > ( first ) ).add ( between ).number ( static_cast < int64_t > ( second ) );

}

void workshop::previewing_write ( const gui::stage& on, int32_t trace, stock::writer& out ) {

	const gui::stage_trace& made = on.traces [ trace ];
	const gui::node& one = on.ui.nodes [ made.node ];

	out.add ( gui::stage_kind_class ( made.kind ) ).add ( " \"" ).add ( made.path ).add ( "\" at " );
	previewing_pair ( one.x, ",", one.y, out );
	previewing_pair ( one.width, "x", one.height, out.letter ( ' ' ) );

	if ( !made.words.empty ( ) && made.words != made.key )
		out.add ( " says \"" ).add ( made.words ).letter ( '"' );

	if ( one.skin >= 0 )
		out.add ( " class " ).add ( on.styled.skins [ one.skin ].name );

	if ( one.disabled )
		out.add ( " disabled" );

	if ( one.focused || one.navigated )
		out.add ( " focused" );

}

bool workshop::previewing_size ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.previewing ) {

		out.message = stock::text ( "there is no Interface view here" );

		return false;

	}

	for ( int32_t i = 0; i < PREVIEWING_SIZES; i++ )
		if ( stock::equal ( given.get ( "size" ), previewing_sizes [ i ].name ) )
			at.previewing->size = i;

	out.message = stock::text ( stock::writer ( ).add ( "the Interface view shows " ).add ( previewing_sizes [ at.previewing->size ].title ).get ( ) );

	return true;

}

bool workshop::previewing_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.previewing ) {

		out.message = stock::text ( "there is no Interface view here" );

		return false;

	}

	previewing_state& kept = *at.previewing;
	const char* shown = given.get ( "shown" );
	const char* names [ PREVIEWING_MARKS ] = { "safe", "boxes", "pick" };
	bool* marks [ PREVIEWING_MARKS ] = { &kept.safe, &kept.boxes, &kept.picking };
	const char* said [ PREVIEWING_MARKS ] [ 2 ] = {
		{ "the safe area is hidden", "the safe area is shown" },
		{ "the widgets' boxes are hidden", "the widgets' boxes are outlined" },
		{ "clicks in the Interface view use widgets", "clicks in the Interface view pick widgets" }
	};

	for ( int32_t i = 0; i < PREVIEWING_MARKS; i++ ) {

		if ( !stock::equal ( given.get ( "what" ), names [ i ] ) )
			continue;

		*marks [ i ] = shown && shown [ 0 ] ? stock::equal ( shown, "on" ) : !*marks [ i ];
		out.message = stock::text ( said [ i ] [ *marks [ i ] ? 1 : 0 ] );

	}

	return true;

}

bool workshop::previewing_pick ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	const gui::stage* on = previewing_shown ( at );
	int32_t found = on ? previewing_find ( *on, path ) : PREVIEWING_NONE;

	if ( on && !path.empty ( ) && found < 0 ) {

		out.message = stock::writer ( ).add ( "the game's interface has no widget " ).add ( path ).add ( "; interface_tree lists them" ).take ( );

		return false;

	}

	if ( at.previewing )
		at.previewing->picked = path;

	if ( path.empty ( ) ) {

		out.message = stock::text ( "no widget is picked" );

		return true;

	}

	if ( !on ) {

		out.message = stock::writer ( ).add ( "the widget " ).add ( path ).add ( " is picked once the game's interface is drawn" ).take ( );

		return true;

	}

	const gui::node& one = on->ui.nodes [ on->traces [ found ].node ];
	stock::writer said;

	previewing_write ( *on, found, said );
	previewing_pair ( one.padding, ", gap ", one.gap, said.add ( ", padding " ) );
	said.add ( ", text " ).number ( static_cast < int64_t > ( one.text_size ) );
	out.message = said.take ( );

	return true;

}

bool workshop::previewing_tree ( action_context& at, const action_values&, action_result& out ) {

	const gui::stage* on = previewing_shown ( at );

	if ( !on ) {

		out.message = stock::text ( "the game's interface has not been drawn yet; play_picture draws a frame of it" );

		return false;

	}

	stock::writer said;

	said.number ( on->traces.count ( ) ).add ( on->traces.count ( ) == 1 ? " widget on a screen of " : " widgets on a screen of " );
	previewing_pair ( on->ui.width, " by ", on->ui.height, said );

	for ( int32_t i = 0; i < on->traces.count ( ); i++ ) {

		said.letter ( '\n' ).repeat ( ' ', on->traces [ i ].depth * 2 );
		previewing_write ( *on, i, said );

	}

	out.message = said.take ( );

	return true;

}

bool workshop::previewing_audit ( action_context& at, const action_values&, action_result& out ) {

	const gui::stage* on = previewing_shown ( at );

	if ( !on ) {

		out.message = stock::text ( "the game's interface has not been drawn yet; play_picture draws a frame of it" );

		return false;

	}

	stock::list < gui::audit_note > notes;
	stock::writer said;

	gui::audit_run ( on->ui, notes );
	said.number ( notes.count ( ) ).add ( notes.count ( ) == 1 ? " problem at " : " problems at " );
	previewing_pair ( on->ui.width, " by ", on->ui.height, said );

	for ( const gui::audit_note& note : notes ) {

		said.letter ( '\n' );
		gui::audit_write ( on->ui, note, said );

	}

	out.message = said.take ( );

	return true;

}