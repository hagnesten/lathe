#include "tests/subtick_tests/subtick_tests.h"
#include "input/moments/moments.h"
#include "input/maps/maps.h"
#include "net/prediction/inputs/inputs.h"
#include "net/prediction/rewinding/rewinding.h"
#include "play/session/session.h"
#include "play/bodies/bodies.h"
#include "world/replays/replays.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::subtick_events_land_in_their_ticks ( check& report ) {

	const char* text = "lathe actions 1\naction move stick move\naction fire button 0\naction jump button 1\nbind fire key \"J\"\nbind jump key \"Space\"\n";
	input::action_map map;
	stock::text why;

	if ( !report.expect ( input::maps_read ( text, stock::length ( text ), map, why ), why.get ( ) ) )
		return;

	input::change_log log;
	int64_t start = 1000000000ll;
	int32_t fire = static_cast < int32_t > ( input::devices_key_named ( "J" ) );
	int32_t jump = static_cast < int32_t > ( input::devices_key_named ( "Space" ) );
	input::device_change one;

	one.kind = input::change_kind::MOTION;
	one.time = start + SUBTICK_LENGTH / 10;
	one.dx = 3.0f;
	one.dy = -1.0f;
	input::stamps_add ( log, one );
	one.time = start + SUBTICK_LENGTH / 5;
	one.dx = 2.0f;
	one.dy = 0.5f;
	input::stamps_add ( log, one );
	one = input::device_change ( );
	one.kind = input::change_kind::KEY;
	one.code = fire;
	one.down = true;
	one.time = start + SUBTICK_LENGTH / 4;
	input::stamps_add ( log, one );
	one.down = false;
	one.time = start + SUBTICK_LENGTH + SUBTICK_LENGTH * 3 / 5;
	input::stamps_add ( log, one );
	one.code = jump;
	one.down = true;
	one.time = start + SUBTICK_LENGTH * 2 + SUBTICK_LENGTH * 9 / 10;
	input::stamps_add ( log, one );
	one.code = 9999;
	one.time = start + SUBTICK_LENGTH * 2 + SUBTICK_LENGTH / 2;
	input::stamps_add ( log, one );

	lathe::input ticks [ 3 ];

	for ( int32_t t = 0; t < 3; t++ ) {

		input::stamps_window ( log, start + t * SUBTICK_LENGTH, SUBTICK_LENGTH );
		input::moments_fill ( map, log, ticks [ t ] );
		input::stamps_prune ( log, start + ( t + 1 ) * SUBTICK_LENGTH );

	}

	report.expect ( ticks [ 0 ].event_count == 1 && ticks [ 0 ].events [ 0 ].action == 0 && ticks [ 0 ].events [ 0 ].down == 1 && ticks [ 0 ].events [ 0 ].fraction == 0.25f, "a press a quarter into the first tick lands there at 0.25, even when the ticks run in one batch" );
	report.expect ( ticks [ 0 ].events [ 0 ].look.x == 5.0f && ticks [ 0 ].events [ 0 ].look.y == -0.5f, "carrying the mouse movement from the tick's start to that moment" );
	report.expect ( ticks [ 1 ].event_count == 1 && ticks [ 1 ].events [ 0 ].down == 0 && stock::abs ( ticks [ 1 ].events [ 0 ].fraction - 0.6f ) < 1.0e-6f, "the release in the second tick at 0.6" );
	report.expect ( ticks [ 2 ].event_count == 1 && ticks [ 2 ].events [ 0 ].action == 1 && stock::abs ( ticks [ 2 ].events [ 0 ].fraction - 0.9f ) < 1.0e-6f, "the jump in the third at 0.9, and a key bound to nothing makes no event" );
	report.same ( log.count, 0, "and nothing is left over" );

	one.code = fire;
	one.down = true;
	one.time = start;
	input::stamps_add ( log, one );

	lathe::input late;

	input::stamps_window ( log, start + SUBTICK_LENGTH * 5, SUBTICK_LENGTH );
	input::moments_fill ( map, log, late );
	report.expect ( late.event_count == 1 && late.events [ 0 ].fraction == 0.0f, "a change that comes in after its tick ran lands at the start of the next one" );

}

