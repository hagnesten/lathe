#include "ship/prompting/prompting.h"
#include "code/live/screen/screen.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool ship::prompting_key ( const stock::text& name ) {

	return input::devices_key_named ( name.get ( ) ) != os::key::NONE;

}

void ship::prompting_start ( prompting_state& state, const stock::text& key ) {

	state = prompting_state ( );
	state.opener = key.empty ( ) ? os::key::NONE : input::devices_key_named ( key.get ( ) );

}

bool ship::prompting_event ( prompting_state& state, play::play_state& game, bool shared, const os::event& got ) {

	if ( state.opener == os::key::NONE )
		return false;

	if ( got.kind == os::event_kind::KEY_DOWN && got.pressed == state.opener ) {

		if ( !got.repeat ) {

			state.open = !state.open;
			state.opening = true;
			prompting_write ( state, stock::text ( ) );

		}

		return true;

	}

	if ( got.kind == os::event_kind::TEXT && state.opening )
		return true;

	if ( got.kind == os::event_kind::KEY_DOWN || got.kind == os::event_kind::KEY_UP )
		state.opening = false;

	if ( !state.open )
		return false;

	if ( got.kind == os::event_kind::TEXT ) {

		prompting_insert ( state, os::event_text ( got ) );

		return true;

	}

	if ( got.kind != os::event_kind::KEY_DOWN )
		return false;

	if ( got.pressed == os::key::F11 || ( got.modifiers & WINDOW_MODIFIER_ALT ) != 0u )
		return true;

	prompting_press ( state, game, shared, got.pressed );

	return true;

}

void ship::prompting_press ( prompting_state& state, play::play_state& game, bool shared, os::key pressed ) {

	int32_t before = prompting_step ( state.line, state.caret, -1 );
	int32_t after = prompting_step ( state.line, state.caret, 1 );

	if ( pressed == os::key::ESCAPE ) {

		state.open = false;

	} else if ( pressed == os::key::ENTER || pressed == os::key::NUMPAD_ENTER ) {

		prompting_enter ( state, game, shared );

	} else if ( pressed == os::key::LEFT ) {

		state.caret = before;

	} else if ( pressed == os::key::RIGHT ) {

		state.caret = after;

	} else if ( pressed == os::key::HOME ) {

		state.caret = 0;

	} else if ( pressed == os::key::END ) {

		state.caret = state.line.size ( );

	} else if ( pressed == os::key::BACKSPACE || pressed == os::key::DELETE ) {

		int32_t from = pressed == os::key::BACKSPACE ? before : state.caret;
		int32_t to = pressed == os::key::BACKSPACE ? state.caret : after;

		state.line = stock::writer ( ).add ( state.line.part ( 0, from ) ).add ( state.line.part ( to, state.line.size ( ) - to ) ).take ( );
		state.caret = from;

	} else if ( pressed == os::key::UP || pressed == os::key::DOWN ) {

		int32_t back = stock::clamp ( state.back + ( pressed == os::key::UP ? 1 : -1 ), 0, state.past.count ( ) );

		prompting_write ( state, back > 0 ? state.past [ state.past.count ( ) - back ] : stock::text ( ) );
		state.back = back;

	} else if ( pressed == os::key::TAB && game.in && !shared ) {

		stock::list < play::typing_entry > found;

		play::typing_offers ( game, prompting_word ( state ), found );

		if ( !found.empty ( ) && state.line.find ( " " ) < 0 )
			prompting_write ( state, stock::writer ( ).add ( found [ 0 ].name ).letter ( ' ' ).take ( ) );

	}

}

void ship::prompting_write ( prompting_state& state, const stock::text& words ) {

	state.line = words;
	state.caret = words.size ( );
	state.back = 0;

}

void ship::prompting_insert ( prompting_state& state, const char* words ) {

	stock::writer kept;

	for ( int32_t i = 0; words && words [ i ]; i++ )
		if ( static_cast < uint8_t > ( words [ i ] ) >= 32 && words [ i ] != 127 )
			kept.letter ( words [ i ] );

	int32_t size = kept.size ( );

	if ( size == 0 || state.line.size ( ) + size > TYPING_LINE_MOST )
		return;

	state.line = stock::writer ( ).add ( state.line.part ( 0, state.caret ) ).add ( kept.take ( ) ).add ( state.line.part ( state.caret, state.line.size ( ) - state.caret ) ).take ( );
	state.caret += size;

}

void ship::prompting_enter ( prompting_state& state, play::play_state& game, bool shared ) {

	stock::text line = state.line;
	play::typing_answer answer;

	prompting_write ( state, stock::text ( ) );

	if ( line.empty ( ) )
		return;

	if ( state.past.empty ( ) || state.past.back ( ) != line )
		state.past.push ( line );

	if ( state.past.count ( ) > PROMPTING_KEPT )
		state.past.remove ( 0 );

	prompting_say ( state, line, true, false );

	if ( play::typing_sketches ( game, line, answer ) )
		prompting_say ( state, answer.words, false, !answer.fine );

	if ( !answer.words.empty ( ) )
		return;

	if ( shared )
		answer.words = stock::text ( "with several players the server keeps the game, so nothing can be typed into it here" );
	else
		play::typing_run ( game, line, answer );

	prompting_say ( state, answer.words, false, !answer.fine );

}

