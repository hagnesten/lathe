#include "rules/rules.h"
#include "chance/chance.h"

void ember::rules_begin ( lathe::query < body& > bodies, arena_state& state, const lathe::input& given, lathe::commands make ) {

	bool fresh = !state.started;
	bool again = state.over && ( given.pressed & EMBER_BUTTON_START ) != 0 && state.tick - state.over_tick >= EMBER_OVER_WAIT;

	if ( fresh || again ) {

		for ( auto walk = bodies.begin ( ); walk != bodies.end ( ); ++walk )
			make.destroy ( walk.id ( ) );

		if ( again )
			state.seed++;

		rules_restart ( state, make );
		state.tick++;

		return;

	}

	for ( auto [ at ] : bodies ) {

		at.last_x = at.x;
		at.last_y = at.y;

	}

	state.tick++;

}

void ember::rules_steer ( lathe::query < body&, const player& > players, const lathe::input& given, arena_state& state, lathe::commands make, lathe::emit < happened > tell ) {

	if ( state.over )
		return;

	float move_x = lathe::clamp ( given.move.x, -1.0f, 1.0f );
	float move_y = lathe::clamp ( given.move.y, -1.0f, 1.0f );
	float length = lathe::sqrt ( move_x * move_x + move_y * move_y );
	bool dash = ( given.pressed & EMBER_BUTTON_DASH ) != 0;

	if ( length > 1.0f ) {

		move_x /= length;
		move_y /= length;

	}

	for ( auto [ at, who ] : players ) {

		if ( dash && state.dash_wait == 0 && state.heat > EMBER_DASH_COST * 2.0f ) {

			float dx = move_x;
			float dy = move_y;
			float reach = lathe::sqrt ( dx * dx + dy * dy );

			if ( reach < 0.2f ) {

				dx = at.vx;
				dy = at.vy;
				reach = lathe::sqrt ( dx * dx + dy * dy );

			}

			if ( reach < 1.0f ) {

				dx = 1.0f;
				dy = 0.0f;
				reach = 1.0f;

			}

			at.vx = dx / reach * EMBER_DASH_SPEED;
			at.vy = dy / reach * EMBER_DASH_SPEED;
			state.dash_left = EMBER_DASH_TICKS;
			state.dash_wait = EMBER_DASH_WAIT;
			state.heat -= EMBER_DASH_COST;
			rules_tell ( tell, EMBER_DASH, 0, at.x );
			rules_burst ( state, make, at.x, at.y, 10, 160.0f, EMBER_TONE_TRAIL );

		}

		float step = 1.0f / static_cast < float > ( EMBER_RATE );
		float push = state.dash_left > 0 ? 0.0f : EMBER_PUSH * step;
		float keep = state.dash_left > 0 ? EMBER_DASH_KEEP : EMBER_KEEP;

		at.vx = ( at.vx + move_x * push ) * keep;
		at.vy = ( at.vy + move_y * push ) * keep;
		at.x += at.vx * step;
		at.y += at.vy * step;
		rules_bounce ( at.x, at.vx, EMBER_PLAYER_RADIUS, EMBER_WIDTH - EMBER_PLAYER_RADIUS, 0.5f );
		rules_bounce ( at.y, at.vy, EMBER_PLAYER_RADIUS, EMBER_HEIGHT - EMBER_PLAYER_RADIUS, 0.5f );

		if ( state.dash_left > 0 ) {

			state.dash_left--;
			rules_burst ( state, make, at.x, at.y, 1, 40.0f, EMBER_TONE_TRAIL );

		}

		if ( state.dash_wait > 0 )
			state.dash_wait--;

		if ( state.guard > 0 )
			state.guard--;

	}

	state.heat -= rules_drain ( state );

}

