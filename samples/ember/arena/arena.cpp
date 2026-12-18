#include "samples/ember/arena/arena.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void ember::arena_start ( arena& into, uint64_t seed ) {

	into = arena ( );
	into.random = stock::random_seeded ( seed, 0x454D424552ull );
	into.player.x = ARENA_WIDTH * 0.5f;
	into.player.y = ARENA_HEIGHT * 0.5f;
	arena_remember ( into.player );
	arena_refill ( into );

	for ( arena_drifter& drifter : into.drifters )
		if ( drifter.live )
			drifter.age = ARENA_WAKE_TICKS / 2;

}

void ember::arena_step ( arena& state, const arena_input& given ) {

	state.events = 0;
	state.tick++;
	arena_remember ( state.player );

	for ( arena_spark& spark : state.sparks )
		arena_remember ( spark.at );

	for ( arena_drifter& drifter : state.drifters )
		arena_remember ( drifter.at );

	for ( arena_mote& mote : state.motes )
		arena_remember ( mote.at );

	float move_x = stock::clamp ( static_cast < float > ( given.move_x ) / 127.0f, -1.0f, 1.0f );
	float move_y = stock::clamp ( static_cast < float > ( given.move_y ) / 127.0f, -1.0f, 1.0f );
	float length = stock::sqrt ( move_x * move_x + move_y * move_y );

	if ( length > 1.0f ) {

		move_x /= length;
		move_y /= length;

	}

	bool pressed = ( given.buttons & ARENA_BUTTON_DASH ) != 0 && ( state.held & ARENA_BUTTON_DASH ) == 0;

	state.held = given.buttons;

	if ( !state.over ) {

		arena_move_player ( state, move_x, move_y, pressed );
		state.heat -= arena_drain ( state );
		arena_take_sparks ( state );
		arena_meet_drifters ( state );

		if ( state.combo_left > 0 && --state.combo_left == 0 )
			state.combo = 0;

		if ( state.heat <= 0.0f ) {

			state.heat = 0.0f;
			state.over = true;
			state.over_tick = state.tick;
			state.events |= ARENA_EVENT_OVER;
			arena_burst ( state, state.player.x, state.player.y, 72, 460.0f, mote_tone::HEAT );

		}

	}

	arena_move_drifters ( state );

	for ( arena_spark& spark : state.sparks )
		if ( spark.live )
			spark.age++;

	arena_refill ( state );
	arena_move_motes ( state );

}

float ember::arena_drain ( const arena& state ) {

	return ( 2.0f + 0.4f * static_cast < float > ( state.level - 1 ) ) / static_cast < float > ( ARENA_RATE );

}

int32_t ember::arena_sparks_wanted ( const arena& state ) {

	return stock::min ( ARENA_SPARKS_MOST, 3 + ( state.level - 1 ) / 2 );

}

int32_t ember::arena_drifters_wanted ( const arena& state ) {

	return stock::min ( ARENA_DRIFTERS_MOST, 2 + 2 * ( state.level - 1 ) );

}

float ember::arena_drifter_speed ( const arena& state ) {

	return stock::min ( 380.0f, 110.0f + 14.0f * static_cast < float > ( state.level - 1 ) );

}

void ember::arena_direction ( stock::random_state& random, float& x, float& y ) {

	for ( int32_t i = 0; i < 64; i++ ) {

		float a = stock::random_between ( random, -1.0f, 1.0f );
		float b = stock::random_between ( random, -1.0f, 1.0f );
		float square = a * a + b * b;

		if ( square > 0.0625f && square <= 1.0f ) {

			float length = stock::sqrt ( square );

			x = a / length;
			y = b / length;

			return;

		}

	}

	x = 1.0f;
	y = 0.0f;

}

void ember::arena_remember ( arena_body& body ) {

	body.last_x = body.x;
	body.last_y = body.y;

}

