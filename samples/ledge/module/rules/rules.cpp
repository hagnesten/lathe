#include "rules/rules.h"

void ledge::rules_run ( lathe::query < lathe::position_2d&, lathe::rigid_body_2d&, lathe::sprite_2d&, hero& > heroes, lathe::rays sight, const lathe::input& given, const lathe::tick& now, tally& state ) {

	state.tick++;

	float move_x = state.done ? 0.0f : lathe::clamp ( given.move.x, -1.0f, 1.0f );
	float step = static_cast < float > ( now.step );
	bool pressed = ( given.pressed & LEDGE_BUTTON_JUMP ) != 0u;
	bool held = ( given.buttons & LEDGE_BUTTON_JUMP ) != 0u;

	for ( auto walk = heroes.begin ( ); walk != heroes.end ( ); ++walk ) {

		auto [ at, body, look, who ] = *walk;

		if ( !who.started ) {

			who.start_x = static_cast < float > ( at.value.x );
			who.start_y = static_cast < float > ( at.value.y );
			who.started = true;

		}

		if ( at.value.y < LEDGE_FALL ) {

			at.value.x = who.start_x;
			at.value.y = who.start_y;
			body.velocity = { 0.0f, 0.0f };

		}

		who.standing = body.velocity.y <= 0.01f && rules_ground ( sight, at.value.x, at.value.y, who, walk.id ( ) );
		who.air = who.standing ? 0 : lathe::min ( who.air + 1, LEDGE_AIR_MOST );
		who.buffered = pressed && !state.done ? LEDGE_BUFFER : lathe::max ( who.buffered - 1, 0 );

		float target = move_x * who.speed;
		float change = who.accel * step;
		float across = body.velocity.x;

		across = across < target ? lathe::min ( across + change, target ) : lathe::max ( across - change, target );
		body.velocity.x = across;

		if ( who.buffered > 0 && who.air <= LEDGE_COYOTE ) {

			body.velocity.y = who.jump;
			who.buffered = 0;
			who.air = LEDGE_COYOTE + 1;

		} else if ( !held && body.velocity.y > who.jump * LEDGE_CUT ) {

			body.velocity.y = who.jump * LEDGE_CUT;

		}

		if ( across < -0.1f )
			look.flip_x = true;
		else if ( across > 0.1f )
			look.flip_x = false;

		look.frame = !who.standing ? 3u : lathe::abs ( across ) > 0.5f ? 1u + static_cast < uint32_t > ( ( state.tick / 6 ) % 2 ) : 0u;

	}

}

bool ledge::rules_ground ( const lathe::rays& sight, double x, double y, const hero& who, lathe::entity self ) {

	for ( int32_t side = 0; side < 2; side++ ) {

		float reach = who.half_width * ( side == 0 ? -0.8f : 0.8f );
		lathe::hit below;

		if ( sight.cast_2d ( { static_cast < float > ( x ) + reach, static_cast < float > ( y ) }, { 0.0f, -1.0f }, who.half_height + LEDGE_FOOT, below, 0xFFFFFFFFu, self ) && below.normal.y > 0.5f )
			return true;

	}

	return false;

}

void ledge::rules_take ( lathe::query < const lathe::position_2d&, const hero& > heroes, lathe::query < const lathe::position_2d&, const coin& > coins, tally& state, lathe::commands make ) {

	for ( auto [ at, who ] : heroes ) {

		for ( auto walk = coins.begin ( ); walk != coins.end ( ); ++walk ) {

			auto [ place, worth ] = *walk;
			double dx = place.value.x - at.value.x;
			double dy = place.value.y - at.value.y;

			if ( dx * dx + dy * dy > LEDGE_REACH * LEDGE_REACH )
				continue;

			state.taken += worth.worth;
			make.destroy ( walk.id ( ) );

		}

	}

}

void ledge::rules_count ( lathe::query < const coin& > coins, tally& state ) {

	int32_t left = 0;

	for ( auto [ one ] : coins )
		left += one.worth > 0 ? 1 : 0;

	state.left = left;

	if ( left == 0 && state.taken > 0 && !state.done ) {

		state.done = true;
		state.done_tick = state.tick;

	}

}

void ledge::rules_follow ( lathe::query < lathe::position_2d&, const follow& > cameras, lathe::query < const lathe::position_2d&, const lathe::sprite_2d&, const hero& > heroes, const lathe::tick& now ) {

	for ( auto [ eye, keep ] : cameras ) {

		for ( auto [ at, look, who ] : heroes ) {

			double want_x = at.value.x + ( look.flip_x ? -keep.ahead : keep.ahead );
			double want_y = at.value.y + 1.0 > keep.low ? at.value.y + 1.0 : static_cast < double > ( keep.low );
			double share = static_cast < double > ( lathe::min ( 1.0f, keep.rate * static_cast < float > ( now.step ) ) );

			eye.value.x += ( want_x - eye.value.x ) * share;
			eye.value.y += ( want_y - eye.value.y ) * share;

			if ( eye.value.x < keep.left )
				eye.value.x = keep.left;

			if ( eye.value.x > keep.right )
				eye.value.x = keep.right;

		}

	}

}