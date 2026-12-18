#include "samples/ember/pilot/pilot.h"
#include "stock/math/scalar/scalar.h"

ember::arena_input ember::pilot_choose ( const arena& state ) {

	arena_input chosen;

	if ( state.over )
		return chosen;

	const arena_body& player = state.player;
	float want_x = 0.0f;
	float want_y = 0.0f;
	float nearest = 1e30f;

	for ( const arena_spark& spark : state.sparks ) {

		if ( !spark.live )
			continue;

		float dx = spark.at.x - player.x;
		float dy = spark.at.y - player.y;
		float far = stock::sqrt ( dx * dx + dy * dy );

		for ( const arena_drifter& drifter : state.drifters ) {

			if ( !drifter.live )
				continue;

			float ox = spark.at.x - drifter.at.x;
			float oy = spark.at.y - drifter.at.y;

			if ( ox * ox + oy * oy < ( drifter.radius + 40.0f ) * ( drifter.radius + 40.0f ) )
				far += 160.0f;

		}

		if ( far < nearest && far > 0.001f ) {

			nearest = far;
			want_x = dx;
			want_y = dy;

		}

	}

	float length = stock::sqrt ( want_x * want_x + want_y * want_y );

	if ( length > 0.001f ) {

		want_x /= length;
		want_y /= length;

	}

	float away_x = 0.0f;
	float away_y = 0.0f;
	float closest = 1e30f;
	float closing = 0.0f;
	float step = 1.0f / static_cast < float > ( ARENA_RATE );

	for ( const arena_drifter& drifter : state.drifters ) {

		if ( !drifter.live || drifter.age < ARENA_WAKE_TICKS - 20 )
			continue;

		float ahead_x = drifter.at.x + drifter.at.vx * step * PILOT_LOOK_AHEAD;
		float ahead_y = drifter.at.y + drifter.at.vy * step * PILOT_LOOK_AHEAD;
		float dx = player.x - ahead_x;
		float dy = player.y - ahead_y;
		float far = stock::sqrt ( dx * dx + dy * dy );
		float gap = far - drifter.radius - ARENA_PLAYER_RADIUS;

		if ( gap < closest ) {

			closest = gap;

			float nx = player.x - drifter.at.x;
			float ny = player.y - drifter.at.y;
			float now = stock::sqrt ( nx * nx + ny * ny );

			closing = now > 0.001f ? -( ( player.vx - drifter.at.vx ) * nx + ( player.vy - drifter.at.vy ) * ny ) / now : 0.0f;

		}

		if ( gap < PILOT_DANGER && far > 0.001f ) {

			float weight = ( PILOT_DANGER - stock::max ( gap, 0.0f ) ) / PILOT_DANGER;

			away_x += dx / far * weight * weight * 3.0f;
			away_y += dy / far * weight * weight * 3.0f;

		}

	}

	const float margin = 70.0f;

	if ( player.x < margin )
		away_x += ( margin - player.x ) / margin;

	if ( player.x > ARENA_WIDTH - margin )
		away_x -= ( player.x - ARENA_WIDTH + margin ) / margin;

	if ( player.y < margin )
		away_y += ( margin - player.y ) / margin;

	if ( player.y > ARENA_HEIGHT - margin )
		away_y -= ( player.y - ARENA_HEIGHT + margin ) / margin;

	float move_x = want_x + away_x;
	float move_y = want_y + away_y;
	float size = stock::sqrt ( move_x * move_x + move_y * move_y );

	if ( size > 0.001f ) {

		move_x /= size;
		move_y /= size;

	}

	chosen.move_x = pilot_axis ( move_x );
	chosen.move_y = pilot_axis ( move_y );

	bool ready = state.dash_wait == 0 && state.guard == 0 && state.heat > ARENA_DASH_COST * 3.0f && ( state.held & ARENA_BUTTON_DASH ) == 0;

	if ( ready && closest < 28.0f && closing > 60.0f )
		chosen.buttons |= ARENA_BUTTON_DASH;

	return chosen;

}

int8_t ember::pilot_axis ( float value ) {

	return static_cast < int8_t > ( stock::round ( stock::clamp ( value, -1.0f, 1.0f ) * 127.0f ) );

}