#include "input/moments/moments.h"
#include "stock/math/scalar/scalar.h"

void input::moments_state ( const device_frame& now, int64_t at, device_state& out ) {

	out = now;

	for ( int32_t i = now.changes.count - 1; i >= 0 && now.changes.window_length > 0 && now.changes.changes [ i ].time >= at; i-- )
		devices_apply ( out, now.changes.changes [ i ], false );

}

void input::moments_fill ( const action_map& map, action_player& player, const device_frame& now, const moment_rules& rules, double step, lathe::input& out ) {

	const change_log& log = now.changes;
	int64_t end = log.window_start + log.window_length;
	int32_t most = stock::clamp ( rules.most, 1, LATHE_INPUT_EVENTS );
	press_rules presses = actions_rules ( map );
	moment_walk walk;

	walk.map = &map;
	walk.player = &player;
	walk.step = step;
	walk.turned_at = log.window_start - MOMENTS_QUIET - 1;
	walk.start = log.window_start;
	walk.length = log.window_length;
	moments_state ( now, log.count > 0 ? log.changes [ 0 ].time : end, walk.state );
	moments_begin ( walk, out );

	for ( int32_t i = 0; i < log.count && log.changes [ i ].time < end; i++ ) {

		float fraction = moments_fraction ( log.changes [ i ].time, log.window_start, log.window_length );

		moments_due ( walk, log.changes [ i ].time + 1 );
		moments_steer ( walk, fraction );

		if ( log.changes [ i ].kind == change_kind::MOTION || log.changes [ i ].kind == change_kind::PAD_TURN || log.changes [ i ].kind == change_kind::DRAG )
			moments_turn ( walk, log.changes [ i ], log, fraction );
		else
			moments_change ( walk, log.changes [ i ], fraction );

	}

	moments_due ( walk, end );
	moments_steer ( walk, 1.0f );
	moments_end ( walk, out );

	out.aim = player.aim;
	out.lost = static_cast < uint32_t > ( log.lost );
	moments_keep ( walk.events, { rules.on, most, presses }, out );
	moments_path ( walk.path, walk.events, out, stock::min ( MOMENTS_TURNS, most - walk.events.count ( ) ) );
	moments_store ( walk.events, rules.on, out );

	int64_t length = static_cast < int64_t > ( step * 1.0e9 );

	pressing_refuse ( presses, player.watch, player.sampled, length, out );
	player.sampled += length;

}

void input::moments_fit ( lathe::input& of, const moment_rules& rules ) {

	stock::list < lathe::input_event > events;

	for ( uint32_t e = 0; e < of.event_count && e < LATHE_INPUT_EVENTS; e++ )
		events.push ( of.events [ e ] );

	moments_keep ( events, rules, of );
	moments_store ( events, rules.on, of );

}

void input::moments_keep ( stock::list < lathe::input_event >& events, const moment_rules& rules, lathe::input& of ) {

	int32_t first = 0;

	for ( int32_t i = 0; i < events.count ( ); i++ ) {

		lathe::input_event one = events [ i ];

		if ( one.fraction > 0.0f && ( one.action >= ACTIONS_BITS || ( rules.presses.whole >> one.action & 1u ) == 0 ) )
			continue;

		if ( one.fraction > 0.0f ) {

			one.fraction = 0.0f;
			one.move = first > 0 ? events [ first - 1 ].move : of.start_move;
			one.aim = first > 0 ? events [ first - 1 ].aim : of.start_aim;
			events.remove ( i );
			events.insert ( first, one );

		}

		first++;

	}

	of.lost += moments_limit ( events, stock::clamp ( rules.most, 1, LATHE_INPUT_EVENTS ) );

}

void input::moments_store ( const stock::list < lathe::input_event >& events, bool stamped, lathe::input& of ) {

	of.event_count = static_cast < uint32_t > ( events.count ( ) );
	of.pressed = 0;

	for ( int32_t e = 0; e < events.count ( ); e++ ) {

		of.events [ e ] = events [ e ];

		if ( events [ e ].down != 0 )
			of.pressed |= 1u << events [ e ].action;

	}

	if ( !stamped )
		moments_flatten ( of );

}