void ember::rules_take ( lathe::query < const body&, const player& > players, lathe::query < const body&, const spark& > sparks, arena_state& state, lathe::commands make, lathe::emit < happened > tell ) {

	if ( state.over )
		return;

	float reach = EMBER_PLAYER_RADIUS + EMBER_SPARK_RADIUS + 4.0f;

	for ( auto [ me, who ] : players ) {

		for ( auto walk = sparks.begin ( ); walk != sparks.end ( ); ++walk ) {

			auto [ at, glint ] = *walk;
			float dx = at.x - me.x;
			float dy = at.y - me.y;

			if ( dx * dx + dy * dy >= reach * reach )
				continue;

			state.combo = state.combo_left > 0 ? lathe::min ( state.combo + 1, EMBER_COMBO_MOST ) : 1;
			state.combo_left = EMBER_COMBO_TICKS;
			state.score += 10 * state.combo;
			state.heat = lathe::min ( EMBER_HEAT_MOST, state.heat + EMBER_SPARK_HEAT );
			state.taken++;
			make.destroy ( walk.id ( ) );
			rules_tell ( tell, EMBER_SPARK, state.combo, at.x );
			rules_burst ( state, make, at.x, at.y, 16, 240.0f, EMBER_TONE_SPARK );

			if ( state.taken % EMBER_SPARKS_PER_LEVEL == 0 ) {

				state.level++;
				rules_tell ( tell, EMBER_LEVEL, 0, me.x );
				rules_burst ( state, make, me.x, me.y, 40, 520.0f, EMBER_TONE_HEAT );

			}

		}

	}

}

void ember::rules_meet ( lathe::query < body&, const player& > players, lathe::query < const body&, const drifter& > drifters, arena_state& state, lathe::commands make, lathe::emit < happened > tell ) {

	if ( state.over || state.guard > 0 || state.dash_left > 0 )
		return;

	for ( auto [ me, who ] : players ) {

		for ( auto [ at, cold ] : drifters ) {

			if ( cold.age < EMBER_WAKE_TICKS )
				continue;

			float dx = me.x - at.x;
			float dy = me.y - at.y;
			float reach = EMBER_PLAYER_RADIUS + cold.radius - 2.0f;
			float square = dx * dx + dy * dy;

			if ( square >= reach * reach )
				continue;

			float length = lathe::sqrt ( square );

			if ( length < 0.001f ) {

				dx = 1.0f;
				dy = 0.0f;
				length = 1.0f;

			}

			me.vx = dx / length * 640.0f;
			me.vy = dy / length * 640.0f;
			state.heat -= EMBER_HIT_HEAT;
			state.guard = EMBER_GUARD_TICKS;
			state.combo = 0;
			state.combo_left = 0;
			rules_tell ( tell, EMBER_HIT, 0, me.x );
			rules_burst ( state, make, me.x, me.y, 24, 320.0f, EMBER_TONE_COLD );

			return;

		}

	}

}

void ember::rules_settle ( lathe::query < const body&, const player& > players, arena_state& state, lathe::commands make, lathe::emit < happened > tell ) {

	if ( state.over )
		return;

	if ( state.combo_left > 0 && --state.combo_left == 0 )
		state.combo = 0;

	if ( state.heat > 0.0f )
		return;

	state.heat = 0.0f;
	state.over = true;
	state.over_tick = state.tick;
	state.best = lathe::max ( state.best, state.score );

	for ( auto [ me, who ] : players ) {

		rules_tell ( tell, EMBER_OVER, 0, me.x );
		rules_burst ( state, make, me.x, me.y, 72, 460.0f, EMBER_TONE_HEAT );

	}

}

void ember::rules_drift ( lathe::query < body&, drifter& > drifters ) {

	float step = 1.0f / static_cast < float > ( EMBER_RATE );

	for ( auto [ at, cold ] : drifters ) {

		at.x += at.vx * step;
		at.y += at.vy * step;
		rules_bounce ( at.x, at.vx, cold.radius, EMBER_WIDTH - cold.radius, 1.0f );
		rules_bounce ( at.y, at.vy, cold.radius, EMBER_HEIGHT - cold.radius, 1.0f );
		cold.age++;

	}

}

void ember::rules_age ( lathe::query < spark& > sparks ) {

	for ( auto [ glint ] : sparks )
		glint.age++;

}

