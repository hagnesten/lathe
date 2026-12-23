#include "play/prelude/prelude.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void play::prelude_start ( prelude_state& state, const stock::text& root, const stock::list < content::intro_film >& films ) {

	prelude_stop ( state );
	state.films = films;
	state.which = -1;
	state.pressing = true;
	state.problem = stock::text ( );
	state.screen.root = root;
	prelude_next ( state );

}

bool play::prelude_running ( const prelude_state& state ) {

	return state.which < state.films.count ( );

}

bool play::prelude_held ( const input::device_state& held ) {

	for ( bool one : held.keys )
		if ( one )
			return true;

	for ( bool one : held.mouse )
		if ( one )
			return true;

	for ( int32_t i = 0; i < DEVICES_PADS; i++ )
		if ( held.connected [ i ] && held.pads [ i ].buttons )
			return true;

	return false;

}

bool play::prelude_pressed ( prelude_state& state, const input::device_frame& now ) {

	bool held = prelude_held ( now );
	bool fresh = held;

	for ( int32_t i = 0; i < now.changes.count && !fresh; i++ ) {

		const input::device_change& one = now.changes.changes [ i ];
		bool button = one.kind == input::change_kind::KEY || one.kind == input::change_kind::MOUSE || one.kind == input::change_kind::PAD_BUTTON;

		fresh = button && one.down && one.time >= now.changes.window_start && one.time < now.changes.window_start + now.changes.window_length;

	}

	fresh = fresh && !state.pressing;
	state.pressing = held;

	return fresh;

}

void play::prelude_step ( prelude_state& state, double seconds, const input::device_frame& now ) {

	bool fresh = prelude_pressed ( state, now );

	if ( !prelude_running ( state ) )
		return;

	if ( state.shown )
		screening_step ( state.now, stock::clamp ( seconds, 0.0, PRELUDE_STEP_MOST ), state.now.length );

	if ( state.now.ended || ( fresh && !state.films [ state.which ].held ) )
		prelude_next ( state );

}

void play::prelude_next ( prelude_state& state ) {

	state.now = lathe::film ( );
	state.shown = false;

	while ( ++state.which < state.films.count ( ) ) {

		const screening_file& file = screening_look ( state.screen, state.films [ state.which ].path );

		state.now.length = file.length;

		if ( file.fine && file.length > 0.0 )
			return;

		state.problem = state.screen.problem;

	}

}

void play::prelude_draw ( prelude_state& state, graphics::canvas& paint, float x, float y, float width, float height ) {

	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	graphics::canvas_rectangle ( paint, x, y, width, height, black );

	if ( !prelude_running ( state ) )
		return;

	const stock::text& path = state.films [ state.which ].path;
	stock::text key = screening_key ( paint, path );
	lathe::film seen = state.now;

	seen.time = state.shown ? stock::min ( seen.time + state.past, seen.length ) : 0.0;

	screening_show_begin ( state.screen, paint );
	screening_show_one ( state.screen, path, path, seen, paint );
	screening_show_end ( state.screen, paint );
	state.shown = graphics::canvas_picture ( paint, key, x, y, width, height ) || state.shown;

}

void play::prelude_hear ( prelude_state& state, hearing_state& hearing ) {

	screening_hear_begin ( state.screen );

	if ( prelude_running ( state ) && state.shown && hearing.mixer.started ( ) && screening_look ( state.screen, state.films [ state.which ].path ).channels > 0 )
		screening_hear_as ( state.screen, hearing, static_cast < uint64_t > ( state.which ) + 1, state.now, state.films [ state.which ].path, hearing_way { .gain = 1.0f }, 1.0f, 0 );

	screening_hear_end ( state.screen, hearing );

	if ( prelude_running ( state ) || !state.screen.sounds.tracks.empty ( ) )
		return;

	prelude_stop ( state );

}

void play::prelude_stop ( prelude_state& state ) {

	state.films.clear ( );
	state.which = 0;
	state.now = lathe::film ( );
	state.shown = false;
	screening_stop ( state.screen );

}