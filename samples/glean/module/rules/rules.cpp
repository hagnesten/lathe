#include "rules/rules.h"

void glean::rules_move ( lathe::query < lathe::position&, const lathe::scale&, const player& > players, lathe::query < const lathe::position&, const lathe::scale&, const wall& > walls, const lathe::input& given, const lathe::tick& now, tally& state ) {

	state.tick++;

	if ( state.done )
		return;

	float move_x = lathe::clamp ( given.move.x, -1.0f, 1.0f );
	float move_y = -lathe::clamp ( given.move.y, -1.0f, 1.0f );
	float length = lathe::sqrt ( move_x * move_x + move_y * move_y );

	if ( length > 1.0f ) {

		move_x /= length;
		move_y /= length;

	}

	for ( auto [ at, size, who ] : players ) {

		float radius = lathe::abs ( size.value.x ) * 0.5f;
		double step_x = static_cast < double > ( move_x * who.speed ) * now.step;
		double step_y = static_cast < double > ( move_y * who.speed ) * now.step;

		if ( !rules_blocked ( walls, at.value.x + step_x, at.value.y, radius ) )
			at.value.x += step_x;

		if ( !rules_blocked ( walls, at.value.x, at.value.y + step_y, radius ) )
			at.value.y += step_y;

	}

}

void glean::rules_take ( lathe::query < const lathe::position&, const lathe::scale&, const player& > players, lathe::query < const lathe::position&, const lathe::scale&, const coin& > coins, tally& state, lathe::commands make ) {

	for ( auto [ at, size, who ] : players ) {

		float reach = lathe::abs ( size.value.x ) * 0.5f;

		for ( auto walk = coins.begin ( ); walk != coins.end ( ); ++walk ) {

			auto [ place, coin_size, worth ] = *walk;
			double dx = place.value.x - at.value.x;
			double dy = place.value.y - at.value.y;
			double near = static_cast < double > ( reach + lathe::abs ( coin_size.value.x ) * 0.5f );

			if ( dx * dx + dy * dy > near * near )
				continue;

			state.taken += worth.worth;
			make.destroy ( walk.id ( ) );

		}

	}

}

void glean::rules_count ( lathe::query < const coin& > coins, tally& state ) {

	int32_t left = 0;

	for ( auto [ one ] : coins )
		left += one.worth > 0 ? 1 : 0;

	state.left = left;

	if ( left == 0 && state.taken > 0 && !state.done ) {

		state.done = true;
		state.done_tick = state.tick;

	}

}

bool glean::rules_blocked ( lathe::query < const lathe::position&, const lathe::scale&, const wall& >& walls, double x, double y, float radius ) {

	for ( auto [ place, size, solid ] : walls ) {

		double half_x = static_cast < double > ( lathe::abs ( size.value.x ) ) * 0.5;
		double half_y = static_cast < double > ( lathe::abs ( size.value.y ) ) * 0.5;
		double near_x = rules_clamp ( x, place.value.x - half_x, place.value.x + half_x );
		double near_y = rules_clamp ( y, place.value.y - half_y, place.value.y + half_y );
		double dx = x - near_x;
		double dy = y - near_y;
		double reach = static_cast < double > ( radius - solid.give );

		if ( dx * dx + dy * dy < reach * reach )
			return true;

	}

	return false;

}

double glean::rules_clamp ( double value, double low, double high ) {

	return value < low ? low : value > high ? high : value;

}