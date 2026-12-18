#include "play/session/session.h"
#include "world/binary/binary.h"
#include "world/resources/resources.h"
#include "input/maps/maps.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

play::play_state::~play_state ( ) {

	play_stop ( *this );

}

bool play::play_start ( play_state& state, const world::world& authored, const stock::list < code::module_entry >& modules ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	play_stop ( state );
	state.in = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::world_start ( *state.in );
	state.plan = world::schedule ( );
	code::module_host_start ( state.host, *state.in, state.plan );

	for ( code::module_entry entry : modules ) {

		if ( !code::module_register ( state.host, entry, why ) ) {

			state.problem = why;
			play_stop ( state );

			return false;

		}

	}

	world::binary_write ( authored, bytes );

	if ( !world::binary_read ( *state.in, bytes.data ( ), bytes.count ( ), why ) || !world::schedule_build ( state.plan ) ) {

		state.problem = why.empty ( ) ? state.plan.problem : why;
		play_stop ( state );

		return false;

	}

	lathe::tick step;

	step.step = PLAY_STEP;
	stock::bytes_copy ( world::resource_add ( *state.in, world::types_find ( state.in->types, "tick" ) ), &step, sizeof ( lathe::tick ) );
	state.playing = true;
	state.paused = false;
	state.ticks = 0;
	state.problem = stock::text ( );

	if ( state.controlled )
		input::actions_start ( state.controls, state.player );

	return true;

}

bool play::play_controls ( play_state& state, const char* text, int32_t size, stock::text& why ) {

	input::action_map read;

	if ( !input::maps_read ( text, size, read, why ) )
		return false;

	state.controls = stock::move ( read );
	state.controlled = true;
	input::actions_start ( state.controls, state.player );

	return true;

}

bool play::play_tick ( play_state& state, const input::device_frame* now ) {

	if ( !state.playing || !state.in )
		return false;

	uint8_t* step = world::resource_add ( *state.in, world::types_find ( state.in->types, "tick" ) );

	if ( step ) {

		int64_t number = state.ticks + 1;

		stock::bytes_copy ( step + 8, &number, 8 );

	}

	if ( state.controlled ) {

		input::device_frame idle;
		lathe::input given;
		uint8_t* place = world::resource_add ( *state.in, world::types_find ( state.in->types, "input" ) );

		input::actions_sample ( state.controls, state.player, now ? *now : idle );
		play_apply_holds ( state );
		input::actions_fill ( state.controls, state.player, given );

		if ( place )
			stock::bytes_copy ( place, &given, sizeof ( lathe::input ) );

	}

	if ( !world::schedule_run_phase ( state.plan, *state.in, world::phase::INPUT, nullptr ) || !world::schedule_tick ( state.plan, *state.in, nullptr ) ) {

		state.problem = state.plan.problem;

		return false;

	}

	state.ticks++;

	return true;

}

bool play::play_hold_action ( play_state& state, const char* name, int32_t ticks, float x, float y, stock::text& why ) {

	if ( !state.controlled ) {

		why = stock::text ( "the game has no action file, so it has no actions to hold" );

		return false;

	}

	int32_t found = input::actions_find ( state.controls, name );

	if ( found == ACTIONS_NONE ) {

		why = stock::text ( stock::writer ( ).add ( "the action file has no action named " ).add ( name ).get ( ) );

		return false;

	}

	play_hold made;

	made.action = found;
	made.until = state.ticks + ( ticks > 0 ? ticks : 1 );
	made.x = x;
	made.y = y;
	state.holds.push ( made );

	return true;

}

void play::play_apply_holds ( play_state& state ) {

	for ( int32_t h = 0; h < state.holds.count ( ); h++ ) {

		play_hold& one = state.holds [ h ];

		if ( state.ticks >= one.until || one.action < 0 || one.action >= state.player.values.count ( ) )
			continue;

		input::action_value& value = state.player.values [ one.action ];

		value.pressed = value.pressed || !one.started;
		value.held = true;
		value.released = false;
		value.raw = true;
		value.x = one.x;
		value.y = one.y;
		one.started = true;

	}

	stock::list < play_hold > kept;

	for ( const play_hold& one : state.holds )
		if ( state.ticks + 1 < one.until )
			kept.push ( one );

	state.holds = stock::move ( kept );

}

void play::play_draw ( world::world& in, world::schedule& plan, code::module_host& host, code::live_screen& screen, graphics::canvas& paint, float x, float y, float width, float height, double time ) {

	if ( !plan.built )
		return;

	uint8_t* seen = world::resource_add ( in, world::types_find ( in.types, "view" ) );
	lathe::view facts;
	const float shift [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, x, y };

	facts.width = static_cast < int32_t > ( width );
	facts.height = static_cast < int32_t > ( height );
	facts.blend = 1.0f;
	facts.time = time;

	if ( seen )
		stock::bytes_copy ( seen, &facts, sizeof ( lathe::view ) );

	screen.paint = &paint;
	code::screen_output ( screen, host.output );
	graphics::canvas_transform_push ( paint, shift );
	world::schedule_run_phase ( plan, in, world::phase::FRAME, nullptr );
	world::schedule_run_phase ( plan, in, world::phase::DRAW, nullptr );
	graphics::canvas_transform_pop ( paint );

}

void play::play_stop ( play_state& state ) {

	code::module_host_stop ( state.host );
	state.plan = world::schedule ( );

	if ( state.in )
		stock::destroy ( state.in );

	state.in = nullptr;
	state.playing = false;
	state.paused = false;
	state.holds.clear ( );

}