void tests::play_ticks_fill_sub_tick_events ( check& report ) {

	world::world authored;
	play::play_state played;
	stock::list < code::module_entry > modules;
	const char* text = "lathe actions 1\naction fire button 0\nbind fire key \"J\"\n";
	stock::text why;

	played.aloud = false;
	world::world_start ( authored );

	if ( !report.expect ( play::play_start ( played, authored, modules ) && play::play_controls ( played, text, stock::length ( text ), why ), "a game starts with an action file" ) )
		return;

	input::device_frame frame;
	input::device_change one;
	int64_t start = 2000000000ll;

	one.kind = input::change_kind::KEY;
	one.code = static_cast < int32_t > ( input::devices_key_named ( "J" ) );
	one.down = true;
	one.time = start + SUBTICK_LENGTH * 37 / 100;
	input::stamps_add ( frame.changes, one );
	frame.keys [ one.code ] = true;
	input::stamps_window ( frame.changes, start, SUBTICK_LENGTH );
	play::play_tick ( played, &frame );

	lathe::input seen;

	stock::bytes_copy ( &seen, world::resource_read ( *played.in, played.in->types.input ), sizeof ( lathe::input ) );
	report.expect ( seen.event_count == 1 && stock::abs ( seen.events [ 0 ].fraction - 0.37f ) < 1.0e-6f && ( seen.buttons & 1u ) != 0, "the tick's input holds the press at 0.37 of the tick" );
	report.expect ( !played.past.inputs.empty ( ) && played.past.inputs.back ( ).event_count == 1, "and the rewind history keeps it" );

}

void tests::replays_keep_sub_tick_events ( check& report ) {

	world::world start;
	world::schedule plan;
	world::world_replay tape;
	lathe::input given;

	world::world_start ( start );
	world::resource_add ( start, start.types.input );
	report.expect ( world::replay_begin ( tape, start, start.types.input ), "a replay begins" );
	given.event_count = 1;
	given.events [ 0 ].action = 3;
	given.events [ 0 ].down = 1;
	given.events [ 0 ].fraction = 0.37f;
	given.events [ 0 ].look = { 1.5f, -2.0f };

	for ( int32_t t = 0; t < 4; t++ )
		world::replay_tick ( tape, start, plan, nullptr, &given );

	stock::list < uint8_t > bytes;
	world::world_replay loaded;

	world::replay_save ( tape, bytes );
	report.expect ( world::replay_load ( bytes.data ( ), bytes.count ( ), loaded ) && loaded.input_size == static_cast < int32_t > ( sizeof ( lathe::input ) ), "the tape stores the whole input, events included" );

	lathe::input back;

	if ( loaded.inputs.count ( ) >= static_cast < int32_t > ( sizeof ( lathe::input ) ) )
		stock::bytes_copy ( &back, loaded.inputs.data ( ), sizeof ( lathe::input ) );

	report.expect ( back.event_count == 1 && back.events [ 0 ].fraction == 0.37f && back.events [ 0 ].look.y == -2.0f, "and reads them back exactly" );

	world::world again;

	world::world_start ( again );
	report.expect ( world::replay_play ( loaded, again, plan, nullptr ).fine, "so the replay plays back to the same bits" );

}

