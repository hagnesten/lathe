#include "tests/airs_tests/airs_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "play/drawing/drawing.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

tests::airs_case tests::airs_day ( float sun_rise ) {

	airs_case made;
	graphics::mesh_light& light = made.light;

	light.sky = true;
	light.sky_light = 1.0f;
	light.sun_size = 0.0f;
	light.sun [ 0 ] = -stock::sqrt ( 1.0f - sun_rise * sun_rise );
	light.sun [ 1 ] = -sun_rise;
	light.sun [ 2 ] = 0.0f;
	light.air.on = true;
	light.air.height = 0.002f;

	for ( int32_t i = 0; i < 3; i++ ) {

		light.sun_color [ i ] = 0.0f;
		light.air.sun [ i ] = 2.0f;

	}

	return made;

}

bool tests::airs_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	airs_case& from = *static_cast < airs_case* > ( given );
	graphics::scene_view view;
	stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * stock::look_at ( from.eye, from.target, from.up );

	from.paints = paint.meshes.air.paints;
	from.light.air.sun [ 0 ] += from.turning;
	from.frames++;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( view.eye, &from.eye, 12 );
	view.light = from.light;
	view.items = from.items;

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( AIRS_SIDE ), static_cast < float > ( AIRS_SIDE ) );

}

stock::vector3 tests::airs_look ( int32_t x, int32_t y ) {

	const float slope = 0.57735027f;

	return stock::normalize ( stock::vector3 { ( ( static_cast < float > ( x ) + 0.5f ) * 2.0f / AIRS_SIDE - 1.0f ) * slope, ( 1.0f - ( static_cast < float > ( y ) + 0.5f ) * 2.0f / AIRS_SIDE ) * slope, -1.0f } );

}

int32_t tests::airs_shown ( float light ) {

	float held = stock::saturate ( light );
	float stored = held <= 0.0031308f ? held * 12.92f : 1.055f * stock::pow ( held, 1.0f / 2.4f ) - 0.055f;

	return static_cast < int32_t > ( stored * 255.0f + 0.5f );

}

int32_t tests::airs_apart ( const airs_case& from, const stock::list < uint8_t >& pixels ) {

	graphics::air_tables tables;
	stock::vector3 sun = { -from.light.sun [ 0 ], -from.light.sun [ 1 ], -from.light.sun [ 2 ] };
	int32_t worst = 0;

	graphics::air_tables_make ( from.light.air.of, tables );

	for ( int32_t y = 0; y < AIRS_SIDE; y += 3 ) {

		for ( int32_t x = 0; x < AIRS_SIDE; x += 3 ) {

			stock::vector3 light = graphics::air_light ( tables, from.light.air.height, airs_look ( x, y ), sun ) * ( from.light.air.sun [ 0 ] * stock::pi_float );
			const uint8_t* shown = pixels.data ( ) + ( y * AIRS_SIDE + x ) * 4;

			worst = stock::max ( worst, stock::max ( stock::abs ( airs_shown ( light.x ) - shown [ 0 ] ), stock::max ( stock::abs ( airs_shown ( light.y ) - shown [ 1 ] ), stock::abs ( airs_shown ( light.z ) - shown [ 2 ] ) ) ) );

		}

	}

	return worst;

}

bool tests::airs_near ( const stock::vector3& a, const stock::vector3& b, float limit ) {

	return stock::abs ( a.x - b.x ) <= limit && stock::abs ( a.y - b.y ) <= limit && stock::abs ( a.z - b.z ) <= limit;

}