void ember::arena_place_spark ( arena& state, arena_spark& spark ) {

	float best_x = ARENA_WIDTH * 0.5f;
	float best_y = ARENA_HEIGHT * 0.5f;
	float best_room = -1.0f;

	for ( int32_t attempt = 0; attempt < 24; attempt++ ) {

		float x = stock::random_between ( state.random, 64.0f, ARENA_WIDTH - 64.0f );
		float y = stock::random_between ( state.random, 64.0f, ARENA_HEIGHT - 64.0f );
		float dx = x - state.player.x;
		float dy = y - state.player.y;
		float room = stock::sqrt ( dx * dx + dy * dy ) / 180.0f;

		for ( const arena_spark& other : state.sparks ) {

			if ( !other.live || &other == &spark )
				continue;

			float ox = x - other.at.x;
			float oy = y - other.at.y;

			room = stock::min ( room, stock::sqrt ( ox * ox + oy * oy ) / 96.0f );

		}

		if ( room > best_room ) {

			best_room = room;
			best_x = x;
			best_y = y;

		}

		if ( room >= 1.0f )
			break;

	}

	spark = arena_spark ( );
	spark.at.x = best_x;
	spark.at.y = best_y;
	arena_remember ( spark.at );
	spark.live = true;

}

void ember::arena_place_drifter ( arena& state, arena_drifter& drifter ) {

	float best_x = 0.0f;
	float best_y = 0.0f;
	float best_far = -1.0f;
	float radius = stock::random_between ( state.random, 12.0f, 24.0f );

	for ( int32_t attempt = 0; attempt < 16; attempt++ ) {

		uint32_t side = stock::random_below ( state.random, 4 );
		float along = stock::random_unit ( state.random );
		float x = side < 2 ? radius + along * ( ARENA_WIDTH - 2.0f * radius ) : side == 2 ? radius : ARENA_WIDTH - radius;
		float y = side >= 2 ? radius + along * ( ARENA_HEIGHT - 2.0f * radius ) : side == 0 ? radius : ARENA_HEIGHT - radius;
		float dx = x - state.player.x;
		float dy = y - state.player.y;
		float far = stock::sqrt ( dx * dx + dy * dy );

		if ( far > best_far ) {

			best_far = far;
			best_x = x;
			best_y = y;

		}

		if ( far >= 320.0f )
			break;

	}

	float dx = 0.0f;
	float dy = 0.0f;
	float speed = arena_drifter_speed ( state ) + stock::random_between ( state.random, 0.0f, 50.0f );

	arena_direction ( state.random, dx, dy );

	if ( stock::abs ( dx ) < 0.2f )
		dx = dx < 0.0f ? -0.2f : 0.2f;

	if ( stock::abs ( dy ) < 0.2f )
		dy = dy < 0.0f ? -0.2f : 0.2f;

	float length = stock::sqrt ( dx * dx + dy * dy );

	drifter = arena_drifter ( );
	drifter.at.x = best_x;
	drifter.at.y = best_y;
	drifter.at.vx = dx / length * speed;
	drifter.at.vy = dy / length * speed;
	arena_remember ( drifter.at );
	drifter.radius = radius;
	drifter.live = true;

}

void ember::arena_burst ( arena& state, float x, float y, int32_t count, float speed, mote_tone tone ) {

	for ( int32_t i = 0; i < count; i++ ) {

		arena_mote& mote = state.motes [ state.mote_next ];
		float dx = 0.0f;
		float dy = 0.0f;
		float pace = speed * stock::random_between ( state.random, 0.25f, 1.0f );

		state.mote_next = ( state.mote_next + 1 ) % ARENA_MOTES_MOST;
		arena_direction ( state.random, dx, dy );
		mote = arena_mote ( );
		mote.at.x = x;
		mote.at.y = y;
		mote.at.vx = dx * pace;
		mote.at.vy = dy * pace;
		arena_remember ( mote.at );
		mote.span = stock::random_range ( state.random, 24, 52 );
		mote.life = mote.span;
		mote.tone = tone;

	}

}