void tests::input_commands_carry_sub_tick_events ( check& report ) {

	net::input_ring ring;
	net::input_command one;
	lathe::input given;
	stock::pack_writer out;

	net::inputs_start ( ring );
	given.buttons = 1;
	given.pressed = 1;
	given.event_count = 2;
	given.events [ 0 ].action = 0;
	given.events [ 0 ].down = 1;
	given.events [ 0 ].fraction = 0.37f;
	given.events [ 0 ].look = { 4.0f, -1.0f };
	given.events [ 1 ].action = 0;
	given.events [ 1 ].down = 0;
	given.events [ 1 ].fraction = 0.9f;
	one.tick = 50;
	stock::bytes_copy ( one.bytes, &given, sizeof ( lathe::input ) );
	net::inputs_put ( ring, one );
	net::inputs_write ( out, 1, 0, ring, 50, 2 );

	stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );
	net::input_message read;
	lathe::input back;

	report.expect ( net::inputs_read ( in, read ) && read.commands.count ( ) == 1, "a command with two events reads back" );

	if ( read.commands.count ( ) == 1 )
		stock::bytes_copy ( &back, read.commands [ 0 ].bytes, sizeof ( lathe::input ) );

	report.expect ( back.event_count == 2 && stock::abs ( back.events [ 0 ].fraction - 0.37f ) < 2.0e-5f && back.events [ 0 ].look.x == 4.0f && back.events [ 1 ].down == 0 && stock::abs ( back.events [ 1 ].fraction - 0.9f ) < 2.0e-5f, "with each event's action, edge, look intact and its fraction to a 65536th of the tick" );
	report.expect ( out.bytes.count ( ) < 80, stock::text ( stock::writer ( ).add ( "and only the events used are sent: " ).number ( out.bytes.count ( ) ).add ( " bytes" ).get ( ) ).get ( ) );

}

void tests::lag_compensation_rewinds_to_the_fraction ( check& report ) {

	world::world in;
	net::rewind_history history;

	world::world_start ( in );

	const int32_t made_types [ 4 ] = { in.types.position, in.types.rotation, in.types.collider_3d, in.types.net_entity };
	world::entity target = world::world_create_with ( in, made_types, 4 );
	world::entity shooter = world::world_create ( in );
	const float size [ 3 ] = { 1.0f, 2.0f, 1.0f };
	const float center [ 3 ] = { 0.0f, 1.0f, 0.0f };
	uint8_t* box = world::world_write ( in, target, in.types.collider_3d );

	stock::bytes_copy ( box + 4, size, 12 );
	stock::bytes_copy ( box + 24, center, 12 );
	net::rewind_start ( history, 32 );

	const double places [ 3 ] = { 0.0, 4.0, 8.0 };

	for ( int32_t t = 0; t < 3; t++ ) {

		const double place [ 3 ] = { places [ t ], 0.0, 0.0 };

		stock::bytes_copy ( world::world_write ( in, target, in.types.position ), place, 24 );
		net::rewind_record ( history, in, 10 + t );

	}

	const float from [ 3 ] = { 1.48f, 1.0f, -10.0f };
	const float toward [ 3 ] = { 0.0f, 0.0f, 1.0f };
	lathe::hit found;

	report.expect ( net::rewind_cast ( history, in, 10, 0.37, shooter, from, toward, 30.0f, 0xFFFFFFFFu, found ), "a shot at 0.37 of tick 10 hits the target where it was at that moment, 1.48 m along" );
	report.expect ( !net::rewind_cast ( history, in, 10, 0.0, shooter, from, toward, 30.0f, 0xFFFFFFFFu, found ), "the same shot at the tick's start misses it" );
	report.expect ( !play::bodies_ray ( in, false, from, toward, 30.0f, 0xFFFFFFFFu, shooter, found ), "and so does one at the present" );

	double now [ 3 ] = { };

	stock::bytes_copy ( now, world::world_read ( in, target, in.types.position ), 24 );
	report.expect ( now [ 0 ] == 8.0, "the target is back where it is after the cast" );

}

void tests::subtick_tests ( suite& into ) {

	into.add ( "subtick_events_land_in_their_ticks", subtick_events_land_in_their_ticks );
	into.add ( "play_ticks_fill_sub_tick_events", play_ticks_fill_sub_tick_events );
	into.add ( "replays_keep_sub_tick_events", replays_keep_sub_tick_events );
	into.add ( "input_commands_carry_sub_tick_events", input_commands_carry_sub_tick_events );
	into.add ( "lag_compensation_rewinds_to_the_fraction", lag_compensation_rewinds_to_the_fraction );

}