void ember::rules_refill ( lathe::query < const body&, const player& > players, lathe::query < const body&, const spark& > sparks, lathe::query < const drifter& > drifters, arena_state& state, lathe::commands make ) {

	float places [ EMBER_SPARKS_MOST * 2 ] = { };
	int32_t live = 0;
	int32_t drifting = 0;
	float player_x = EMBER_WIDTH * 0.5f;
	float player_y = EMBER_HEIGHT * 0.5f;

	for ( auto [ me, who ] : players ) {

		player_x = me.x;
		player_y = me.y;

	}

	for ( auto [ at, glint ] : sparks ) {

		if ( live < EMBER_SPARKS_MOST ) {

			places [ live * 2 ] = at.x;
			places [ live * 2 + 1 ] = at.y;

		}

		live++;

	}

	for ( auto walk = drifters.begin ( ); walk != drifters.end ( ); ++walk )
		drifting++;

	rules_fill ( state, make, player_x, player_y, places, state.over ? EMBER_SPARKS_MOST : live, drifting, false );

}

void ember::rules_fade ( lathe::query < body&, mote& > motes, arena_state& state, lathe::commands make ) {

	float step = 1.0f / static_cast < float > ( EMBER_RATE );

	for ( auto walk = motes.begin ( ); walk != motes.end ( ); ++walk ) {

		auto [ at, dot ] = *walk;

		at.x += at.vx * step;
		at.y += at.vy * step;
		at.vx *= 0.93f;
		at.vy *= 0.93f;

		if ( --dot.life > 0 )
			continue;

		make.destroy ( walk.id ( ) );
		state.motes--;

	}

}

void ember::rules_restart ( arena_state& state, lathe::commands& make ) {

	arena_state fresh;
	body me;
	float places [ EMBER_SPARKS_MOST * 2 ] = { };

	fresh.seed = state.seed;
	fresh.best = state.best;
	fresh.started = true;
	state = fresh;
	chance_seed ( state, state.seed );
	me.x = EMBER_WIDTH * 0.5f;
	me.y = EMBER_HEIGHT * 0.5f;
	me.last_x = me.x;
	me.last_y = me.y;

	lathe::entity made = make.create < body, player > ( );

	make.set ( made, me );
	rules_fill ( state, make, me.x, me.y, places, 0, 0, true );

}

void ember::rules_fill ( arena_state& state, lathe::commands& make, float player_x, float player_y, float* spark_places, int32_t sparks, int32_t drifters, bool waking ) {

	while ( sparks < rules_sparks_wanted ( state ) ) {

		rules_place_spark ( state, make, player_x, player_y, spark_places, sparks );
		sparks++;

	}

	while ( drifters < rules_drifters_wanted ( state ) ) {

		rules_place_drifter ( state, make, player_x, player_y, waking );
		drifters++;

	}

}

void ember::rules_place_spark ( arena_state& state, lathe::commands& make, float player_x, float player_y, float* spark_places, int32_t sparks ) {

	float best_x = EMBER_WIDTH * 0.5f;
	float best_y = EMBER_HEIGHT * 0.5f;
	float best_room = -1.0f;

	for ( int32_t attempt = 0; attempt < 24; attempt++ ) {

		float x = chance_between ( state, 64.0f, EMBER_WIDTH - 64.0f );
		float y = chance_between ( state, 64.0f, EMBER_HEIGHT - 64.0f );
		float dx = x - player_x;
		float dy = y - player_y;
		float room = lathe::sqrt ( dx * dx + dy * dy ) / 180.0f;

		for ( int32_t i = 0; i < sparks && i < EMBER_SPARKS_MOST; i++ ) {

			float ox = x - spark_places [ i * 2 ];
			float oy = y - spark_places [ i * 2 + 1 ];

			room = lathe::min ( room, lathe::sqrt ( ox * ox + oy * oy ) / 96.0f );

		}

		if ( room > best_room ) {

			best_room = room;
			best_x = x;
			best_y = y;

		}

		if ( room >= 1.0f )
			break;

	}

	body at;

	at.x = best_x;
	at.y = best_y;
	at.last_x = best_x;
	at.last_y = best_y;

	if ( sparks < EMBER_SPARKS_MOST ) {

		spark_places [ sparks * 2 ] = best_x;
		spark_places [ sparks * 2 + 1 ] = best_y;

	}

	lathe::entity made = make.create < body, spark > ( );

	make.set ( made, at );

}

