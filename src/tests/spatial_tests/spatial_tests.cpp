#include "tests/spatial_tests/spatial_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/spatial/air/air.h"
#include "play/spatial/walls/walls.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "world/store/store.h"

double tests::spatial_tone_gain ( const sound::band_levels& levels, double frequency ) {

	stock::list < float > tone;
	sound::bands split;
	double before = 0.0;
	double after = 0.0;

	tone.resize ( SPATIAL_TESTS_FRAMES );

	for ( int32_t i = 0; i < SPATIAL_TESTS_FRAMES; i++ )
		tone [ i ] = static_cast < float > ( stock::sin ( 2.0 * stock::pi * frequency * i / SPATIAL_TESTS_RATE ) );

	float* planes [ 1 ] = { tone.data ( ) };

	split.set ( levels, 0 );
	split.process ( planes, 1, SPATIAL_TESTS_FRAMES, SPATIAL_TESTS_RATE );

	for ( int32_t i = SPATIAL_TESTS_FRAMES / 2; i < SPATIAL_TESTS_FRAMES; i++ ) {

		double pure = stock::sin ( 2.0 * stock::pi * frequency * i / SPATIAL_TESTS_RATE );

		before += pure * pure;
		after += static_cast < double > ( tone [ i ] ) * static_cast < double > ( tone [ i ] );

	}

	return stock::sqrt ( after / before );

}

double tests::spatial_loss ( float level ) {

	return -20.0 * stock::log10 ( static_cast < double > ( level ) );

}

world::entity tests::spatial_wall ( world::world& game, stock::vector3d place, stock::vector3 size, uint32_t kind ) {

	world::entity made = world::world_create ( game );
	lathe::collider_3d solid;
	lathe::surface_3d surface;

	solid.size = { size.x, size.y, size.z };
	surface.kind = kind;
	stock::bytes_copy ( world::world_add ( game, made, game.types.position ), &place, 24 );
	stock::bytes_copy ( world::world_add ( game, made, game.types.collider_3d ), &solid, sizeof ( solid ) );
	stock::bytes_copy ( world::world_add ( game, made, game.types.surface_3d ), &surface, sizeof ( surface ) );

	return made;

}

void tests::spatial_bands_sum_to_the_whole ( check& report ) {

	report.close ( spatial_tone_gain ( { { 0.5f, 0.5f, 0.5f } }, 1000.0 ), 0.5, 1e-6, "three bands at a half are the whole sound at a half, so the split loses nothing" );
	report.close ( spatial_tone_gain ( { { 1.0f, 0.0f, 0.0f } }, 500.0 ), 0.7071, 0.02, "the low band is 3 dB down at its 500 Hz edge" );
	report.close ( spatial_tone_gain ( { { 1.0f, 0.0f, 0.0f } }, 50.0 ), 0.995, 0.002, "and keeps 50 Hz" );
	report.close ( spatial_tone_gain ( { { 1.0f, 0.0f, 0.0f } }, 5000.0 ), 0.0995, 0.01, "and holds 5 kHz to a tenth" );
	report.expect ( spatial_tone_gain ( { { 0.0f, 0.0f, 1.0f } }, 100.0 ) < 0.03, "the high band leaves 100 Hz out" );

	sound::bands split;
	stock::list < float > steady;
	float jump = 0.0f;

	steady.fill ( 512, 1.0f );

	float* planes [ 1 ] = { steady.data ( ) };

	split.set ( { { 0.0f, 0.0f, 0.0f } }, 256 );
	split.process ( planes, 1, 100, SPATIAL_TESTS_RATE );
	planes [ 0 ] = steady.data ( ) + 100;
	split.process ( planes, 1, 412, SPATIAL_TESTS_RATE );

	for ( int32_t i = 1; i < 512; i++ )
		jump = stock::max ( jump, stock::abs ( steady [ i ] - steady [ i - 1 ] ) );

	report.close ( steady [ 127 ], 0.5, 1e-4, "levels glide in a line, halfway at half their time, over any split of blocks" );
	report.expect ( steady [ 511 ] == 0.0f && jump < 0.0041f, "and land with no step larger than one 256th" );

}

