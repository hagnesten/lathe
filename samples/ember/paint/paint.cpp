#include "samples/ember/paint/paint.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

ember::paint_view ember::paint_fit ( int32_t width, int32_t height ) {

	paint_view view;

	view.width = width;
	view.height = height;
	view.scale = stock::max ( 0.05f, stock::min ( static_cast < float > ( width ) / ARENA_WIDTH, static_cast < float > ( height ) / ARENA_HEIGHT ) );
	view.left = stock::round ( ( static_cast < float > ( width ) - ARENA_WIDTH * view.scale ) * 0.5f );
	view.top = stock::round ( ( static_cast < float > ( height ) - ARENA_HEIGHT * view.scale ) * 0.5f );
	view.text = paint_text_size ( view, 16.0f );

	return view;

}

float ember::paint_text_size ( const paint_view& view, float wanted ) {

	return 8.0f * stock::max ( 1.0f, stock::round ( wanted * view.scale / 8.0f ) );

}

float ember::paint_words ( graphics::canvas& paint, const fonts::face& font, const char* words, float size, float x, float y, paint_align align, const float* color ) {

	fonts::text_layout layout;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( font, words, stock::length ( words ), style, layout );

	float start = align == paint_align::CENTER ? x - layout.width * 0.5f : align == paint_align::RIGHT ? x - layout.width : x;

	graphics::canvas_text ( paint, font, PAINT_FACE, size, layout, stock::round ( start ), stock::round ( y ), color );

	return layout.width;

}

void ember::paint_glow ( graphics::canvas& paint, float x, float y, float radius, const float* inner, const float* outer ) {

	graphics::shape glow = graphics::shape_circle ( x, y, radius, inner );

	glow.fill = graphics::shape_fill::RADIAL;
	glow.gradient [ 2 ] = radius;

	for ( int32_t c = 0; c < 4; c++ )
		glow.second [ c ] = outer [ c ];

	graphics::canvas_shape ( paint, glow );

}

void ember::paint_arena ( graphics::canvas& paint, const arena& state, float blend, const paint_view& view ) {

	const float floor_middle [ 4 ] = { 0.082f, 0.078f, 0.086f, 1.0f };
	const float floor_edge [ 4 ] = { 0.043f, 0.048f, 0.063f, 1.0f };
	const float grid [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.028f };
	const float rim [ 4 ] = { 0.2f, 0.22f, 0.27f, 1.0f };
	const float place [ 6 ] = { view.scale, 0.0f, 0.0f, view.scale, view.left, view.top };

	auto at = [ blend ] ( const arena_body& body, float& x, float& y ) {

		x = body.last_x + ( body.x - body.last_x ) * blend;
		y = body.last_y + ( body.y - body.last_y ) * blend;

	};

	graphics::canvas_transform_push ( paint, place );

	graphics::shape floor = graphics::shape_rectangle ( 0.0f, 0.0f, ARENA_WIDTH, ARENA_HEIGHT, floor_middle );

	floor.fill = graphics::shape_fill::RADIAL;
	floor.gradient [ 2 ] = 760.0f;

	for ( int32_t c = 0; c < 4; c++ )
		floor.second [ c ] = floor_edge [ c ];

	floor.radius = 6.0f;
	graphics::canvas_shape ( paint, floor );

	for ( float x = 80.0f; x < ARENA_WIDTH; x += 80.0f )
		graphics::canvas_line ( paint, x, 0.0f, x, ARENA_HEIGHT, 1.0f, grid );

	for ( float y = 80.0f; y < ARENA_HEIGHT; y += 80.0f )
		graphics::canvas_line ( paint, 0.0f, y, ARENA_WIDTH, y, 1.0f, grid );

	graphics::canvas_frame ( paint, 0.0f, 0.0f, ARENA_WIDTH, ARENA_HEIGHT, 6.0f, 2.0f, rim );

	for ( const arena_spark& spark : state.sparks ) {

		if ( !spark.live )
			continue;

		float x = 0.0f;
		float y = 0.0f;
		float age = static_cast < float > ( spark.age ) + blend;
		float appear = stock::min ( 1.0f, age / 20.0f );
		float pulse = 1.0f + 0.15f * stock::sin ( age * 0.2f );
		const float glow_in [ 4 ] = { 1.0f, 0.72f, 0.28f, 0.38f * appear };
		const float glow_out [ 4 ] = { 1.0f, 0.6f, 0.2f, 0.0f };
		const float core [ 4 ] = { 1.0f, 0.88f, 0.5f, appear };

		at ( spark.at, x, y );
		y += 3.0f * stock::sin ( age * 0.09f );
		paint_glow ( paint, x, y, 30.0f * appear * pulse, glow_in, glow_out );
		graphics::canvas_circle ( paint, x, y, 6.0f * appear * pulse, core );

	}

	for ( const arena_drifter& drifter : state.drifters ) {

		if ( !drifter.live )
			continue;

		float x = 0.0f;
		float y = 0.0f;
		float r = drifter.radius;
		float awake = stock::min ( 1.0f, static_cast < float > ( drifter.age ) / ARENA_WAKE_TICKS );
		bool harmless = drifter.age < ARENA_WAKE_TICKS;
		const float halo_in [ 4 ] = { 0.35f, 0.5f, 1.0f, 0.12f * awake };
		const float halo_out [ 4 ] = { 0.35f, 0.5f, 1.0f, 0.0f };
		const float fill [ 4 ] = { 0.3f, 0.45f, 0.9f, 0.16f * awake };
		const float ring [ 4 ] = { 0.48f, 0.64f, 1.0f, harmless ? 0.35f * awake : 1.0f };

		at ( drifter.at, x, y );
		paint_glow ( paint, x, y, r * 1.9f, halo_in, halo_out );
		graphics::canvas_circle ( paint, x, y, r, fill );
		graphics::canvas_frame ( paint, x - r, y - r, r * 2.0f, r * 2.0f, r, harmless ? 1.5f : 2.5f, ring );

	}

	const float tones [ 4 ] [ 3 ] = { { 1.0f, 0.85f, 0.4f }, { 1.0f, 0.5f, 0.2f }, { 0.5f, 0.7f, 1.0f }, { 1.0f, 0.65f, 0.3f } };

	for ( const arena_mote& mote : state.motes ) {

		if ( mote.life <= 0 )
			continue;

		float x = 0.0f;
		float y = 0.0f;
		float left = static_cast < float > ( mote.life ) / static_cast < float > ( stock::max ( 1, mote.span ) );
		const float* tone = tones [ static_cast < int32_t > ( mote.tone ) & 3 ];
		const float color [ 4 ] = { tone [ 0 ], tone [ 1 ], tone [ 2 ], left };

		at ( mote.at, x, y );
		graphics::canvas_circle ( paint, x, y, 1.5f + 2.5f * left, color );

	}

	if ( !state.over ) {

		float x = 0.0f;
		float y = 0.0f;
		float seen = state.guard > 0 && ( state.guard / 5 ) % 2 == 0 ? 0.35f : 1.0f;
		float warmth = state.heat / ARENA_HEAT_MOST;
		float reach = 30.0f + 40.0f * warmth + ( state.dash_left > 0 ? 16.0f : 0.0f );
		const float glow_in [ 4 ] = { 1.0f, 0.5f, 0.18f, 0.55f * seen };
		const float glow_out [ 4 ] = { 1.0f, 0.3f, 0.1f, 0.0f };
		const float body [ 4 ] = { 1.0f, 0.78f, 0.5f, seen };
		const float core [ 4 ] = { 1.0f, 0.98f, 0.92f, seen };

		at ( state.player, x, y );
		paint_glow ( paint, x, y, reach, glow_in, glow_out );
		graphics::canvas_circle ( paint, x, y, ARENA_PLAYER_RADIUS, body );
		graphics::canvas_circle ( paint, x, y, ARENA_PLAYER_RADIUS * 0.5f, core );

	}

	graphics::canvas_transform_pop ( paint );

}