void input::moments_begin ( moment_walk& walk, lathe::input& out ) {

	const action_map& map = *walk.map;

	walk.down.fill ( map.actions.count ( ), false );
	walk.timings.fill ( map.actions.count ( ), action_timing ( ) );
	walk.move = out.move;
	walk.path.push ( { 0.0f, walk.player->aim } );
	out.start_aim = walk.player->aim;
	out.start_buttons = 0;

	for ( int32_t a = 0; a < map.actions.count ( ); a++ ) {

		const action& one = map.actions [ a ];
		const action_value& value = walk.player->values [ a ];
		bool steady = moments_steady ( one, value );
		float x = 0.0f;
		float y = 0.0f;
		bool raw = actions_raw ( map, *walk.player, a, walk.state, x, y );

		if ( one.target == action_target::MOVE && !steady )
			walk.move = { x, y };

		if ( one.kind != action_kind::BUTTON )
			continue;

		uint32_t bit = moments_bit ( one );
		bool before = value.released || ( value.held && !value.pressed );

		if ( !steady && moments_timed ( one ) ) {

			action_timing& timing = walk.timings [ a ];

			timing = value.before;
			out.start_buttons |= timing.held ? bit : 0u;

			if ( timing.held && one.tap > 0 )
				moments_press ( walk, a, false, 0.0f );

			timing.held = timing.held && one.tap == 0;

			if ( timing.held && one.way == action_way::PRESS && !actions_live ( one, *walk.player ) ) {

				timing.held = false;
				moments_press ( walk, a, false, 0.0f );

			}

			moments_time ( walk, a, raw, walk.start );

			continue;

		}

		walk.down [ a ] = steady ? value.held : raw;

		if ( before )
			out.start_buttons |= bit;

		if ( walk.down [ a ] != before )
			moments_press ( walk, a, !before, 0.0f );

	}

	for ( lathe::input_event& first : walk.events )
		first.move = walk.move;

	out.start_move = walk.move;

}

void input::moments_change ( moment_walk& walk, const device_change& one, float fraction ) {

	devices_apply ( walk.state, one, true );

	for ( int32_t a = 0; a < walk.map->actions.count ( ); a++ ) {

		const action& each = walk.map->actions [ a ];

		if ( each.kind != action_kind::BUTTON && each.target != action_target::MOVE )
			continue;

		float x = 0.0f;
		float y = 0.0f;
		bool raw = actions_raw ( *walk.map, *walk.player, a, walk.state, x, y );

		if ( moments_steady ( each, walk.player->values [ a ] ) )
			continue;

		if ( moments_timed ( each ) ) {

			moments_time ( walk, a, raw, stock::max ( one.time, walk.start ) );

		} else if ( each.kind == action_kind::BUTTON && raw != walk.down [ a ] ) {

			walk.down [ a ] = raw;
			moments_press ( walk, a, raw, fraction );

		} else if ( each.target == action_target::MOVE && ( x != walk.move.x || y != walk.move.y ) ) {

			walk.move = { x, y };
			moments_event ( walk, LATHE_INPUT_NO_ACTION, false, fraction );

		}

	}

}

void input::moments_time ( moment_walk& walk, int32_t action, bool raw, int64_t at ) {

	const input::action& one = walk.map->actions [ action ];
	action_timing& timing = walk.timings [ action ];
	bool was = timing.held;

	if ( raw == timing.raw )
		return;

	actions_time ( one, timing, raw, at );

	if ( timing.held != was )
		moments_press ( walk, action, timing.held, moments_fraction ( at, walk.start, walk.length ) );

}

void input::moments_due ( moment_walk& walk, int64_t until ) {

	for ( ;; ) {

		int64_t due = until;
		int32_t first = ACTIONS_NONE;

		for ( int32_t a = 0; a < walk.map->actions.count ( ); a++ ) {

			int64_t one = actions_due ( walk.map->actions [ a ], walk.timings [ a ] );

			if ( one >= due )
				continue;

			due = one;
			first = a;

		}

		if ( first == ACTIONS_NONE )
			return;

		float fraction = moments_fraction ( due, walk.start, walk.length );

		moments_steer ( walk, fraction );
		walk.timings [ first ].held = true;
		moments_press ( walk, first, true, fraction );

	}

}

void input::moments_end ( moment_walk& walk, lathe::input& out ) {

	for ( int32_t a = 0; a < walk.map->actions.count ( ); a++ ) {

		const action& one = walk.map->actions [ a ];
		action_value& value = walk.player->values [ a ];

		if ( one.kind != action_kind::BUTTON || !moments_timed ( one ) || moments_steady ( one, value ) )
			continue;

		value.timing = walk.timings [ a ];
		value.held = value.timing.held;
		value.pressed = value.held && !value.before.held;
		value.released = !value.held && value.before.held;
		out.buttons = value.held ? out.buttons | moments_bit ( one ) : out.buttons & ~moments_bit ( one );

	}

}

