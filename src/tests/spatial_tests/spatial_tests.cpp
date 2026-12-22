#include "tests/spatial_tests/spatial_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/spatial/air/air.h"
#include "play/spatial/echoes/echoes.h"
#include "play/spatial/walls/walls.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "world/links/hierarchy/hierarchy.h"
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

	play::walls_need ( between, game );
	play::walls_muffle ( between, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 22.54, 0.05, "a wooden wall in the way loses the same in the scene" );
	levels = sound::band_levels ( );
	play::walls_muffle ( between, there, here, world::entity ( ), 0.5f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 11.27, 0.05, "and half of it at an amount of a half" );
	levels = sound::band_levels ( );
	play::walls_muffle ( between, there, here, wall, 1.0f, levels );
	report.expect ( levels.flat ( ), "an emitter's own collider does not muffle it" );

	const stock::vector3d aside = { 5.25, 1.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, wall, game.types.position ), &aside, 24 );
	levels = sound::band_levels ( );
	play::walls_follow ( between, 0.01 );
	play::walls_need ( between, game );
	play::walls_muffle ( between, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 22.54, 0.05, "the walls are read twenty times a second" );
	levels = sound::band_levels ( );
	play::walls_follow ( between, 0.05 );
	play::walls_need ( between, game );
	play::walls_muffle ( between, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 2 ] ), 0.969, 0.01, "slid aside so its edge covers one ray of five, it takes a fifth of the power" );

}

