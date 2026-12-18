#include "look/look.h"

void ember::look_paint ( lathe::query < const body&, const spark& > sparks, lathe::query < const body&, const drifter& > drifters, lathe::query < const body&, const mote& > motes, lathe::query < const body&, const player& > players, const arena_state& state, const pilot_state& pilot, const lathe::view& seen, lathe::draw out ) {

	if ( !state.started )
		return;

	look_place place = look_fit ( seen );
	float blend = seen.blend;
	const float affine [ 6 ] = { place.scale, 0.0f, 0.0f, place.scale, place.left, place.top };
	const float tones [ 4 ] [ 3 ] = { { 1.0f, 0.85f, 0.4f }, { 1.0f, 0.5f, 0.2f }, { 0.5f, 0.7f, 1.0f }, { 1.0f, 0.65f, 0.3f } };

	auto at = [ blend ] ( const body& one, float& x, float& y ) {

		x = one.last_x + ( one.x - one.last_x ) * blend;
		y = one.last_y + ( one.y - one.last_y ) * blend;

	};

	out.push ( affine );
	look_floor ( out );

	for ( auto [ where, glint ] : sparks ) {

		float x = 0.0f;
		float y = 0.0f;
		float age = static_cast < float > ( glint.age ) + blend;
		float appear = lathe::min ( 1.0f, age / 20.0f );
		float pulse = 1.0f + 0.15f * lathe::sin ( age * 0.2f );
		const float glow_in [ 4 ] = { 1.0f, 0.72f, 0.28f, 0.38f * appear };
		const float glow_out [ 4 ] = { 1.0f, 0.6f, 0.2f, 0.0f };
		const float core [ 4 ] = { 1.0f, 0.88f, 0.5f, appear };

		at ( where, x, y );
		y += 3.0f * lathe::sin ( age * 0.09f );
		out.glow ( x, y, 30.0f * appear * pulse, glow_in, glow_out );
		out.circle ( x, y, 6.0f * appear * pulse, core );

	}

	for ( auto [ where, cold ] : drifters ) {

		float x = 0.0f;
		float y = 0.0f;
		float r = cold.radius;
		float awake = lathe::min ( 1.0f, static_cast < float > ( cold.age ) / EMBER_WAKE_TICKS );
		bool harmless = cold.age < EMBER_WAKE_TICKS;
		const float halo_in [ 4 ] = { 0.35f, 0.5f, 1.0f, 0.12f * awake };
		const float halo_out [ 4 ] = { 0.35f, 0.5f, 1.0f, 0.0f };
		const float fill [ 4 ] = { 0.3f, 0.45f, 0.9f, 0.16f * awake };
		const float ring [ 4 ] = { 0.48f, 0.64f, 1.0f, harmless ? 0.35f * awake : 1.0f };

		at ( where, x, y );
		out.glow ( x, y, r * 1.9f, halo_in, halo_out );
		out.circle ( x, y, r, fill );
		out.frame ( x - r, y - r, r * 2.0f, r * 2.0f, r, harmless ? 1.5f : 2.5f, ring );

	}

	for ( auto [ where, dot ] : motes ) {

		float x = 0.0f;
		float y = 0.0f;
		float left = static_cast < float > ( dot.life ) / static_cast < float > ( lathe::max ( 1, dot.span ) );
		const float* tone = tones [ dot.tone & 3 ];
		const float color [ 4 ] = { tone [ 0 ], tone [ 1 ], tone [ 2 ], left };

		at ( where, x, y );
		out.circle ( x, y, 1.5f + 2.5f * left, color );

	}

	if ( !state.over ) {

		for ( auto [ where, who ] : players ) {

			float x = 0.0f;
			float y = 0.0f;
			float shown = state.guard > 0 && ( state.guard / 5 ) % 2 == 0 ? 0.35f : 1.0f;
			float warmth = state.heat / EMBER_HEAT_MOST;
			float reach = 30.0f + 40.0f * warmth + ( state.dash_left > 0 ? 16.0f : 0.0f );
			const float glow_in [ 4 ] = { 1.0f, 0.5f, 0.18f, 0.55f * shown };
			const float glow_out [ 4 ] = { 1.0f, 0.3f, 0.1f, 0.0f };
			const float outside [ 4 ] = { 1.0f, 0.78f, 0.5f, shown };
			const float core [ 4 ] = { 1.0f, 0.98f, 0.92f, shown };

			at ( where, x, y );
			out.glow ( x, y, reach, glow_in, glow_out );
			out.circle ( x, y, EMBER_PLAYER_RADIUS, outside );
			out.circle ( x, y, EMBER_PLAYER_RADIUS * 0.5f, core );

		}

	}

	out.pop ( );
	look_hud ( state, pilot, place, out );

	if ( state.over && state.tick - state.over_tick >= EMBER_OVER_WAIT )
		look_over ( state, place, out );

}

