#include "input/moments/moments.h"

void input::moments_fill ( const action_map& map, const change_log& log, lathe::input& out ) {

	out.event_count = 0;

	if ( log.window_length <= 0 )
		return;

	int64_t end = log.window_start + log.window_length;
	float look_x = 0.0f;
	float look_y = 0.0f;

	for ( int32_t i = 0; i < log.count && log.changes [ i ].time < end; i++ ) {

		const device_change& one = log.changes [ i ];

		if ( one.kind == change_kind::MOTION ) {

			look_x += one.dx;
			look_y += one.dy;

			continue;

		}

		for ( const action& each : map.actions ) {

			if ( each.kind != action_kind::BUTTON || each.bit < 0 || each.bit >= ACTIONS_BITS || out.event_count >= LATHE_INPUT_EVENTS )
				continue;

			bool matched = false;

			for ( const binding& bound : each.bindings )
				matched = matched || moments_bound ( bound, one );

			if ( !matched )
				continue;

			lathe::input_event& made = out.events [ out.event_count++ ];

			made.action = static_cast < uint32_t > ( each.bit );
			made.down = one.down ? 1u : 0u;
			made.fraction = moments_fraction ( one.time, log.window_start, log.window_length );
			made.look = { look_x, look_y };

		}

	}

}

bool input::moments_bound ( const binding& bound, const device_change& one ) {

	if ( bound.chorded )
		return false;

	if ( one.kind == change_kind::KEY && bound.source == bind_source::KEY )
		return bound.codes [ 0 ] == one.code;

	if ( one.kind == change_kind::MOUSE && bound.source == bind_source::MOUSE )
		return bound.codes [ 0 ] == one.code;

	return false;

}

float input::moments_fraction ( int64_t time, int64_t start, int64_t length ) {

	if ( length <= 0 || time <= start )
		return 0.0f;

	double part = static_cast < double > ( time - start ) / static_cast < double > ( length );

	return part >= 1.0 ? 1.0f : static_cast < float > ( part );

}