void tests::spatial_walls_count_every_part_of_a_body_and_of_a_ship ( check& report ) {

	world::world game;
	play::walls between;
	sound::band_levels levels;
	const stock::vector3d here = { 0.0, 1.0, 5.0 };
	const stock::vector3d there = { 0.0, 1.0, -5.0 };
	const stock::vector3d inner = { 0.0, 1.0, 0.0 };
	const stock::vector3d far = { 40.0, 0.0, 0.0 };
	const stock::quaternion quarter = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

	world::world_start ( game );

	world::entity holder = spatial_wall ( game, { 0.0, 20.0, 0.0 }, { 1.0f, 1.0f, 1.0f }, lathe::SURFACE_STONE );
	world::entity part = spatial_wall ( game, { 0.0, -19.0, 0.0 }, { 10.0f, 4.0f, 0.02f }, lathe::SURFACE_WOOD );

	world::world_add ( game, holder, game.types.rigid_body_3d );
	world::hierarchy_set_parent ( game, part, holder, 0 );
	play::walls_need ( between, game );
	play::walls_muffle ( between, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 22.54, 0.05, "a wooden part of a stone body loses what 2 cm of wood lose" );
	levels = sound::band_levels ( );
	play::walls_muffle ( between, there, here, part, 1.0f, levels );
	report.expect ( levels.flat ( ), "an emitter on the part is not muffled by its own body" );
	stock::bytes_copy ( world::world_write ( game, holder, game.types.position ), &far, 24 );

	world::entity ship = world::world_create ( game );
	lathe::enclosure room;

	room.size = { 12.0f, 12.0f, 12.0f };
	world::world_add ( game, ship, game.types.position );
	stock::bytes_copy ( world::world_add ( game, ship, game.types.rotation ), &quarter, sizeof ( quarter ) );
	stock::bytes_copy ( world::world_add ( game, ship, game.types.enclosure ), &room, sizeof ( room ) );

	world::entity bulkhead = spatial_wall ( game, inner, { 0.02f, 4.0f, 10.0f }, lathe::SURFACE_WOOD );

	world::hierarchy_set_parent ( game, bulkhead, ship, 0 );
	play::walls_build ( between, game );
	levels = sound::band_levels ( );
	play::walls_muffle ( between, there, here, world::entity ( ), 1.0f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 22.54, 0.05, "a wall inside a ship turned a quarter muffles across the way it now stands" );

	play::wall_met met;

	report.expect ( play::walls_ray ( between, { 0.0f, 1.0f, 5.0f }, { 0.0f, 1.0f, -5.0f }, world::entity ( ), world::entity ( ), met ), "and a ray meets it" );
	report.close ( met.point.z, 0.01, 1.0e-4, "where it stands in the world" );
	report.close ( met.normal.z, 1.0, 1.0e-4, "facing where the ray came from" );
	report.expect ( play::walls_holding ( between, { 0.0f, 1.0f, 0.0f }, world::entity ( ) ) == bulkhead, "and a point in it is held by it" );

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

void tests::spatial_paths_bend_round_a_corner ( check& report ) {

	sound::band_levels levels;

	play::routes_bend ( 2.0f, 343.2f, levels );
	report.close ( spatial_loss ( levels.of [ 0 ] ), 17.87, 0.02, "a way 2 meters longer round an edge loses 10 log ( 3 + 20 N ) dB, 17.9 at 250 Hz" );
	report.close ( spatial_loss ( levels.of [ 1 ] ), 25.47, 0.02, "25.5 at 1500 Hz" );
	report.close ( spatial_loss ( levels.of [ 2 ] ), 30.0, 0.001, "and 30, the most, at 8 kHz" );

	world::world game;
	play::walls between;
	play::routes ways;
	play::route wanted;

	world::world_start ( game );
	spatial_wall ( game, { -10.0, 0.0, 0.0 }, { 20.0f, 40.0f, 0.02f }, lathe::SURFACE_STONE );
	play::walls_need ( between, game );
	wanted.from = { -3.0f, 1.2f, -4.0f };
	wanted.to = { -3.0f, 1.2f, 4.0f };
	wanted.most = 30.0f;

	const play::route& got = play::routes_ask ( ways, between, 7, wanted );

	report.expect ( got.known && got.found, "a way round the end of a wall is found when the sound starts" );
	report.close ( got.length, 10.0, 0.05, "3 meters over and 4 past it on both sides, it is twice a 3-4-5 triangle" );
	report.close ( got.extra, 2.0, 0.05, "2 meters longer than straight through" );
	report.close ( got.toward.x, 0.6, 0.02, "and it comes from the wall's end, not from behind the wall" );
	report.close ( got.toward.z, -0.8, 0.02, "at the angle of that triangle" );

}

void tests::spatial_paths_follow_a_door ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-paths", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::sound_3d emitter;
	world::store_handle clip;
	const stock::vector3d place = { 0.0, 0.0, -4.0 };
	const stock::vector3d shut = { 3.0, 0.0, -2.0 };
	const stock::vector3d open = { 3.0, 0.0, 60.0 };
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, clip, "hum.wav" );
	stock::bytes_copy ( &emitter.clip, &clip, 8 );
	emitter.walls = 1.0f;
	emitter.paths = 1.0f;
	emitter.far = 12.0f;
	spatial_wall ( game, { -8.75, 0.0, -2.0 }, { 22.5f, 40.0f, 0.2f }, lathe::SURFACE_STONE );
	spatial_wall ( game, { 13.5, 0.0, -2.0 }, { 20.0f, 40.0f, 0.2f }, lathe::SURFACE_STONE );

	world::entity door = spatial_wall ( game, shut, { 1.2f, 40.0f, 0.1f }, lathe::SURFACE_WOOD );
	world::entity hum = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, hum, game.types.position ), &place, 24 );
	stock::bytes_copy ( world::world_add ( game, hum, game.types.sound_3d ), &emitter, sizeof ( emitter ) );

	auto settle = [ & ] ( ) {

		for ( int32_t i = 0; i < 40; i++ )
			play::hearing_update ( state, game, 1.0 / 64.0 );

		hearing_energy ( state, left, right );
		hearing_energy ( state, left, right );

	};

	settle ( );

	float closed = left + right;

	report.expect ( state.ways.all.count ( ) == 1 && !state.ways.all [ 0 ].found, "with the door shut there is no way out of the room" );
	stock::bytes_copy ( world::world_write ( game, door, game.types.position ), &open, 24 );
	settle ( );
	report.expect ( state.ways.all.count ( ) == 1 && state.ways.all [ 0 ].found, "opened, the way through it is found" );
	report.expect ( left + right > closed * 100.0f && right > left * 4.0f, "and the hum comes from the doorway on the right, over 20 dB louder than through the wall" );
	stock::bytes_copy ( world::world_write ( game, door, game.types.position ), &shut, 24 );
	settle ( );
	report.close ( ( left + right ) / closed, 1.0, 0.02, "and shut again it is as before" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::spatial_box ( world::world& game, uint32_t kind, bool roof ) {

	spatial_wall ( game, { -5.5, 0.0, 0.0 }, { 1.0f, 8.0f, 6.0f }, kind );
	spatial_wall ( game, { 5.5, 0.0, 0.0 }, { 1.0f, 8.0f, 6.0f }, kind );
	spatial_wall ( game, { 0.0, 0.0, -2.5 }, { 12.0f, 8.0f, 1.0f }, kind );
	spatial_wall ( game, { 0.0, 0.0, 2.5 }, { 12.0f, 8.0f, 1.0f }, kind );
	spatial_wall ( game, { 0.0, -3.5, 0.0 }, { 12.0f, 1.0f, 6.0f }, kind );

	if ( roof )
		spatial_wall ( game, { 0.0, 3.5, 0.0 }, { 12.0f, 1.0f, 6.0f }, kind );

}

void tests::spatial_echoes_match_a_known_room ( check& report ) {

	world::world shut;
	world::world open;
	play::walls between;
	play::echo_tally tally;
	stock::random_state turn;

	world::world_start ( shut );
	spatial_box ( shut, lathe::SURFACE_STONE, true );
	play::walls_build ( between, shut );
	play::echoes_trace ( between, { 0.0f, 0.0f, 0.0f }, 4096, turn, tally );

	play::echo_facts facts = play::echoes_sum ( tally, play::air ( ) );

	report.expect ( tally.escaped == 0.0, "nothing leaves a closed room" );
	report.close ( facts.span, 3.871, 0.06, "in a room 10 by 6 by 4 meters sound runs 4 V / S, 3.87 meters, between walls" );
	report.close ( facts.decay [ 1 ], 5.116, 0.1, "bare stone rings for 5.1 seconds by the Eyring formula" );
	report.close ( facts.decay [ 2 ], 3.038, 0.06, "and 3.0 in the high band" );
	report.close ( facts.level, 8.17, 0.35, "as loud as a source heard at a meter and 8 dB more" );

	lathe::echo_point_3d baked = play::echoes_bake ( between, { 2.0, 1.0, -1.0 }, play::air ( ) );

	report.expect ( baked.baked && stock::abs ( baked.middle - 5.116f ) < 0.35f, "a point off the middle of the room gives the same decay" );
	world::world_start ( open );
	spatial_box ( open, lathe::SURFACE_STONE, false );
	play::walls_build ( between, open );
	tally = play::echo_tally ( );
	play::echoes_trace ( between, { 0.0f, 0.0f, 0.0f }, 4096, turn, tally );
	facts = play::echoes_sum ( tally, play::air ( ) );
	report.expect ( facts.decay [ 1 ] < 1.2f && facts.level < 0.0f, "without its roof it rings for less than a quarter as long and below the source" );

	world::world field;

	world::world_start ( field );
	play::walls_build ( between, field );
	report.expect ( !play::echoes_sum ( play::echo_tally ( ), play::air ( ) ).any && play::echoes_bake ( between, { 0.0, 0.0, 0.0 }, play::air ( ) ).level == -60.0f, "and an open field does not echo" );

}

void tests::spatial_echoes_turn_on_a_room ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-echoes", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::sound_3d emitter;
	lathe::echoes_3d echoes;
	world::store_handle clip;
	const stock::vector3d place = { 2.0, 0.0, 0.0 };
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, clip, "hum.wav" );
	stock::bytes_copy ( &emitter.clip, &clip, 8 );
	echoes.mode = lathe::ECHOES_LIVE;
	spatial_box ( game, lathe::SURFACE_STONE, true );

	world::entity hum = world::world_create ( game );
	world::entity room = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, hum, game.types.position ), &place, 24 );
	stock::bytes_copy ( world::world_add ( game, hum, game.types.sound_3d ), &emitter, sizeof ( emitter ) );

	auto tail = [ & ] ( ) {

		for ( int32_t i = 0; i < 40; i++ ) {

			play::hearing_update ( state, game, 0.025 );
			hearing_energy ( state, left, right );

		}

		emitter.playing = false;
		stock::bytes_copy ( world::world_write ( game, hum, game.types.sound_3d ), &emitter, sizeof ( emitter ) );

		for ( int32_t i = 0; i < 8; i++ ) {

			play::hearing_update ( state, game, 0.025 );
			hearing_energy ( state, left, right );

		}

		emitter.playing = true;
		stock::bytes_copy ( world::world_write ( game, hum, game.types.sound_3d ), &emitter, sizeof ( emitter ) );

		return left + right;

	};

	report.expect ( tail ( ) == 0.0f, "in a scene without echoes_3d a sound ends when it stops" );
	stock::bytes_copy ( world::world_add ( game, room, game.types.echoes_3d ), &echoes, sizeof ( echoes ) );
	report.expect ( tail ( ) > 1.0f, "with it, live, the stone room goes on ringing" );

	float whole = left + right;

	emitter.echoes = 0.5f;
	stock::bytes_copy ( world::world_write ( game, hum, game.types.sound_3d ), &emitter, sizeof ( emitter ) );

	for ( int32_t i = 0; i < 1200; i++ )
		hearing_energy ( state, left, right );

	report.expect ( tail ( ) < whole * 0.5f, "a sound that gives it half as much leaves less behind" );
	echoes.mode = lathe::ECHOES_BAKED;
	stock::bytes_copy ( world::world_write ( game, room, game.types.echoes_3d ), &echoes, sizeof ( echoes ) );
	play::hearing_update ( state, game, 0.025 );
	report.expect ( !state.room.now.any, "baked, a scene with no points is silent" );

	lathe::echo_point_3d near;
	lathe::echo_point_3d far;
	const stock::vector3d beside = { 1.0, 0.0, 0.0 };
	const stock::vector3d outside = { 30.0, 0.0, 0.0 };
	world::entity one = world::world_create ( game );
	world::entity two = world::world_create ( game );

	near.middle = 2.0f;
	near.baked = true;
	far.middle = 9.0f;
	far.baked = true;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), &beside, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.echo_point_3d ), &near, sizeof ( near ) );
	stock::bytes_copy ( world::world_add ( game, two, game.types.position ), &outside, 24 );
	stock::bytes_copy ( world::world_add ( game, two, game.types.echo_point_3d ), &far, sizeof ( far ) );
	play::hearing_update ( state, game, 0.025 );
	report.close ( state.room.now.decay [ 1 ], 2.0, 0.001, "and with two, the one in the room counts, not the one behind its wall" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::spatial_echo_points_bake_in_the_editor ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	lathe::echo_point_3d point;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	spatial_box ( bench.game, lathe::SURFACE_WOOD, true );
	report.expect ( !workshop::actions_command ( registry, at, "echoes_bake" ).fine, "with no echo point there is nothing to bake" );

	workshop::action_result first = workshop::actions_command ( registry, at, "echo_point_create" );
	workshop::action_result second = workshop::actions_command ( registry, at, "echo_point_create" );
	world::entity one = workshop::journal_entity ( bench.doc, workshop::actions_id ( first.value.get ( ) ) );
	world::entity two = workshop::journal_entity ( bench.doc, workshop::actions_id ( second.value.get ( ) ) );

	report.expect ( first.fine && world::world_has ( bench.game, one, bench.game.types.echo_point_3d ) && world::world_has ( bench.game, one, bench.game.types.echoes_3d ), "the first echo point turns the scene's echoes on" );
	report.expect ( second.fine && world::world_has ( bench.game, two, bench.game.types.echo_point_3d ) && !world::world_has ( bench.game, two, bench.game.types.echoes_3d ), "and the next one only adds a point" );

	int32_t steps = bench.doc.at;
	workshop::action_result baked = workshop::actions_command ( registry, at, "echoes_bake" );

	stock::bytes_copy ( &point, world::world_read ( bench.game, one, bench.game.types.echo_point_3d ), sizeof ( point ) );
	report.expect ( baked.fine && baked.message == "baked 2 echo points" && bench.doc.at == steps + 1, "baking fills every point as one step" );
	report.close ( point.middle, 1.479, 0.12, "a room 10 by 6 by 4 meters lined with wood rings for 1.5 seconds" );
	workshop::actions_command ( registry, at, "edit_undo" );
	stock::bytes_copy ( &point, world::world_read ( bench.game, one, bench.game.types.echo_point_3d ), sizeof ( point ) );
	report.expect ( !point.baked && point.level == -60.0f, "and undoing it leaves the points unbaked" );

}