void ember::arena_move_player ( arena& state, float move_x, float move_y, bool dash ) {

	arena_body& player = state.player;

	if ( dash && state.dash_wait == 0 && state.heat > ARENA_DASH_COST * 2.0f ) {

		float dx = move_x;
		float dy = move_y;
		float length = stock::sqrt ( dx * dx + dy * dy );

		if ( length < 0.2f ) {

			dx = player.vx;
			dy = player.vy;
			length = stock::sqrt ( dx * dx + dy * dy );

		}

		if ( length < 1.0f ) {

			dx = 1.0f;
			dy = 0.0f;
			length = 1.0f;

		}

		player.vx = dx / length * ARENA_DASH_SPEED;
		player.vy = dy / length * ARENA_DASH_SPEED;
		state.dash_left = ARENA_DASH_TICKS;
		state.dash_wait = ARENA_DASH_WAIT;
		state.heat -= ARENA_DASH_COST;
		state.events |= ARENA_EVENT_DASH;
		arena_burst ( state, player.x, player.y, 10, 160.0f, mote_tone::TRAIL );

	}

	float step = 1.0f / static_cast < float > ( ARENA_RATE );
	float push = state.dash_left > 0 ? 0.0f : ARENA_PUSH * step;
	float keep = state.dash_left > 0 ? ARENA_DASH_KEEP : ARENA_KEEP;

	player.vx = ( player.vx + move_x * push ) * keep;
	player.vy = ( player.vy + move_y * push ) * keep;
	player.x += player.vx * step;
	player.y += player.vy * step;

	if ( player.x < ARENA_PLAYER_RADIUS ) {

		player.x = ARENA_PLAYER_RADIUS;
		player.vx = stock::abs ( player.vx ) * 0.5f;

	}

	if ( player.x > ARENA_WIDTH - ARENA_PLAYER_RADIUS ) {

		player.x = ARENA_WIDTH - ARENA_PLAYER_RADIUS;
		player.vx = -stock::abs ( player.vx ) * 0.5f;

	}

	if ( player.y < ARENA_PLAYER_RADIUS ) {

		player.y = ARENA_PLAYER_RADIUS;
		player.vy = stock::abs ( player.vy ) * 0.5f;

	}

	if ( player.y > ARENA_HEIGHT - ARENA_PLAYER_RADIUS ) {

		player.y = ARENA_HEIGHT - ARENA_PLAYER_RADIUS;
		player.vy = -stock::abs ( player.vy ) * 0.5f;

	}

	if ( state.dash_left > 0 ) {

		state.dash_left--;
		arena_burst ( state, player.x, player.y, 1, 40.0f, mote_tone::TRAIL );

	}

	if ( state.dash_wait > 0 )
		state.dash_wait--;

	if ( state.guard > 0 )
		state.guard--;

}

void ember::arena_take_sparks ( arena& state ) {

	float reach = ARENA_PLAYER_RADIUS + ARENA_SPARK_RADIUS + 4.0f;

	for ( arena_spark& spark : state.sparks ) {

		if ( !spark.live )
			continue;

		float dx = spark.at.x - state.player.x;
		float dy = spark.at.y - state.player.y;

		if ( dx * dx + dy * dy >= reach * reach )
			continue;

		state.combo = state.combo_left > 0 ? stock::min ( state.combo + 1, ARENA_COMBO_MOST ) : 1;
		state.combo_left = ARENA_COMBO_TICKS;
		state.score += 10 * state.combo;
		state.heat = stock::min ( ARENA_HEAT_MOST, state.heat + ARENA_SPARK_HEAT );
		state.taken++;
		state.events |= ARENA_EVENT_SPARK;
		spark.live = false;
		arena_burst ( state, spark.at.x, spark.at.y, 16, 240.0f, mote_tone::SPARK );

		if ( state.taken % ARENA_SPARKS_PER_LEVEL == 0 ) {

			state.level++;
			state.events |= ARENA_EVENT_LEVEL;
			arena_burst ( state, state.player.x, state.player.y, 40, 520.0f, mote_tone::HEAT );

		}

	}

}