void ship::prompting_say ( prompting_state& state, const stock::text& words, bool typed, bool wrong ) {

	prompting_line made;

	made.words = words;
	made.typed = typed;
	made.wrong = wrong;
	state.lines.push ( stock::move ( made ) );

	if ( state.lines.count ( ) > PROMPTING_KEPT )
		state.lines.remove ( 0 );

}

void ship::prompting_hear ( prompting_state& state, const play::telling_state& told ) {

	int32_t first = told.lines.count ( );

	if ( state.opener == os::key::NONE )
		return;

	while ( first > 0 && told.lines [ first - 1 ].serial > state.heard )
		first--;

	first = stock::max ( first, told.lines.count ( ) - PROMPTING_KEPT );

	for ( int32_t i = first; i < told.lines.count ( ); i++ )
		prompting_say ( state, told.lines [ i ].words, false, told.lines [ i ].level == lathe::report_level::FAULT );

	if ( !told.lines.empty ( ) )
		state.heard = told.lines.back ( ).serial;

}

void ship::prompting_hold ( const prompting_state& state, input::device_frame& held ) {

	for ( bool& one : held.keys )
		one = one && !state.open;

}

stock::text ship::prompting_word ( const prompting_state& state ) {

	int32_t space = state.line.find ( " " );

	return space < 0 ? state.line : state.line.part ( 0, space );

}

int32_t ship::prompting_step ( const stock::text& words, int32_t at, int32_t by ) {

	int32_t to = at + by;

	while ( to > 0 && to < words.size ( ) && ( static_cast < uint8_t > ( words [ to ] ) & 0xC0u ) == 0x80u )
		to += by;

	return stock::clamp ( to, 0, words.size ( ) );

}

void ship::prompting_draw ( const prompting_state& state, const play::play_state& game, const fonts::face& font, graphics::canvas& paint, float width, float height ) {

	const float back [ 4 ] = { 0.05f, 0.05f, 0.05f, 0.88f };
	const float field [ 4 ] = { 0.12f, 0.12f, 0.12f, 0.96f };
	const float dim [ 4 ] = { 0.65f, 0.65f, 0.65f, 1.0f };
	const float bright [ 4 ] = { 0.95f, 0.95f, 0.95f, 1.0f };
	const float wrong [ 4 ] = { 1.0f, 0.55f, 0.45f, 1.0f };
	stock::list < play::typing_entry > found;

	if ( !state.open )
		return;

	if ( game.in && !state.line.empty ( ) )
		play::typing_offers ( game, prompting_word ( state ), found );

	float scale = stock::max ( 1.0f, stock::floor ( height / PROMPTING_SCREEN_HEIGHT ) );
	float size = PROMPTING_TEXT * scale;
	float line = PROMPTING_LINE * scale;
	float inset = PROMPTING_PADDING * scale;
	float lift = stock::round ( ( line - size ) * 0.5f );
	int32_t shown = stock::min ( state.lines.count ( ), PROMPTING_SHOWN );
	int32_t offered = stock::min ( found.count ( ), PROMPTING_OFFERED );
	float field_top = inset + line * static_cast < float > ( PROMPTING_SHOWN );
	float bottom = field_top + line + inset + line * static_cast < float > ( offered );

	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, width, bottom, back );
	graphics::canvas_clip_push ( paint, 0.0f, 0.0f, width, bottom );

	for ( int32_t i = 0; i < shown; i++ ) {

		const prompting_line& one = state.lines [ state.lines.count ( ) - shown + i ];
		float y = inset + line * static_cast < float > ( PROMPTING_SHOWN - shown + i );

		prompting_words ( paint, font, size, one.words, inset, y + lift, one.wrong ? wrong : one.typed ? bright : dim );

	}

	float before = prompting_words ( paint, font, size, state.line.part ( 0, state.caret ), inset, field_top, nullptr );
	float slide = stock::max ( 0.0f, before - ( width - inset * 3.0f ) );

	graphics::canvas_rectangle ( paint, 0.0f, field_top, width, line, field );
	prompting_words ( paint, font, size, state.line, inset - slide, field_top + lift, bright );
	graphics::canvas_rectangle ( paint, stock::round ( inset - slide + before ), field_top + 3.0f * scale, PROMPTING_CARET * scale, line - 6.0f * scale, bright );

	for ( int32_t i = 0; i < offered; i++ ) {

		float y = field_top + line + inset * 0.5f + line * static_cast < float > ( i ) + lift;
		stock::writer words;

		words.add ( found [ i ].name );

		if ( !found [ i ].command )
			words.letter ( ' ' ).add ( found [ i ].value );

		float wide = prompting_words ( paint, font, size, words.take ( ), inset, y, i == 0 ? bright : dim );

		prompting_words ( paint, font, size, found [ i ].tip, inset + stock::max ( wide + inset * 2.0f, PROMPTING_TIP * scale ), y, dim );

	}

	graphics::canvas_clip_pop ( paint );

}

float ship::prompting_words ( graphics::canvas& paint, const fonts::face& font, float size, const stock::text& words, float x, float y, const float* color ) {

	fonts::text_layout layout;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( font, words.get ( ), words.size ( ), style, layout );

	if ( color )
		graphics::canvas_text ( paint, font, SCREEN_FACE, size, layout, stock::round ( x ), stock::round ( y ), color );

	return layout.width;

}