void tests::spatial_ambience_shares_by_priority ( check& report ) {

	lathe::ambience_3d one;
	stock::list < play::ambience_place > places;

	report.close ( play::ambience_inside ( one, { 4.9f, 0.0f, 0.0f } ), 1.0, 0.0, "inside its box a place is heard in full" );
	report.close ( play::ambience_inside ( one, { 6.5f, 0.0f, 0.0f } ), 0.5, 1e-6, "halfway over its edge of 3 meters, at a half" );
	report.close ( play::ambience_inside ( one, { 6.2f, 3.6f, 0.0f } ), 1.0 / 3.0, 1e-5, "past a corner the distance is to the corner: 1.2 and 1.6 make 2" );
	one.shape = lathe::AMBIENCE_BALL;
	report.close ( play::ambience_inside ( one, { 0.0f, 0.0f, 8.0f } ), 0.0, 1e-6, "a ball 10 meters wide ends 3 meters past its 5" );
	places.resize ( 4 );
	places [ 0 ].settings.priority = 2;
	places [ 0 ].inside = 0.25f;
	places [ 1 ].settings.priority = 1;
	places [ 1 ].inside = 1.0f;
	places [ 2 ].settings.priority = 1;
	places [ 2 ].inside = 0.5f;
	places [ 3 ].inside = 1.0f;
	play::ambience_share ( places );
	report.close ( places [ 0 ].share, 0.25, 1e-6, "the highest priority takes what it covers" );
	report.close ( places [ 1 ].share, 0.5, 1e-6, "two equal ones split the rest by how far in the listener is" );
	report.close ( places [ 2 ].share, 0.25, 1e-6, "two to one" );
	report.close ( places [ 3 ].share, 0.0, 1e-6, "and nothing is left for the lowest" );

}