void tests::airs_through_adds_up ( check& report ) {

	graphics::air_settings earth;
	stock::vector3 up = graphics::air_through ( earth, 0.0f, 1.0f );
	stock::writer said;
	float length = 0.0f;

	said.add ( "straight up through the whole air 93.4, 86.4 and 75.9 percent of red, green and blue are left: " ).fixed ( up.x, 4 ).letter ( ' ' ).fixed ( up.y, 4 ).letter ( ' ' ).fixed ( up.z, 4 );
	report.expect ( airs_near ( up, { 0.9359f, 0.8635f, 0.7587f }, 0.001f ), said.get ( ) );
	report.expect ( !graphics::air_way ( 0.0f, 0.0f, length ) && stock::abs ( length - 1132.25f ) < 0.1f, "level with the sea the air goes on for 1132 kilometers" );
	report.expect ( stock::abs ( graphics::air_height ( 0.0f, 0.0f, length ) - 100.0f ) < 0.01f && stock::abs ( graphics::air_height ( 0.002f, 0.0f, 1.0f ) - 0.0020786f ) < 0.000001f, "and is 100 kilometers up at its end, while one kilometer ahead of someone's eyes the ground has bent away by eight centimeters" );
	report.expect ( graphics::air_way ( 1.0f, -1.0f, length ) && stock::abs ( length - 1.0f ) < 0.0001f, "straight down from one kilometer is one kilometer of air" );
	report.expect ( graphics::air_sun_shown ( 0.0f, 0.0f ) == 0.5f && graphics::air_sun_shown ( 0.0f, 0.01f ) == 1.0f && graphics::air_sun_shown ( 0.0f, -0.01f ) == 0.0f && graphics::air_sun_shown ( 10.0f, -0.04f ) == 1.0f, "half the sun shows as it sets, and from ten kilometers up it sets later" );

}

void tests::airs_tables_say_the_same ( check& report ) {

	graphics::air_settings earth;
	graphics::air_tables tables;
	float worst = 0.0f;

	graphics::air_tables_make ( earth, tables );

	for ( int32_t h = 0; h < 12; h++ ) {

		float height = static_cast < float > ( h * h ) * 0.7f + 0.001f;

		for ( int32_t i = 0; i <= 40; i++ ) {

			float rise = static_cast < float > ( i ) / 40.0f;
			stock::vector3 off = graphics::air_through ( earth, height, rise ) - graphics::air_sunlight ( tables, height, rise ) * ( 1.0f / stock::max ( graphics::air_sun_shown ( height, rise ), 0.5f ) );

			worst = stock::max ( worst, stock::max ( stock::abs ( off.x ), stock::max ( stock::abs ( off.y ), stock::abs ( off.z ) ) ) );

		}

	}

	report.expect ( worst < 0.02f, stock::writer ( ).add ( "the table of what comes through is within 0.02 of adding it up: " ).fixed ( worst, 4 ).get ( ) );

}

