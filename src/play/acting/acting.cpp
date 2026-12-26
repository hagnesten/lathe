#include "play/acting/acting.h"
#include "fonts/builtin/pixel/pixel.h"
#include "gui/game/narrating/narrating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/slider/slider.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool play::acting_open ( acting_hand& hand ) {

	if ( hand.open )
		return true;

	if ( !hand.play || !hand.play->playing || !hand.play->in ) {

		hand.problem = stock::text ( "nothing is playing" );

		return false;

	}

	if ( !fonts::pixel_font_open ( hand.font_bytes, hand.font ) ) {

		hand.problem = stock::text ( "the pixel font could not be built" );

		return false;

	}

	hand.screen.font = &hand.font;
	hand.screen.stage = &hand.play->stage;
	hand.play->stage.traced = true;
	hand.open = true;
	acting_leave ( hand );
	acting_show ( hand );
	acting_show ( hand );

	return true;

}

void play::acting_show ( acting_hand& hand ) {

	play_state& state = *hand.play;

	if ( hand.view )
		hand.view ( hand.given, true );

	play_show ( *state.in, state.plan, state.host, hand.screen, 0.0f, 0.0f, hand.width, hand.height, play_shown_time ( state ), hand.view ? nullptr : &state.smooth );

	if ( hand.view )
		hand.view ( hand.given, false );

}

bool play::acting_beat ( acting_hand& hand ) {

	if ( !hand.tick ( hand.given ) )
		return false;

	acting_show ( hand );

	return true;

}

void play::acting_leave ( acting_hand& hand ) {

	hand.play->stage.pointer = gui::pointer_state ( );
	hand.play->stage.keys = gui::keyboard_state ( );

}

void play::acting_gather ( const gui::stage& on, stock::list < acting_widget >& out ) {

	out.clear ( );

	for ( const gui::stage_trace& from : on.traces ) {

		if ( from.node < 0 || from.node >= on.ui.nodes.count ( ) )
			continue;

		gui::narrated told;
		acting_widget& made = out.emplace ( );
		const gui::node& one = on.ui.nodes [ from.node ];

		gui::narrating_role ( from.kind, told.role );
		gui::narrating_fill ( on, from, told );
		made.id = told.id;
		made.node = from.node;
		made.kind = from.kind;
		made.path = from.path;
		made.words = told.name;
		made.value = told.value;
		made.amount = told.amount;
		made.on = told.on;
		made.enabled = !told.disabled;
		made.focused = told.focused;
		made.usable = acting_uses ( from.kind );
		made.live = one.steerable || from.kind == lathe::ui_kind::THUMB_BUTTON;
		made.x = told.x;
		made.y = told.y;
		made.width = told.width;
		made.height = told.height;

	}

}

bool play::acting_names ( const acting_widget& one, const stock::text& name, int32_t how ) {

	int32_t past = one.path.size ( ) - name.size ( );

	if ( how == 0 )
		return one.path == name;

	if ( how == 1 )
		return past > 0 && one.path [ past - 1 ] == '/' && one.path.ends ( name.get ( ) );

	return how == 2 ? one.words == name : stock::contains_folded ( one.words.get ( ), name.get ( ) );

}

void play::acting_find ( const gui::stage& on, const stock::text& name, lathe::ui_kind kind, stock::list < acting_widget >& out ) {

	stock::list < acting_widget > every;

	acting_gather ( on, every );
	out.clear ( );

	for ( int32_t how = 0; how < ACTING_WAYS && out.empty ( ); how++ )
		for ( const acting_widget& one : every )
			if ( ( kind == lathe::ui_kind::END || one.kind == kind ) && ( name.empty ( ) || acting_names ( one, name, how ) ) )
				out.push ( one );

}