void tests::spatial_ambience_fades_from_place_to_place ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-ambience", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "wind.wav" ) );
	hearing_tone_file ( stock::path_join ( root, "bird.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::ambience_3d place;
	lathe::ambience_layer_3d bed;
	lathe::ambience_layer_3d shot;
	lathe::listener_3d ears;
	world::store_handle wind;
	world::store_handle bird;
	stock::vector3d here;
	const stock::vector3d away = { 50.0, 0.0, 0.0 };

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, wind, "wind.wav" );
	world::store_text_set ( game.data, bird, "bird.wav" );
	stock::bytes_copy ( &bed.clip, &wind, 8 );
	stock::bytes_copy ( &shot.clip, &bird, 8 );
	shot.kind = lathe::AMBIENCE_SHOT;
	shot.every_least = 1.0f;
	shot.every_most = 3.0f;

	world::entity ear = world::world_create ( game );
	world::entity garden = world::world_create ( game );
	world::entity birds = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, ear, game.types.position ), &here, 24 );
	stock::bytes_copy ( world::world_add ( game, ear, game.types.listener_3d ), &ears, sizeof ( ears ) );
	stock::bytes_copy ( world::world_add ( game, garden, game.types.position ), &here, 24 );
	stock::bytes_copy ( world::world_add ( game, garden, game.types.ambience_3d ), &place, sizeof ( place ) );
	stock::bytes_copy ( world::world_add ( game, garden, game.types.ambience_layer_3d ), &bed, sizeof ( bed ) );
	stock::bytes_copy ( world::world_add ( game, birds, game.types.ambience_layer_3d ), &shot, sizeof ( shot ) );
	world::hierarchy_set_parent ( game, birds, garden, 0 );

	auto run = [ & ] ( double seconds ) {

		for ( int32_t i = 0; i < static_cast < int32_t > ( seconds * 50.0 + 0.5 ); i++ )
			play::hearing_tick ( state, game, 0.02 );

	};

	run ( 1.0 );
	report.expect ( state.places.beds.count ( ) == 1, "standing in it, a place plays its bed" );
	report.close ( state.places.beds [ 0 ].level, 0.5, 0.01, "halfway up after one of its two seconds" );
	run ( 59.0 );
	report.close ( state.places.beds [ 0 ].level, 1.0, 1e-5, "then all the way" );
	report.expect ( state.played >= 19 && state.played <= 61, "and in a minute its bird sings every one to three seconds" );

	sound::voice_id voice = state.places.beds [ 0 ].track->voice;
	int32_t sung = state.played;

	world::hierarchy_destroy_tree ( game, garden );
	run ( 0.5 );
	garden = world::world_create ( game );
	wind = world::store_handle ( );
	world::store_text_set ( game.data, wind, "wind.wav" );
	stock::bytes_copy ( &bed.clip, &wind, 8 );
	stock::bytes_copy ( world::world_add ( game, garden, game.types.position ), &here, 24 );
	stock::bytes_copy ( world::world_add ( game, garden, game.types.ambience_3d ), &place, sizeof ( place ) );
	stock::bytes_copy ( world::world_add ( game, garden, game.types.ambience_layer_3d ), &bed, sizeof ( bed ) );
	run ( 2.0 );
	report.expect ( state.places.beds.count ( ) == 1 && state.places.beds [ 0 ].track->voice.slot == voice.slot && state.places.beds [ 0 ].track->voice.generation == voice.generation, "a scene that loads with the same bed goes on with it, not from its start" );
	report.expect ( state.played == sung, "and what is gone is silent" );
	stock::bytes_copy ( world::world_write ( game, ear, game.types.position ), &away, 24 );
	run ( 1.0 );
	report.close ( state.places.beds [ 0 ].level, 0.5, 0.01, "walking out, it fades as it came" );
	run ( 1.2 );
	report.expect ( state.places.beds.empty ( ), "and stops when it cannot be heard" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::spatial_tests ( suite& into ) {

	into.add ( "spatial_bands_sum_to_the_whole", spatial_bands_sum_to_the_whole );
	into.add ( "spatial_air_dulls_far_sounds", spatial_air_dulls_far_sounds );
	into.add ( "spatial_walls_lose_by_weight", spatial_walls_lose_by_weight );
	into.add ( "spatial_walls_count_every_part_of_a_body_and_of_a_ship", spatial_walls_count_every_part_of_a_body_and_of_a_ship );
	into.add ( "spatial_walls_muffle_an_emitter", spatial_walls_muffle_an_emitter );
	into.add ( "spatial_paths_bend_round_a_corner", spatial_paths_bend_round_a_corner );
	into.add ( "spatial_paths_follow_a_door", spatial_paths_follow_a_door );
	into.add ( "spatial_echoes_match_a_known_room", spatial_echoes_match_a_known_room );
	into.add ( "spatial_echoes_turn_on_a_room", spatial_echoes_turn_on_a_room );
	into.add ( "spatial_ambience_shares_by_priority", spatial_ambience_shares_by_priority );
	into.add ( "spatial_ambience_fades_from_place_to_place", spatial_ambience_fades_from_place_to_place );
	into.add ( "spatial_echo_points_bake_in_the_editor", spatial_echo_points_bake_in_the_editor );

}