void ember::arena_meet_drifters ( arena& state ) {

	if ( state.guard > 0 || state.dash_left > 0 )
		return;

	for ( const arena_drifter& drifter : state.drifters ) {

		if ( !drifter.live || drifter.age < ARENA_WAKE_TICKS )
			continue;

		float dx = state.player.x - drifter.at.x;
		float dy = state.player.y - drifter.at.y;
		float reach = ARENA_PLAYER_RADIUS + drifter.radius - 2.0f;
		float square = dx * dx + dy * dy;

		if ( square >= reach * reach )
			continue;

		float length = stock::sqrt ( square );

		if ( length < 0.001f ) {

			dx = 1.0f;
			dy = 0.0f;
			length = 1.0f;

		}

		state.player.vx = dx / length * 640.0f;
		state.player.vy = dy / length * 640.0f;
		state.heat -= ARENA_HIT_HEAT;
		state.guard = ARENA_GUARD_TICKS;
		state.combo = 0;
		state.combo_left = 0;
		state.events |= ARENA_EVENT_HIT;
		arena_burst ( state, state.player.x, state.player.y, 24, 320.0f, mote_tone::COLD );

		return;

	}

}

void ember::arena_move_drifters ( arena& state ) {

	float step = 1.0f / static_cast < float > ( ARENA_RATE );

	for ( arena_drifter& drifter : state.drifters ) {

		if ( !drifter.live )
			continue;

		arena_body& at = drifter.at;

		at.x += at.vx * step;
		at.y += at.vy * step;

		if ( at.x < drifter.radius ) {

			at.x = drifter.radius;
			at.vx = stock::abs ( at.vx );

		}

		if ( at.x > ARENA_WIDTH - drifter.radius ) {

			at.x = ARENA_WIDTH - drifter.radius;
			at.vx = -stock::abs ( at.vx );

		}

		if ( at.y < drifter.radius ) {

			at.y = drifter.radius;
			at.vy = stock::abs ( at.vy );

		}

		if ( at.y > ARENA_HEIGHT - drifter.radius ) {

			at.y = ARENA_HEIGHT - drifter.radius;
			at.vy = -stock::abs ( at.vy );

		}

		drifter.age++;

	}

}

void ember::arena_refill ( arena& state ) {

	if ( !state.over ) {

		int32_t live = 0;

		for ( const arena_spark& spark : state.sparks )
			live += spark.live ? 1 : 0;

		for ( arena_spark& spark : state.sparks ) {

			if ( live >= arena_sparks_wanted ( state ) )
				break;

			if ( spark.live )
				continue;

			arena_place_spark ( state, spark );
			live++;

		}

	}

	int32_t drifting = 0;

	for ( const arena_drifter& drifter : state.drifters )
		drifting += drifter.live ? 1 : 0;

	for ( arena_drifter& drifter : state.drifters ) {

		if ( drifting >= arena_drifters_wanted ( state ) )
			break;

		if ( drifter.live )
			continue;

		arena_place_drifter ( state, drifter );
		drifting++;

	}

}

void ember::arena_move_motes ( arena& state ) {

	float step = 1.0f / static_cast < float > ( ARENA_RATE );

	for ( arena_mote& mote : state.motes ) {

		if ( mote.life <= 0 )
			continue;

		mote.at.x += mote.at.vx * step;
		mote.at.y += mote.at.vy * step;
		mote.at.vx *= 0.93f;
		mote.at.vy *= 0.93f;
		mote.life--;

	}

}