ember::look_place ember::look_fit ( const lathe::view& seen ) {

	look_place place;

	place.width = static_cast < float > ( seen.width );
	place.height = static_cast < float > ( seen.height );
	place.scale = lathe::max ( 0.05f, lathe::min ( place.width / EMBER_WIDTH, place.height / EMBER_HEIGHT ) );
	place.left = look_round ( ( place.width - EMBER_WIDTH * place.scale ) * 0.5f );
	place.top = look_round ( ( place.height - EMBER_HEIGHT * place.scale ) * 0.5f );
	place.text = look_text_size ( place, 16.0f );

	return place;

}

float ember::look_round ( float value ) {

	return static_cast < float > ( static_cast < int32_t > ( value < 0.0f ? value - 0.5f : value + 0.5f ) );

}

float ember::look_text_size ( const look_place& place, float wanted ) {

	return 8.0f * lathe::max ( 1.0f, look_round ( wanted * place.scale / 8.0f ) );

}

void ember::look_floor ( lathe::draw& out ) {

	const float floor_middle [ 4 ] = { 0.082f, 0.078f, 0.086f, 1.0f };
	const float floor_edge [ 4 ] = { 0.043f, 0.048f, 0.063f, 1.0f };
	const float grid [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.028f };
	const float rim [ 4 ] = { 0.2f, 0.22f, 0.27f, 1.0f };
	lathe::shape floor;

	floor.center [ 0 ] = EMBER_WIDTH * 0.5f;
	floor.center [ 1 ] = EMBER_HEIGHT * 0.5f;
	floor.size [ 0 ] = EMBER_WIDTH;
	floor.size [ 1 ] = EMBER_HEIGHT;
	floor.radius = 6.0f;
	floor.fill = lathe::shape_fill::RADIAL;
	floor.gradient [ 2 ] = 760.0f;

	for ( int32_t c = 0; c < 4; c++ ) {

		floor.color [ c ] = floor_middle [ c ];
		floor.second [ c ] = floor_edge [ c ];

	}

	out.shape ( floor );

	for ( float x = 80.0f; x < EMBER_WIDTH; x += 80.0f )
		out.line ( x, 0.0f, x, EMBER_HEIGHT, 1.0f, grid );

	for ( float y = 80.0f; y < EMBER_HEIGHT; y += 80.0f )
		out.line ( 0.0f, y, EMBER_WIDTH, y, 1.0f, grid );

	out.frame ( 0.0f, 0.0f, EMBER_WIDTH, EMBER_HEIGHT, 6.0f, 2.0f, rim );

}