void tests::airs_thin_air_scatters_once ( check& report ) {

	graphics::air_settings thin;
	graphics::air_tables tables;

	thin.blue = 0.001f;
	thin.haze = 0.0f;
	thin.ozone = 0.0f;
	thin.ground [ 0 ] = thin.ground [ 1 ] = thin.ground [ 2 ] = 0.0f;
	graphics::air_tables_make ( thin, tables );

	stock::vector3 along = graphics::air_light ( tables, 0.0f, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 across = graphics::air_light ( tables, 0.0f, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } );
	stock::vector3 slanted = graphics::air_light ( tables, 0.0f, { 0.8660254f, 0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	const float once = 0.0331f * 0.001f * 8.0f * 0.0596831f;

	report.expect ( stock::abs ( along.z / once - 2.0f ) < 0.02f, stock::writer ( ).add ( "toward the sun thin air sends twice 3 parts in 16 pi of what it scatters: " ).fixed ( along.z / once, 3 ).get ( ) );
	report.expect ( stock::abs ( slanted.z / once - 2.5f ) < 0.04f, stock::writer ( ).add ( "through twice the air at 60 degrees from it, 2.5 parts: " ).fixed ( slanted.z / once, 3 ).get ( ) );
	report.expect ( across.z < once && across.z > once * 0.9f, stock::writer ( ).add ( "with the sun on the horizon the lowest air sees only part of it, so a little less than one part: " ).fixed ( across.z / once, 3 ).get ( ) );

}

void tests::airs_turn_red_at_dusk ( check& report ) {

	graphics::air_settings earth;
	graphics::air_tables tables;
	stock::vector3 low = { stock::cos ( 0.02f ), stock::sin ( 0.02f ), 0.0f };

	graphics::air_tables_make ( earth, tables );

	stock::vector3 noon = graphics::air_light ( tables, 0.002f, { 0.0f, 1.0f, 0.0f }, { 0.6f, 0.8f, 0.0f } );
	stock::vector3 glow = graphics::air_light ( tables, 0.002f, { 0.9987503f, 0.0499792f, 0.0f }, low );
	stock::vector3 night = graphics::air_light ( tables, 0.002f, { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } );
	stock::vector3 above = graphics::air_light ( tables, 0.002f, { 0.0f, 1.0f, 0.0f }, low );
	stock::vector3 sun = graphics::air_sunlight ( tables, 0.002f, low.y );

	report.expect ( noon.z > noon.y * 1.5f && noon.y > noon.x * 1.5f, stock::writer ( ).add ( "by day the sky overhead is blue: " ).fixed ( noon.x, 4 ).letter ( ' ' ).fixed ( noon.y, 4 ).letter ( ' ' ).fixed ( noon.z, 4 ).get ( ) );
	report.expect ( glow.x > glow.y * 1.5f && glow.y > glow.z * 1.5f && sun.x > sun.y * 1.5f && sun.y > sun.z * 1.5f, stock::writer ( ).add ( "a degree before the sun sets, it and the sky around it are red: " ).fixed ( glow.x, 4 ).letter ( ' ' ).fixed ( glow.y, 4 ).letter ( ' ' ).fixed ( glow.z, 4 ).get ( ) );
	report.expect ( above.z > above.x && above.z > above.y, stock::writer ( ).add ( "while overhead it stays blue: " ).fixed ( above.x, 4 ).letter ( ' ' ).fixed ( above.y, 4 ).letter ( ' ' ).fixed ( above.z, 4 ).get ( ) );
	report.expect ( airs_near ( night, { }, 0.00001f ), "with the sun under one's feet the sky is black" );

}

void tests::airs_sky_is_drawn ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	airs_case day = airs_day ( 0.6f );
	airs_case dusk = airs_day ( 0.03f );
	airs_case high = airs_day ( 0.3f );
	stock::list < uint8_t > pixels [ 3 ];
	stock::text why;

	high.light.air.height = 12.0f;

	bool drawn = graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &day, pixels [ 0 ], why ) && graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &dusk, pixels [ 1 ], why ) && graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &high, pixels [ 2 ], why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the sky of air is drawn" : why.get ( ) ) )
		return;

	int32_t apart [ 3 ] = { airs_apart ( day, pixels [ 0 ] ), airs_apart ( dusk, pixels [ 1 ] ), airs_apart ( high, pixels [ 2 ] ) };

	report.expect ( apart [ 0 ] <= 2 && apart [ 1 ] <= 2 && apart [ 2 ] <= 2, stock::writer ( ).add ( "by day, at dusk and from an airliner every pixel is within 2 of 255 of the sum along its way: " ).number ( apart [ 0 ] ).letter ( ' ' ).number ( apart [ 1 ] ).letter ( ' ' ).number ( apart [ 2 ] ).get ( ) );

}