uint64_t ember::arena_hash ( const arena& state ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	auto word = [ & ] ( uint64_t value ) {

		for ( int32_t i = 0; i < 8; i++ ) {

			hash ^= ( value >> ( i * 8 ) ) & 0xFFu;
			hash *= 0x100000001B3ull;

		}

	};

	auto real = [ & ] ( float value ) {

		word ( stock::float_bits ( value ) );

	};

	auto body = [ & ] ( const arena_body& at ) {

		real ( at.x );
		real ( at.y );
		real ( at.vx );
		real ( at.vy );

	};

	word ( state.random.state );
	word ( state.random.increment );
	body ( state.player );
	real ( state.heat );
	word ( static_cast < uint64_t > ( state.tick ) );
	word ( static_cast < uint64_t > ( state.score ) );
	word ( static_cast < uint64_t > ( state.taken ) );
	word ( static_cast < uint64_t > ( state.level ) );
	word ( static_cast < uint64_t > ( state.combo ) );
	word ( static_cast < uint64_t > ( state.combo_left ) );
	word ( static_cast < uint64_t > ( state.dash_left ) );
	word ( static_cast < uint64_t > ( state.dash_wait ) );
	word ( static_cast < uint64_t > ( state.guard ) );
	word ( static_cast < uint64_t > ( state.over_tick ) );
	word ( state.over ? 1u : 0u );
	word ( state.held );

	for ( const arena_spark& spark : state.sparks ) {

		body ( spark.at );
		word ( static_cast < uint64_t > ( spark.age ) );
		word ( spark.live ? 1u : 0u );

	}

	for ( const arena_drifter& drifter : state.drifters ) {

		body ( drifter.at );
		real ( drifter.radius );
		word ( static_cast < uint64_t > ( drifter.age ) );
		word ( drifter.live ? 1u : 0u );

	}

	for ( const arena_mote& mote : state.motes ) {

		body ( mote.at );
		word ( static_cast < uint64_t > ( mote.life ) );
		word ( static_cast < uint64_t > ( mote.span ) );
		word ( static_cast < uint64_t > ( mote.tone ) );

	}

	word ( static_cast < uint64_t > ( state.mote_next ) );

	return hash;

}

bool ember::arena_sane ( const arena& state ) {

	auto inside = [ ] ( const arena_body& at, float margin ) {

		return stock::is_finite ( at.x ) && stock::is_finite ( at.y ) && stock::is_finite ( at.vx ) && stock::is_finite ( at.vy ) && at.x >= margin - 0.001f && at.y >= margin - 0.001f && at.x <= ARENA_WIDTH - margin + 0.001f && at.y <= ARENA_HEIGHT - margin + 0.001f;

	};

	if ( !inside ( state.player, ARENA_PLAYER_RADIUS ) || !( state.heat >= 0.0f && state.heat <= ARENA_HEAT_MOST ) )
		return false;

	if ( state.level < 1 || state.score < 0 || state.combo < 0 || state.combo > ARENA_COMBO_MOST || state.mote_next < 0 || state.mote_next >= ARENA_MOTES_MOST )
		return false;

	int32_t sparks = 0;
	int32_t drifters = 0;

	for ( const arena_spark& spark : state.sparks ) {

		if ( spark.live && !inside ( spark.at, 0.0f ) )
			return false;

		sparks += spark.live ? 1 : 0;

	}

	for ( const arena_drifter& drifter : state.drifters ) {

		if ( drifter.live && !inside ( drifter.at, drifter.radius ) )
			return false;

		drifters += drifter.live ? 1 : 0;

	}

	for ( const arena_mote& mote : state.motes )
		if ( mote.life > 0 && ( !stock::is_finite ( mote.at.x ) || !stock::is_finite ( mote.at.y ) ) )
			return false;

	return sparks <= arena_sparks_wanted ( state ) && drifters <= arena_drifters_wanted ( state );

}