void ember::paint_hud ( graphics::canvas& paint, const fonts::face& font, const arena& state, const paint_view& view ) {

	const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	const float amber [ 4 ] = { 1.0f, 0.74f, 0.3f, 1.0f };
	const float track [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.08f };
	const float deep [ 4 ] = { 0.95f, 0.3f, 0.12f, 1.0f };
	const float warning [ 4 ] = { 1.0f, 0.2f, 0.2f, 1.0f };
	float margin = stock::round ( 20.0f * view.scale );
	float x = view.left + margin;
	float y = view.top + margin;
	float size = view.text;
	float bar_width = stock::round ( 280.0f * view.scale );
	float bar_height = stock::round ( 10.0f * view.scale );
	float filled = stock::round ( bar_width * state.heat / ARENA_HEAT_MOST );
	bool low = state.heat < 25.0f && ( state.tick / 15 ) % 2 == 0;

	paint_words ( paint, font, "HEAT", size, x, y, paint_align::LEFT, dim );

	float bar_y = y + size * 1.25f;

	graphics::canvas_rounded ( paint, x, bar_y, bar_width, bar_height, bar_height * 0.5f, track );

	if ( filled > 0.0f ) {

		graphics::shape fill = graphics::shape_rectangle ( x, bar_y, filled, bar_height, low ? warning : deep );

		fill.radius = bar_height * 0.5f;
		fill.fill = graphics::shape_fill::LINEAR;
		fill.gradient [ 0 ] = -filled * 0.5f;
		fill.gradient [ 2 ] = filled * 0.5f;

		for ( int32_t c = 0; c < 4; c++ )
			fill.second [ c ] = low ? warning [ c ] : amber [ c ];

		graphics::canvas_shape ( paint, fill );

	}

	paint_words ( paint, font, "DASH", size, x + bar_width + margin, bar_y + bar_height * 0.5f - size * 0.5f, paint_align::LEFT, state.dash_wait == 0 ? amber : dim );

	stock::writer score;
	stock::writer level;
	float right = view.left + ARENA_WIDTH * view.scale - margin;

	score.add ( "SCORE " ).number ( state.score );
	level.add ( "LEVEL " ).number ( state.level );
	paint_words ( paint, font, score.get ( ), size, right, y, paint_align::RIGHT, pale );
	paint_words ( paint, font, level.get ( ), size, right, y + size * 1.25f, paint_align::RIGHT, dim );

	if ( state.combo > 1 ) {

		stock::writer combo;

		combo.letter ( 'x' ).number ( state.combo );
		paint_words ( paint, font, combo.get ( ), size, right, y + size * 2.5f, paint_align::RIGHT, amber );

	}

}

void ember::paint_shade ( graphics::canvas& paint, const paint_view& view, float amount ) {

	const float shade [ 4 ] = { 0.02f, 0.022f, 0.03f, amount };

	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, static_cast < float > ( view.width ), static_cast < float > ( view.height ), shade );

}