void ember::rules_place_drifter ( arena_state& state, lathe::commands& make, float player_x, float player_y, bool waking ) {

	float best_x = 0.0f;
	float best_y = 0.0f;
	float best_far = -1.0f;
	float radius = chance_between ( state, 12.0f, 24.0f );

	for ( int32_t attempt = 0; attempt < 16; attempt++ ) {

		uint32_t side = chance_below ( state, 4u );
		float along = chance_unit ( state );
		float x = side < 2u ? radius + along * ( EMBER_WIDTH - 2.0f * radius ) : side == 2u ? radius : EMBER_WIDTH - radius;
		float y = side >= 2u ? radius + along * ( EMBER_HEIGHT - 2.0f * radius ) : side == 0u ? radius : EMBER_HEIGHT - radius;
		float dx = x - player_x;
		float dy = y - player_y;
		float far = lathe::sqrt ( dx * dx + dy * dy );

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
	float speed = rules_drifter_speed ( state ) + chance_between ( state, 0.0f, 50.0f );

	chance_direction ( state, dx, dy );

	if ( lathe::abs ( dx ) < 0.2f )
		dx = dx < 0.0f ? -0.2f : 0.2f;

	if ( lathe::abs ( dy ) < 0.2f )
		dy = dy < 0.0f ? -0.2f : 0.2f;

	float length = lathe::sqrt ( dx * dx + dy * dy );
	body at;
	drifter cold;

	at.x = best_x;
	at.y = best_y;
	at.vx = dx / length * speed;
	at.vy = dy / length * speed;
	at.last_x = best_x;
	at.last_y = best_y;
	cold.radius = radius;
	cold.age = waking ? EMBER_WAKE_TICKS / 2 : 0;

	lathe::entity made = make.create < body, drifter > ( );

	make.set ( made, at );
	make.set ( made, cold );

}

void ember::rules_burst ( arena_state& state, lathe::commands& make, float x, float y, int32_t count, float speed, int32_t tone ) {

	for ( int32_t i = 0; i < count && state.motes < EMBER_MOTES_MOST; i++ ) {

		float dx = 0.0f;
		float dy = 0.0f;
		float pace = speed * chance_between ( state, 0.25f, 1.0f );
		body at;
		mote dot;

		chance_direction ( state, dx, dy );
		at.x = x;
		at.y = y;
		at.vx = dx * pace;
		at.vy = dy * pace;
		at.last_x = x;
		at.last_y = y;
		dot.span = chance_range ( state, 24, 52 );
		dot.life = dot.span;
		dot.tone = tone;

		lathe::entity made = make.create < body, mote > ( );

		make.set ( made, at );
		make.set ( made, dot );
		state.motes++;

	}

}

void ember::rules_tell ( lathe::emit < happened >& tell, uint32_t what, int32_t combo, float x ) {

	happened one;

	one.what = what;
	one.combo = combo;
	one.x = x;
	tell ( one );

}

float ember::rules_drain ( const arena_state& state ) {

	return ( 2.0f + 0.4f * static_cast < float > ( state.level - 1 ) ) / static_cast < float > ( EMBER_RATE );

}

int32_t ember::rules_sparks_wanted ( const arena_state& state ) {

	return lathe::min ( EMBER_SPARKS_MOST, 3 + ( state.level - 1 ) / 2 );

}

int32_t ember::rules_drifters_wanted ( const arena_state& state ) {

	return lathe::min ( EMBER_DRIFTERS_MOST, 2 + 2 * ( state.level - 1 ) );

}

float ember::rules_drifter_speed ( const arena_state& state ) {

	return lathe::min ( 380.0f, 110.0f + 14.0f * static_cast < float > ( state.level - 1 ) );

}

void ember::rules_bounce ( float& at, float& speed, float low, float high, float keep ) {

	if ( at < low ) {

		at = low;
		speed = lathe::abs ( speed ) * keep;

	}

	if ( at > high ) {

		at = high;
		speed = -lathe::abs ( speed ) * keep;

	}

}