void ember::look_hud ( const arena_state& state, const pilot_state& pilot, const look_place& place, lathe::draw& out ) {

	const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	const float amber [ 4 ] = { 1.0f, 0.74f, 0.3f, 1.0f };
	const float track [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.08f };
	const float deep [ 4 ] = { 0.95f, 0.3f, 0.12f, 1.0f };
	const float warning [ 4 ] = { 1.0f, 0.2f, 0.2f, 1.0f };
	float margin = look_round ( 20.0f * place.scale );
	float x = place.left + margin;
	float y = place.top + margin;
	float size = place.text;
	float bar_width = look_round ( 280.0f * place.scale );
	float bar_height = look_round ( 10.0f * place.scale );
	float filled = look_round ( bar_width * state.heat / EMBER_HEAT_MOST );
	bool low = state.heat < 25.0f && ( state.tick / 15 ) % 2 == 0;
	float bar_y = y + size * 1.25f;
	float right = place.left + EMBER_WIDTH * place.scale - margin;
	char line [ LOOK_WORDS ] = { };

	out.text ( "HEAT", size, x, y, lathe::align::LEFT, dim );
	out.rectangle ( x, bar_y, bar_width, bar_height, track, bar_height * 0.5f );

	if ( filled > 0.0f ) {

		lathe::shape fill;

		fill.center [ 0 ] = x + filled * 0.5f;
		fill.center [ 1 ] = bar_y + bar_height * 0.5f;
		fill.size [ 0 ] = filled;
		fill.size [ 1 ] = bar_height;
		fill.radius = bar_height * 0.5f;
		fill.fill = lathe::shape_fill::LINEAR;
		fill.gradient [ 0 ] = -filled * 0.5f;
		fill.gradient [ 2 ] = filled * 0.5f;

		for ( int32_t c = 0; c < 4; c++ ) {

			fill.color [ c ] = low ? warning [ c ] : deep [ c ];
			fill.second [ c ] = low ? warning [ c ] : amber [ c ];

		}

		out.shape ( fill );

	}

	out.text ( "DASH", size, x + bar_width + margin, bar_y + bar_height * 0.5f - size * 0.5f, lathe::align::LEFT, state.dash_wait == 0 ? amber : dim );
	look_join ( line, "SCORE ", state.score );
	out.text ( line, size, right, y, lathe::align::RIGHT, pale );
	look_join ( line, "LEVEL ", state.level );
	out.text ( line, size, right, y + size * 1.25f, lathe::align::RIGHT, dim );

	if ( state.combo > 1 ) {

		look_join ( line, "x", state.combo );
		out.text ( line, size, right, y + size * 2.5f, lathe::align::RIGHT, amber );

	}

	if ( pilot.on )
		out.text ( "AUTOPILOT", size, x, place.top + EMBER_HEIGHT * place.scale - margin - size, lathe::align::LEFT, dim );

}

void ember::look_over ( const arena_state& state, const look_place& place, lathe::draw& out ) {

	const float shade [ 4 ] = { 0.02f, 0.022f, 0.03f, 0.55f };
	const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	const float amber [ 4 ] = { 1.0f, 0.74f, 0.3f, 1.0f };
	float s = place.scale;
	float x = place.width * 0.5f;
	float middle = place.top + EMBER_HEIGHT * 0.5f * s;
	bool new_best = state.score >= state.best && state.score > 0;
	char line [ LOOK_WORDS ] = { };

	out.rectangle ( 0.0f, 0.0f, place.width, place.height, shade );
	out.text ( "THE EMBER WENT OUT", look_text_size ( place, 48.0f ), x, middle - 150.0f * s, lathe::align::CENTER, amber );
	look_join ( line, "SCORE ", state.score );
	out.text ( line, look_text_size ( place, 32.0f ), x, middle - 60.0f * s, lathe::align::CENTER, pale );

	if ( new_best )
		out.text ( "NEW BEST", place.text, x, middle - 10.0f * s, lathe::align::CENTER, amber );
	else {

		look_join ( line, "BEST ", state.best );
		out.text ( line, place.text, x, middle - 10.0f * s, lathe::align::CENTER, dim );

	}

	look_join ( line, "Level ", state.level );
	out.text ( line, place.text, x, middle + 30.0f * s, lathe::align::CENTER, dim );
	out.text ( "Enter or A to play again", place.text, x, middle + 110.0f * s, lathe::align::CENTER, pale );

}

void ember::look_join ( char* into, const char* head, int32_t value ) {

	int32_t at = 0;
	char digits [ 12 ] = { };
	int32_t count = 0;
	uint32_t left = value < 0 ? static_cast < uint32_t > ( -static_cast < int64_t > ( value ) ) : static_cast < uint32_t > ( value );

	while ( head [ at ] && at < LOOK_WORDS - 14 ) {

		into [ at ] = head [ at ];
		at++;

	}

	if ( value < 0 )
		into [ at++ ] = '-';

	do {

		digits [ count++ ] = static_cast < char > ( '0' + left % 10u );
		left /= 10u;

	} while ( left > 0u );

	while ( count > 0 )
		into [ at++ ] = digits [ --count ];

	into [ at ] = '\0';

}