void tests::airs_light_what_is_under_them ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	airs_case day = airs_day ( 0.6f );
	graphics::air_tables tables;
	graphics::mesh_item floor;
	stock::list < uint8_t > pixels [ 2 ];
	stock::vector3 sum = { };
	stock::text why;

	floor.shape = graphics::solid::PLANE;
	floor.model [ 0 ] = floor.model [ 10 ] = 20.0f;
	floor.rough = 1.0f;
	day.eye = { 0.0f, 3.0f, 0.0f };
	day.target = { };
	day.up = { 0.0f, 0.0f, -1.0f };
	day.items.push ( floor );

	bool drawn = graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &day, pixels [ 0 ], why );

	day.items [ 0 ].metal = 1.0f;
	day.items [ 0 ].rough = 0.0f;
	drawn = drawn && graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &day, pixels [ 1 ], why );
	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "a floor under the air is drawn" : why.get ( ) ) )
		return;

	graphics::air_tables_make ( day.light.air.of, tables );

	stock::vector3 sun = { -day.light.sun [ 0 ], -day.light.sun [ 1 ], 0.0f };
	const int32_t ways = 2048;

	for ( int32_t i = 0; i < ways; i++ ) {

		float share = ( static_cast < float > ( i ) + 0.5f ) / ways;
		float turn = static_cast < float > ( i ) * 2.39996323f;
		float flat = stock::sqrt ( share );

		sum = sum + graphics::air_light ( tables, 0.002f, { flat * stock::cos ( turn ), stock::sqrt ( 1.0f - share ), flat * stock::sin ( turn ) }, sun ) * ( 2.0f * stock::pi_float / ways );

	}

	stock::vector3 mirrored = graphics::air_light ( tables, 0.002f, { 0.0f, 1.0f, 0.0f }, sun ) * ( 2.0f * stock::pi_float );
	const uint8_t* rough = pixels [ 0 ].data ( ) + ( AIRS_SIDE / 2 * AIRS_SIDE + AIRS_SIDE / 2 ) * 4;
	const uint8_t* smooth = pixels [ 1 ].data ( ) + ( AIRS_SIDE / 2 * AIRS_SIDE + AIRS_SIDE / 2 ) * 4;
	stock::writer said;

	said.add ( "a white floor is as bright as the sky above it adds up to: " ).number ( rough [ 0 ] ).letter ( ' ' ).number ( rough [ 1 ] ).letter ( ' ' ).number ( rough [ 2 ] ).add ( " of " ).number ( airs_shown ( sum.x ) ).letter ( ' ' ).number ( airs_shown ( sum.y ) ).letter ( ' ' ).number ( airs_shown ( sum.z ) );
	report.expect ( stock::abs ( rough [ 0 ] - airs_shown ( sum.x ) ) <= 6 && stock::abs ( rough [ 1 ] - airs_shown ( sum.y ) ) <= 6 && stock::abs ( rough [ 2 ] - airs_shown ( sum.z ) ) <= 6, said.get ( ) );
	said.clear ( );
	said.add ( "a mirror on the floor shows what is straight above: " ).number ( smooth [ 0 ] ).letter ( ' ' ).number ( smooth [ 1 ] ).letter ( ' ' ).number ( smooth [ 2 ] ).add ( " of " ).number ( airs_shown ( mirrored.x ) ).letter ( ' ' ).number ( airs_shown ( mirrored.y ) ).letter ( ' ' ).number ( airs_shown ( mirrored.z ) );
	report.expect ( stock::abs ( smooth [ 0 ] - airs_shown ( mirrored.x ) ) <= 4 && stock::abs ( smooth [ 1 ] - airs_shown ( mirrored.y ) ) <= 4 && stock::abs ( smooth [ 2 ] - airs_shown ( mirrored.z ) ) <= 4, said.get ( ) );

}

void tests::airs_are_painted_when_they_change ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	airs_case still = airs_day ( 0.6f );
	airs_case changing = airs_day ( 0.6f );
	stock::list < uint8_t > pixels;
	stock::text why;

	changing.turning = 0.2f;

	bool drawn = graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &still, pixels, why, 5 ) && graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &changing, pixels, why, 5 );

	gpu::device_close ( on );
	report.expect ( drawn && still.frames == 5 && still.paints == 1, stock::writer ( ).add ( "a still sky is painted once for its light and mirrors: " ).number ( still.paints ).get ( ) );
	report.expect ( drawn && changing.paints == 4, stock::writer ( ).add ( "and a changing one before each of the next frames: " ).number ( changing.paints ).get ( ) );

}