void tests::spatial_air_dulls_far_sounds ( check& report ) {

	report.close ( play::air_absorption ( 1000.0, 10.0, 70.0, 101.325 ) * 1000.0, 3.7, 0.1, "at 10 degrees and 70 percent the ISO 9613 table gives 3.7 dB per km at 1 kHz" );
	report.close ( play::air_absorption ( 3981.07, 10.0, 70.0, 101.325 ) * 1000.0, 32.8, 0.4, "32.8 at 4 kHz" );
	report.close ( play::air_absorption ( 7943.28, 10.0, 70.0, 101.325 ) * 1000.0, 117.0, 1.2, "and 117 at 8 kHz" );
	report.close ( play::air_absorption ( 7943.28, 20.0, 70.0, 101.325 ) * 1000.0, 76.6, 0.8, "a warmer day gives 76.6 there" );
	report.close ( play::air_absorption ( 7943.28, 15.0, 20.0, 101.325 ) * 1000.0, 202.0, 2.0, "and a dry one at 15 degrees 202" );
	report.close ( play::air_sound_speed ( 20.0f ), 343.2, 0.05, "sound runs at 343.2 m/s at 20 degrees" );
	report.close ( play::air_sound_speed ( -20.0f ), 318.9, 0.1, "and at 318.9 at 20 below" );

	lathe::air_3d facts;
	sound::band_levels levels;

	facts.temperature = 10.0f;
	facts.humidity = 70.0f;

	play::air around = play::air_make ( facts );

	play::air_dull ( around, 200.0f, 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 2 ] ), 23.7, 0.5, "200 meters takes about 24 dB off the high band" );
	report.expect ( spatial_loss ( levels.of [ 0 ] ) < 0.3, "and hardly touches the low one" );
	levels = sound::band_levels ( );
	play::air_dull ( play::air ( ), 200.0f, 1.0f, levels );
	report.expect ( levels.flat ( ), "a scene without air_3d dulls nothing" );

}

void tests::spatial_walls_lose_by_weight ( check& report ) {

	report.close ( play::walls_loss ( 600.0f, 0.02f, 250.0f ), 22.54, 0.02, "2 cm of wood, 12 kg on a square meter, loses 22.5 dB at 250 Hz by the mass law" );
	report.close ( play::walls_loss ( 600.0f, 0.02f, 8000.0f ), 52.65, 0.02, "and 52.6 at 8 kHz" );
	report.close ( play::walls_loss ( 2400.0f, 0.3f, 250.0f ), 58.11, 0.02, "30 cm of stone, 720 kg, loses 58.1 at 250 Hz" );
	report.close ( play::walls_loss ( 100.0f, 0.002f, 250.0f ), 0.0, 0.0, "and a thin curtain nothing" );

	world::world game;
	play::walls between;
	sound::band_levels levels;
	const stock::vector3d here = { 0.0, 1.0, 5.0 };
	const stock::vector3d there = { 0.0, 1.0, -5.0 };

	world::world_start ( game );

	world::entity wall = spatial_wall ( game, { 0.0, 1.0, 0.0 }, { 10.0f, 4.0f, 0.02f }, lathe::SURFACE_WOOD );

	play::walls_muffle ( between, game, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 22.54, 0.05, "a wooden wall in the way loses the same in the scene" );
	levels = sound::band_levels ( );
	play::walls_muffle ( between, game, there, here, world::entity ( ), 0.5f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 11.27, 0.05, "and half of it at an amount of a half" );
	levels = sound::band_levels ( );
	play::walls_muffle ( between, game, there, here, wall, 1.0f, levels );
	report.expect ( levels.flat ( ), "an emitter's own collider does not muffle it" );

	const stock::vector3d aside = { 5.25, 1.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, wall, game.types.position ), &aside, 24 );
	levels = sound::band_levels ( );
	play::walls_follow ( between, 0.01 );
	play::walls_muffle ( between, game, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 22.54, 0.05, "the walls are read twenty times a second" );
	levels = sound::band_levels ( );
	play::walls_follow ( between, 0.05 );
	play::walls_muffle ( between, game, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 2 ] ), 0.969, 0.01, "slid aside so its edge covers one ray of five, it takes a fifth of the power" );

}

void tests::spatial_walls_muffle_an_emitter ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-walls", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::sound_3d emitter;
	world::store_handle clip;
	const double place [ 3 ] = { 0.0, 0.0, -4.0 };
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, clip, "hum.wav" );
	stock::bytes_copy ( &emitter.clip, &clip, 8 );
	emitter.walls = 1.0f;

	world::entity hum = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, hum, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, hum, game.types.sound_3d ), &emitter, sizeof ( emitter ) );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );

	float open = left + right;

	world::entity wall = spatial_wall ( game, { 0.0, 0.0, -2.0 }, { 10.0f, 10.0f, 0.02f }, lathe::SURFACE_WOOD );

	play::hearing_update ( state, game, 0.1 );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );

	double lost = 10.0 * stock::log10 ( static_cast < double > ( open / ( left + right ) ) );

	report.expect ( lost > 22.5 && lost < 29.0, "a 440 Hz hum behind 2 cm of wood is heard between the low and middle bands' losses down" );
	world::world_destroy ( game, wall );
	play::hearing_update ( state, game, 0.1 );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.close ( ( left + right ) / open, 1.0, 0.01, "and is itself again with the wall gone" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::spatial_tests ( suite& into ) {

	into.add ( "spatial_bands_sum_to_the_whole", spatial_bands_sum_to_the_whole );
	into.add ( "spatial_air_dulls_far_sounds", spatial_air_dulls_far_sounds );
	into.add ( "spatial_walls_lose_by_weight", spatial_walls_lose_by_weight );
	into.add ( "spatial_walls_muffle_an_emitter", spatial_walls_muffle_an_emitter );

}