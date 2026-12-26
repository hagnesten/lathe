#include "play/powering/powering.h"
#include "play/characters/characters.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"

void play::powering_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, POWERING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( POWERING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = powering_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::powering_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = POWERING_STEP;
	stock::list < world::entity > all;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) || in.types.stats < 0 || in.types.effects < 0 || in.types.abilities < 0 )
		return;

	float seconds = static_cast < float > ( step );

	characters_gather ( in, in.types.stats, all );

	for ( world::entity one : all )
		if ( lathe::stats* of = world::cells_edit < lathe::stats > ( in, one, in.types.stats ) )
			powering_stats ( *of, seconds );

	characters_gather ( in, in.types.effects, all );

	for ( world::entity one : all )
		if ( lathe::effects* of = world::cells_edit < lathe::effects > ( in, one, in.types.effects ) )
			powering_effects ( *of, world::cells_edit < lathe::stats > ( in, one, in.types.stats ), seconds );

	characters_gather ( in, in.types.abilities, all );

	for ( world::entity one : all )
		if ( lathe::abilities* of = world::cells_edit < lathe::abilities > ( in, one, in.types.abilities ) )
			powering_abilities ( *of, seconds );

}

void play::powering_stats ( lathe::stats& of, float step ) {

	for ( lathe::stat& one : of.list ) {

		if ( one.what == 0 )
			continue;

		if ( one.wait > 0.0f )
			one.wait = stock::max ( one.wait - step, 0.0f );
		else if ( one.gain != 0.0f )
			one.now = stock::clamp ( one.now + one.gain * step, 0.0f, stock::max ( one.most, 0.0f ) );

	}

}

void play::powering_effects ( lathe::effects& of, lathe::stats* on, float step ) {

	for ( lathe::effect& one : of.list ) {

		if ( one.count <= 0 )
			continue;

		float whole = one.amount * static_cast < float > ( one.count );
		float part = one.left >= 0.0f ? stock::min ( step, one.left ) : step;

		if ( one.how == lathe::EFFECT_FLOW && on && !( one.every > 0.0f ) )
			on->change ( one.what, whole * part );

		if ( one.how == lathe::EFFECT_FLOW && one.every > 0.0f ) {

			one.next -= part;

			for ( int32_t i = 0; one.next <= 0.0001f && i < POWERING_TURNS_MOST; i++ ) {

				if ( on )
					on->change ( one.what, whole );

				one.next += one.every;

			}

		}

		if ( one.left < 0.0f )
			continue;

		one.left -= step;

		if ( one.left <= 0.0001f )
			one = lathe::effect ( );

	}

}

void play::powering_abilities ( lathe::abilities& of, float step ) {

	for ( lathe::ability& one : of.list ) {

		if ( one.what == 0 )
			continue;

		if ( one.used > 0 ) {

			one.left -= step;

			if ( one.left <= 0.0f ) {

				one.used--;
				one.left = one.used > 0 ? one.left + one.rest : 0.0f;

			}

		}

		if ( one.state == lathe::ABILITY_READY )
			continue;

		one.time += one.state == lathe::ABILITY_BEGINS ? 0.0f : step;

		if ( one.state == lathe::ABILITY_BEGINS || one.state == lathe::ABILITY_CASTS ) {

			bool struck = one.time >= one.cast;

			one.state = struck ? lathe::ABILITY_STRIKES : lathe::ABILITY_CASTS;
			one.time = struck ? 0.0f : one.time;

		} else {

			one.state = one.time < one.lasts ? lathe::ABILITY_LASTS : lathe::ABILITY_READY;
			one.time = one.state == lathe::ABILITY_READY ? 0.0f : one.time;

		}

	}

}