bool play::acting_take ( acting_hand& hand, const stock::text& name, lathe::ui_kind kind, acting_widget& out ) {

	stock::list < acting_widget > found;
	stock::list < acting_widget > usable;
	stock::writer said;

	if ( !acting_open ( hand ) )
		return false;

	acting_show ( hand );
	acting_find ( hand.play->stage, name, kind, found );

	for ( const acting_widget& one : found )
		if ( one.usable )
			usable.push ( one );

	if ( usable.count ( ) == 1 && usable [ 0 ].enabled && usable [ 0 ].live ) {

		out = usable [ 0 ];

		return acting_reach ( hand, out );

	}

	if ( usable.count ( ) == 1 ) {

		hand.problem = said.add ( usable [ 0 ].path ).add ( usable [ 0 ].enabled ? " lies under another screen" : " is turned off" ).take ( );

		return false;

	}

	bool several = !usable.empty ( );

	if ( several ) {

		said.add ( "several widgets are called " ).add ( name ).add ( ": " );

	} else {

		said.add ( found.empty ( ) ? "the screen shows no " : "nothing can be done with " );

		if ( found.empty ( ) && kind != lathe::ui_kind::END )
			said.add ( gui::stage_kind_class ( kind ) ).add ( " " );

		said.add ( name ).add ( "; it has " );
		acting_find ( hand.play->stage, stock::text ( ), lathe::ui_kind::END, found );

		for ( const acting_widget& one : found )
			if ( one.usable && one.live )
				usable.push ( one );

	}

	for ( int32_t i = 0; i < usable.count ( ) && i < ACTING_NAMES_MOST; i++ )
		said.add ( i > 0 ? ", " : "" ).add ( usable [ i ].path );

	if ( usable.count ( ) > ACTING_NAMES_MOST )
		said.add ( " and " ).number ( usable.count ( ) - ACTING_NAMES_MOST ).add ( " more" );
	else if ( usable.empty ( ) )
		said.add ( "nothing to press" );

	hand.problem = said.take ( );

	return false;

}

bool play::acting_sees ( const gui::node& one ) {

	float x = one.x + one.width * 0.5f;
	float y = one.y + one.height * 0.5f;

	return one.width > 0.0f && one.height > 0.0f && x >= one.clip_x && y >= one.clip_y && x < one.clip_right && y < one.clip_bottom;

}

bool play::acting_reach ( acting_hand& hand, acting_widget& one ) {

	gui::stage& on = hand.play->stage;
	float before = -1.0f;

	for ( int32_t i = 0; i < ACTING_SCROLLS_MOST && !acting_sees ( on.ui.nodes [ one.node ] ); i++ ) {

		int32_t holder = on.ui.nodes [ one.node ].parent;

		while ( holder != NODES_NONE && ( !on.ui.nodes [ holder ].scrolls || gui::scroller_hidden ( on.ui.nodes [ holder ] ) <= 0.0f ) )
			holder = on.ui.nodes [ holder ].parent;

		if ( holder == NODES_NONE )
			break;

		const gui::node& list = on.ui.nodes [ holder ];

		if ( i > 0 && list.scroll == before )
			break;

		before = list.scroll;
		on.pointer.inside = true;
		on.pointer.x = ( stock::max ( list.x, list.clip_x ) + stock::min ( list.x + list.width, list.clip_right ) ) * 0.5f;
		on.pointer.y = ( stock::max ( list.y, list.clip_y ) + stock::min ( list.y + list.height, list.clip_bottom ) ) * 0.5f;
		on.pointer.wheel = one.y + one.height * 0.5f < list.y + list.height * 0.5f ? 1.0f : -1.0f;

		if ( !acting_beat ( hand ) || !acting_again ( hand, one ) )
			return false;

	}

	const gui::node& seen = on.ui.nodes [ one.node ];
	float x = seen.x + seen.width * 0.5f;
	float y = seen.y + seen.height * 0.5f;

	if ( acting_sees ( seen ) && x >= 0.0f && y >= 0.0f && x < hand.width && y < hand.height )
		return true;

	acting_leave ( hand );
	hand.problem = stock::writer ( ).add ( one.path ).add ( " is outside the screen or its list" ).take ( );

	return false;

}

bool play::acting_again ( acting_hand& hand, acting_widget& one ) {

	stock::list < acting_widget > every;

	acting_gather ( hand.play->stage, every );

	for ( const acting_widget& other : every ) {

		if ( other.id != one.id )
			continue;

		one = other;

		return true;

	}

	acting_leave ( hand );
	hand.problem = stock::writer ( ).add ( one.path ).add ( " went away" ).take ( );

	return false;

}

bool play::acting_down ( acting_hand& hand, float x, float y ) {

	gui::pointer_state& pointer = hand.play->stage.pointer;

	pointer.inside = true;
	pointer.x = x;
	pointer.y = y;
	pointer.down = false;

	if ( !acting_beat ( hand ) )
		return false;

	pointer.down = true;

	return acting_beat ( hand );

}

bool play::acting_up ( acting_hand& hand ) {

	hand.play->stage.pointer.down = false;

	bool fine = acting_beat ( hand );

	acting_leave ( hand );

	return fine && acting_beat ( hand );

}