void tests::airs_come_from_the_component ( check& report ) {

	world::world game;
	lathe::sky_3d sky;
	lathe::atmosphere_3d air;
	lathe::light_3d sun;
	lathe::photo_3d photo;
	graphics::mesh_light plain;
	graphics::mesh_light airy;
	graphics::mesh_light white;
	const float slant [ 4 ] = { -0.0871557f, 0.0f, 0.0f, 0.9961947f };

	world::world_start ( game );
	sky.intensity = 2.0f;
	sun.kind = lathe::LIGHT_3D_SUN;
	sun.color = { 1.0f, 1.0f, 1.0f, 1.0f };
	air.haze = 3.0f;
	air.height = 1500.0f;

	world::entity above = world::world_create ( game );
	world::entity lamp = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, above, game.types.sky_3d ), &sky, sizeof ( sky ) );
	stock::bytes_copy ( world::world_add ( game, lamp, game.types.rotation ), slant, 16 );
	stock::bytes_copy ( world::world_add ( game, lamp, game.types.light_3d ), &sun, sizeof ( sun ) );
	play::drawing_light ( game, { 0.0, 500.0, 0.0 }, photo, plain );
	stock::bytes_copy ( world::world_add ( game, above, game.types.atmosphere_3d ), &air, sizeof ( air ) );
	play::drawing_light ( game, { 0.0, 500.0, 0.0 }, photo, airy );
	air.tint = false;
	stock::bytes_copy ( world::world_write ( game, above, game.types.atmosphere_3d ), &air, sizeof ( air ) );
	play::drawing_light ( game, { 0.0, 500.0, 0.0 }, photo, white );

	stock::vector3 through = graphics::air_through ( airy.air.of, 2.0f, -airy.sun [ 1 ] );

	report.expect ( !plain.air.on && airy.air.on && airy.air.of.haze == 3.0f && stock::abs ( airy.air.height - 2.0f ) < 0.0001f, "an atmosphere_3d beside the sky makes it air, at the camera's height over the sea" );
	report.expect ( stock::abs ( airy.air.sun [ 1 ] - plain.sun_color [ 1 ] * 2.0f ) < 0.0001f && airy.sky_intensity == 1.0f, "the air takes the whole sun, times the sky's intensity" );
	report.expect ( stock::abs ( airy.sun_color [ 0 ] - plain.sun_color [ 0 ] * through.x ) < 0.0001f && stock::abs ( airy.sun_color [ 2 ] - plain.sun_color [ 2 ] * through.z ) < 0.0001f && airy.sun_color [ 0 ] > airy.sun_color [ 2 ] * 1.5f, "and things below get what is left of a low sun, redder" );
	report.expect ( white.sun_color [ 0 ] == plain.sun_color [ 0 ] && white.sun_color [ 2 ] == plain.sun_color [ 2 ], "unless it is not to tint the sun" );

}

void tests::airs_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	stock::list < uint8_t > pixels [ 2 ] [ 2 ];
	stock::text why;
	airs_case cases [ 2 ] = { airs_day ( 0.6f ), airs_day ( 0.03f ) };
	graphics::mesh_item ball;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on );

	ball.shape = graphics::solid::SPHERE;
	ball.model [ 14 ] = -2.0f;
	ball.metal = 1.0f;
	ball.rough = 0.4f;

	for ( int32_t i = 0; drawn && i < 2; i++ ) {

		cases [ i ].items.push ( ball );
		drawn = graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &cases [ i ], pixels [ i ] [ 0 ], why );

	}

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the air is drawn on the processor" : why.get ( ) ) || !gpu_begin ( "airs_match_on_the_graphics_card", report, session ) )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t off = 0;

		drawn = graphics::offscreen_draw ( session.device, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &cases [ i ], pixels [ i ] [ 1 ], why );

		for ( int32_t b = 0; drawn && b < pixels [ i ] [ 0 ].count ( ); b++ )
			off += stock::abs ( pixels [ i ] [ 0 ] [ b ] - pixels [ i ] [ 1 ] [ b ] ) > 2 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ i ] [ 0 ].count ( ) / 200, stock::writer ( ).add ( i == 0 ? "by day" : "at dusk" ).add ( " the card's sky and a metal ball in it are within 2 of 255 of the processor's in all but " ).number ( off ).add ( " of 9216 values" ).get ( ) );

	}

	gpu_end ( session );

}

void tests::airs_tests ( suite& into ) {

	into.add ( "airs_through_adds_up", airs_through_adds_up );
	into.add ( "airs_tables_say_the_same", airs_tables_say_the_same );
	into.add ( "airs_thin_air_scatters_once", airs_thin_air_scatters_once );
	into.add ( "airs_turn_red_at_dusk", airs_turn_red_at_dusk );
	into.add ( "airs_sky_is_drawn", airs_sky_is_drawn );
	into.add ( "airs_light_what_is_under_them", airs_light_what_is_under_them );
	into.add ( "airs_are_painted_when_they_change", airs_are_painted_when_they_change );
	into.add ( "airs_come_from_the_component", airs_come_from_the_component );
	into.add ( "airs_match_on_the_graphics_card", airs_match_on_the_graphics_card );

}