bool input::moments_timed ( const action& one ) {

	return one.hold > 0 || one.tap > 0 || one.way == action_way::PRESS;

}

void input::moments_steer ( moment_walk& walk, float fraction ) {

	float seconds = static_cast < float > ( static_cast < double > ( fraction - walk.reached ) * walk.step );
	lathe::vector2& aim = walk.player->aim;

	walk.reached = fraction;

	for ( int32_t a = 0; a < walk.map->actions.count ( ); a++ ) {

		const action& one = walk.map->actions [ a ];
		const action_value& value = walk.player->values [ a ];
		float x = value.x;
		float y = value.y;

		if ( one.target != action_target::LOOK || ( !moments_steady ( one, value ) && !actions_raw ( *walk.map, *walk.player, a, walk.state, x, y ) ) )
			continue;

		moments_aim ( aim, x * seconds, y * seconds );
		walk.path.push ( { fraction, aim } );

	}

}

void input::moments_turn ( moment_walk& walk, const device_change& one, const change_log& log, float fraction ) {

	lathe::vector2& aim = walk.player->aim;
	bind_source from = one.kind == change_kind::PAD_TURN ? bind_source::PAD_GYRO : one.kind == change_kind::DRAG ? bind_source::DRAG : bind_source::MOTION;

	for ( int32_t a = 0; a < walk.map->actions.count ( ); a++ ) {

		const action& each = walk.map->actions [ a ];

		if ( each.target != action_target::LOOK || !actions_live ( each, *walk.player ) )
			continue;

		for ( int32_t i = 0; i < each.bindings.count ( ); i++ ) {

			const binding& bound = each.bindings [ i ];

			if ( bound.source != from || ( bound.pad != ACTIONS_ANY_PAD && bound.pad != one.pad ) || ( walk.player->covered [ a ] >> i & 1u ) != 0 || !actions_chord_held ( bound, walk.state ) )
				continue;

			float still = moments_fraction ( one.time - MOMENTS_STILL, log.window_start, log.window_length );

			if ( one.time - walk.turned_at > MOMENTS_QUIET && still > walk.path.back ( ).fraction )
				walk.path.push ( { still, aim } );

			walk.turned_at = one.time;
			moments_aim ( aim, one.dx * bound.scale, ( bound.flip_y ? one.dy : -one.dy ) * bound.scale );
			walk.path.push ( { fraction, aim } );

		}

	}

}

void input::moments_aim ( lathe::vector2& aim, float yaw, float pitch ) {

	aim.x += yaw;
	aim.y = stock::clamp ( aim.y + pitch, -MOMENTS_PITCH, MOMENTS_PITCH );

	if ( aim.x < -LATHE_PI || aim.x >= LATHE_PI )
		aim.x = stock::wrap ( aim.x, -LATHE_PI, LATHE_PI );

}

uint32_t input::moments_bit ( const action& one ) {

	return one.target == action_target::BUTTON ? 1u << one.bit : 0u;

}

void input::moments_press ( moment_walk& walk, int32_t action, bool down, float fraction ) {

	const input::action& one = walk.map->actions [ action ];

	walk.player->values [ action ].presses += down ? 1u : 0u;

	if ( one.target == action_target::BUTTON )
		moments_event ( walk, static_cast < uint32_t > ( one.bit ), down, fraction );

}

void input::moments_event ( moment_walk& walk, uint32_t action, bool down, float fraction ) {

	lathe::input_event made;

	made.action = action;
	made.down = down ? 1u : 0u;
	made.fraction = fraction;
	made.move = walk.move;
	made.aim = walk.player->aim;

	int32_t at = walk.events.count ( );

	while ( at > 0 && walk.events [ at - 1 ].fraction > fraction )
		at--;

	walk.events.insert ( at, made );

}

bool input::moments_steady ( const action& one, const action_value& value ) {

	return ( one.whole && one.kind != action_kind::BUTTON ) || value.forced;

}