bool play::acting_click ( acting_hand& hand, const stock::text& name, lathe::ui_kind kind ) {

	acting_widget one;
	gui::stage& on = hand.play->stage;

	if ( !acting_take ( hand, name, kind, one ) )
		return false;

	if ( one.kind == lathe::ui_kind::THUMB_BUTTON ) {

		on.grips.push ( { one.id, 0.0f, 0.0f } );

		bool held = acting_beat ( hand );

		on.grips.clear ( );

		return held && acting_beat ( hand );

	}

	if ( !acting_down ( hand, one.x + one.width * 0.5f, one.y + one.height * 0.5f ) )
		return false;

	bool taken = on.ui.active == one.id || on.ui.focus == one.id;

	if ( !acting_up ( hand ) )
		return false;

	if ( !taken )
		hand.problem = stock::writer ( ).add ( one.path ).add ( " does not get the click; something covers it" ).take ( );

	return taken;

}

bool play::acting_slide ( acting_hand& hand, const stock::text& name, float share ) {

	acting_widget one;

	if ( !acting_take ( hand, name, lathe::ui_kind::SLIDER, one ) )
		return false;

	float across = SLIDER_THUMB * 0.5f + stock::saturate ( share ) * ( one.width - SLIDER_THUMB );

	return acting_down ( hand, one.x + across, one.y + one.height * 0.5f ) && acting_up ( hand );

}

bool play::acting_write ( acting_hand& hand, const stock::text& name, const stock::text& words ) {

	acting_widget one;
	gui::keyboard_state& keys = hand.play->stage.keys;

	if ( !acting_take ( hand, name, lathe::ui_kind::FIELD, one ) || !acting_click ( hand, one.path, lathe::ui_kind::FIELD ) )
		return false;

	keys.chord = stock::text ( "Ctrl+A" );

	if ( !acting_beat ( hand ) )
		return false;

	keys.typed = words;
	keys.backspace = words.empty ( );

	if ( !acting_beat ( hand ) )
		return false;

	keys.enter = true;

	return acting_beat ( hand ) && acting_beat ( hand );

}

bool play::acting_drag ( acting_hand& hand, const stock::text& name, const stock::text& onto, float across, float down ) {

	acting_widget one;
	gui::pointer_state& pointer = hand.play->stage.pointer;

	if ( !acting_take ( hand, name, lathe::ui_kind::END, one ) )
		return false;

	float from [ 2 ] = { one.x + one.width * 0.5f, one.y + one.height * 0.5f };
	float to [ 2 ] = { from [ 0 ] + across, from [ 1 ] + down };

	if ( !onto.empty ( ) ) {

		stock::list < acting_widget > found;

		acting_find ( hand.play->stage, onto, lathe::ui_kind::END, found );

		if ( found.count ( ) != 1 ) {

			hand.problem = stock::writer ( ).add ( found.empty ( ) ? "the screen shows no " : "several widgets are called " ).add ( onto ).take ( );

			return false;

		}

		to [ 0 ] = found [ 0 ].x + found [ 0 ].width * 0.5f;
		to [ 1 ] = found [ 0 ].y + found [ 0 ].height * 0.5f;

	}

	if ( !acting_down ( hand, from [ 0 ], from [ 1 ] ) )
		return false;

	for ( int32_t i = 1; i <= 4; i++ ) {

		float share = static_cast < float > ( i ) * 0.25f;

		pointer.x = from [ 0 ] + ( to [ 0 ] - from [ 0 ] ) * share;
		pointer.y = from [ 1 ] + ( to [ 1 ] - from [ 1 ] ) * share;

		if ( !acting_beat ( hand ) )
			return false;

	}

	return acting_up ( hand );

}

bool play::acting_steer ( acting_hand& hand, const gui::stage_steer& way ) {

	if ( !acting_open ( hand ) )
		return false;

	hand.play->stage.steer = way;

	return acting_beat ( hand ) && acting_beat ( hand );

}

bool play::acting_uses ( lathe::ui_kind kind ) {

	switch ( kind ) {

		case lathe::ui_kind::BUTTON:
		case lathe::ui_kind::CHECK:
		case lathe::ui_kind::SLIDER:
		case lathe::ui_kind::FIELD:
		case lathe::ui_kind::CONTROL:
		case lathe::ui_kind::THUMB_BUTTON:
			return true;

		default:
			return false;

	}

}

bool play::acting_kind ( const stock::text& word, lathe::ui_kind& out ) {

	out = lathe::ui_kind::END;

	for ( int32_t i = static_cast < int32_t > ( lathe::ui_kind::PANEL ); !word.empty ( ) && i <= static_cast < int32_t > ( lathe::ui_kind::THUMB_BUTTON ); i++ ) {

		const char* name = gui::stage_kind_class ( static_cast < lathe::ui_kind > ( i ) );

		if ( !name || !( word == name ) )
			continue;

		out = static_cast < lathe::ui_kind > ( i );

		return true;

	}

	return word.empty ( );

}