uint32_t input::moments_limit ( stock::list < lathe::input_event >& events, int32_t most ) {

	uint32_t lost = 0;

	while ( events.count ( ) > most ) {

		int32_t from = -1;
		int32_t to = -1;
		float shortest = 2.0f;

		for ( int32_t i = 0; i + 1 < events.count ( ); i++ ) {

			float lasted = events [ i + 1 ].fraction - events [ i ].fraction;

			if ( events [ i ].action != LATHE_INPUT_NO_ACTION || lasted >= shortest )
				continue;

			from = i;
			shortest = lasted;

		}

		for ( int32_t i = 0; i < events.count ( ) && ( from < 0 || to >= 0 ); i++ ) {

			int32_t later = i + 1;

			while ( later < events.count ( ) && events [ later ].action != events [ i ].action )
				later++;

			if ( later == events.count ( ) || events [ later ].fraction - events [ i ].fraction >= shortest )
				continue;

			from = i;
			to = later;
			shortest = events [ later ].fraction - events [ i ].fraction;

		}

		if ( to >= 0 ) {

			events.remove ( to );
			lost++;

		}

		events.remove ( from >= 0 ? from : events.count ( ) - 1 );
		lost++;

	}

	return lost;

}

void input::moments_path ( const stock::list < aim_sample >& path, stock::list < lathe::input_event >& events, const lathe::input& ends, int32_t most ) {

	for ( int32_t added = 0; added < most; added++ ) {

		int32_t next = 0;
		int32_t place = 0;
		float furthest = MOMENTS_TURN_LEAST;
		const aim_sample* taken = nullptr;

		for ( const aim_sample& one : path ) {

			while ( next < events.count ( ) && events [ next ].fraction <= one.fraction )
				next++;

			float from = next > 0 ? events [ next - 1 ].fraction : 0.0f;
			float to = next < events.count ( ) ? events [ next ].fraction : 1.0f;
			lathe::vector2 first = next > 0 ? events [ next - 1 ].aim : ends.start_aim;
			lathe::vector2 last = next < events.count ( ) ? events [ next ].aim : ends.aim;
			float part = to > from ? ( one.fraction - from ) / ( to - from ) : 0.0f;
			float off_x = lathe::turn_between ( first.x + lathe::turn_between ( first.x, last.x ) * part, one.aim.x );
			float off_y = one.aim.y - first.y - ( last.y - first.y ) * part;
			float off = stock::max ( stock::abs ( off_x ), stock::abs ( off_y ) );

			if ( off <= furthest )
				continue;

			furthest = off;
			place = next;
			taken = &one;

		}

		if ( !taken )
			return;

		lathe::input_event made;

		made.action = LATHE_INPUT_NO_ACTION;
		made.fraction = taken->fraction;
		made.move = place > 0 ? events [ place - 1 ].move : ends.start_move;
		made.aim = taken->aim;
		events.insert ( place, made );

	}

}

void input::moments_flatten ( lathe::input& of ) {

	uint32_t kept = 0;

	for ( uint32_t e = 0; e < of.event_count; e++ ) {

		if ( of.events [ e ].action == LATHE_INPUT_NO_ACTION )
			continue;

		of.events [ kept ].action = of.events [ e ].action;
		of.events [ kept ].down = of.events [ e ].down;
		of.events [ kept ].fraction = 0.0f;
		of.events [ kept ].move = of.move;
		of.events [ kept ].aim = of.aim;
		kept++;

	}

	of.event_count = kept;
	of.start_move = of.move;
	of.start_aim = of.aim;

}

void input::moments_plain ( lathe::input& of ) {

	of.start_move = of.move;
	of.start_aim = of.aim;
	of.start_buttons = of.buttons & ~of.pressed;
	of.lost = 0;
	of.event_count = 0;

	for ( uint32_t bit = 0; bit < ACTIONS_BITS && of.event_count < LATHE_INPUT_EVENTS; bit++ ) {

		if ( ( of.pressed & ( 1u << bit ) ) == 0 )
			continue;

		lathe::input_event& made = of.events [ of.event_count++ ];

		made.action = bit;
		made.down = 1;
		made.fraction = 0.0f;
		made.move = of.move;
		made.aim = of.aim;

	}

	of.buttons |= of.pressed;

}

float input::moments_fraction ( int64_t time, int64_t start, int64_t length ) {

	if ( time <= start )
		return 0.0f;

	double part = stock::floor ( static_cast < double > ( time - start ) / static_cast < double > ( length ) * MOMENTS_ONE );

	return static_cast < float > ( stock::min ( part, MOMENTS_ONE - 1.0 ) / MOMENTS_ONE );

}