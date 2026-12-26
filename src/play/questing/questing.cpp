#include "play/questing/questing.h"
#include "play/characters/characters.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/store/store.h"

void play::questing_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, QUESTING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( QUESTING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = questing_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	made.name = stock::text ( QUESTING_PICKING );
	made.when = world::phase::AFTER_TICK;
	made.run = questing_pick;
	world::schedule_add ( plan, made );
	plan.built = false;

}

float play::questing_seconds ( const world::world& in ) {

	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = QUESTING_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	return static_cast < float > ( step );

}

bool play::questing_ruled ( const world::world& in ) {

	lathe::network network;

	return !world::cells_resource ( in, in.types.network, network ) || network.role != lathe::NETWORK_CLIENT;

}

void play::questing_send ( world::command_list& to, const world::world& in, uint32_t word, float value, world::entity from ) {

	lathe::deed_sent sent;

	if ( word == 0 || in.types.deed_sent < 0 )
		return;

	sent.word = word;
	sent.value = value;
	sent.from = world::cells_entity ( from );
	world::commands_emit ( to, in.types.deed_sent, &sent, sizeof ( sent ) );

}

void play::questing_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = questing_seconds ( in );
	int32_t count = 0;
	stock::list < world::entity > all;
	stock::list < lathe::deed_sent > words;

	if ( !( step > 0.0f ) || in.types.quests < 0 || in.types.talk < 0 || !questing_ruled ( in ) )
		return;

	questing_talks ( in, *context.commands, step );
	characters_gather ( in, in.types.quests, all );

	if ( all.empty ( ) )
		return;

	const uint8_t* events = in.types.deed_sent >= 0 ? world::events_read ( in, in.types.deed_sent, count ) : nullptr;

	if ( events && count > 0 ) {

		words.resize ( count );
		stock::bytes_copy ( words.data ( ), events, count * static_cast < int32_t > ( sizeof ( lathe::deed_sent ) ) );

	}

	for ( world::entity one : all )
		if ( lathe::quests* of = world::cells_edit < lathe::quests > ( in, one, in.types.quests ) )
			questing_one ( *context.commands, in, one, *of, words, step );

}

void play::questing_one ( world::command_list& to, const world::world& in, world::entity one, lathe::quests& of, const stock::list < lathe::deed_sent >& words, float step ) {

	for ( const lathe::deed_sent& word : words ) {

		if ( of.own && !( world::cells_link ( in, word.from ) == one ) )
			continue;

		of.count ( word.word, stock::max ( static_cast < int32_t > ( stock::clamp ( word.value, -1000000.0f, 1000000.0f ) ), word.value > 0.0f || word.value == 0.0f ? 1 : -1000000 ) );

	}

	for ( lathe::quest& each : of.list ) {

		bool open = each.state == lathe::QUEST_OPEN || each.state == lathe::QUEST_READY;

		if ( !open )
			continue;

		if ( each.state == lathe::QUEST_OPEN && each.met ( ) )
			each.state = lathe::QUEST_READY;

		if ( each.state == lathe::QUEST_READY && !each.hands_in ) {

			each.state = lathe::QUEST_DONE;
			questing_send ( to, in, each.what, 1.0f, one );
			of.shown = of.shown == each.what ? 0 : of.shown;

			continue;

		}

		if ( each.state != lathe::QUEST_OPEN || !( each.left > 0.0f ) )
			continue;

		each.left -= step;

		if ( each.left <= 0.0f ) {

			each.left = 0.0f;
			each.state = lathe::QUEST_FAILED;

		}

	}

	bool shows = false;

	for ( const lathe::quest& each : of.list )
		shows = shows || ( each.what == of.shown && ( each.state == lathe::QUEST_OPEN || each.state == lathe::QUEST_READY ) );

	of.shown = shows ? of.shown : 0;

	for ( int32_t i = 0; i < LATHE_QUESTS && of.shown == 0; i++ )
		if ( of.list [ i ].state == lathe::QUEST_OPEN || of.list [ i ].state == lathe::QUEST_READY )
			of.shown = of.list [ i ].what;

}

void play::questing_talks ( world::world& in, world::command_list& to, float step ) {

	stock::list < world::entity > all;

	characters_gather ( in, in.types.talk, all );

	for ( world::entity one : all ) {

		lathe::talk now;

		if ( !world::cells_read ( in, one, in.types.talk, now ) || ( now.line < 0 && now.word == 0 ) )
			continue;

		questing_send ( to, in, now.word, 1.0f, one );
		now.word = 0;
		now.time += now.line >= 0 ? step : 0.0f;

		if ( now.other.valid ( ) && !world::cells_link ( in, now.other ).valid ( ) )
			now.end ( );

		world::cells_write ( in, one, in.types.talk, now );

	}

}

void play::questing_touches ( const world::world& in, stock::list < questing_touch >& out ) {

	int32_t count = 0;
	const uint8_t* events = in.types.collision_3d >= 0 ? world::events_read ( in, in.types.collision_3d, count ) : nullptr;

	for ( int32_t i = 0; events && i < count; i++ ) {

		lathe::collision_3d met;

		stock::bytes_copy ( &met, events + i * static_cast < int32_t > ( sizeof ( met ) ), sizeof ( met ) );

		if ( met.kind != lathe::COLLISION_END )
			out.push ( { world::cells_link ( in, met.a ), world::cells_link ( in, met.b ) } );

	}

	events = in.types.collision_2d >= 0 ? world::events_read ( in, in.types.collision_2d, count ) : nullptr;

	for ( int32_t i = 0; events && i < count; i++ ) {

		lathe::collision_2d met;

		stock::bytes_copy ( &met, events + i * static_cast < int32_t > ( sizeof ( met ) ), sizeof ( met ) );

		if ( met.kind != lathe::COLLISION_END )
			out.push ( { world::cells_link ( in, met.a ), world::cells_link ( in, met.b ) } );

	}

}

world::entity play::questing_holder ( const world::world& in, world::entity from, int32_t type ) {

	for ( world::entity one = from; one.valid ( ); one = world::hierarchy_parent ( in, one ) )
		if ( world::world_has ( in, one, type ) )
			return one;

	return world::entity ( );

}

void play::questing_away ( world::world& in, stock::list < world::entity >& out ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.switched_off < 0 )
		return;

	world::query_add ( all, in.types.pickup, world::query_access::READ );
	world::query_add ( all, in.types.switched_off, world::query_access::WITH );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			out.push ( chunk.ids [ r ] );

}

void play::questing_pick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = questing_seconds ( in );
	stock::list < world::entity > all;
	stock::list < questing_touch > touches;

	if ( !( step > 0.0f ) || in.types.pickup < 0 || in.types.bag < 0 || !questing_ruled ( in ) )
		return;

	questing_away ( in, all );

	for ( world::entity one : all ) {

		lathe::pickup now;

		if ( !world::cells_read ( in, one, in.types.pickup, now ) || !( now.left > 0.0f ) )
			continue;

		now.left = stock::max ( now.left - step, 0.0f );
		world::cells_write ( in, one, in.types.pickup, now );

		if ( now.left <= 0.0f )
			world::commands_remove ( *context.commands, one, in.types.switched_off );

	}

	questing_touches ( in, touches );

	for ( const questing_touch& each : touches ) {

		questing_give ( in, *context.commands, questing_holder ( in, each.a, in.types.bag ), questing_holder ( in, each.b, in.types.pickup ) );
		questing_give ( in, *context.commands, questing_holder ( in, each.b, in.types.bag ), questing_holder ( in, each.a, in.types.pickup ) );

	}

}

void play::questing_give ( world::world& in, world::command_list& to, world::entity bag, world::entity from ) {

	lathe::pickup now;
	lathe::bag into;

	if ( !bag.valid ( ) || !from.valid ( ) || bag == from || !world::cells_read ( in, from, in.types.pickup, now ) || !now.touch || !now.there ( ) || !world::cells_read ( in, bag, in.types.bag, into ) )
		return;

	uint32_t what = lathe::name_key ( world::cells_text ( in, now.item ) ).key;
	int32_t left = what == 0 ? now.count : into.add ( what, now.count, now.stack );
	int32_t taken = now.count - left;

	if ( taken <= 0 )
		return;

	world::cells_write ( in, bag, in.types.bag, into );
	questing_send ( to, in, what, static_cast < float > ( taken ), bag );

	if ( now.whole == 0 )
		now.whole = now.count;

	if ( left == 0 && now.again > 0.0f ) {

		now.left = now.again;
		now.count = now.whole;
		now.whole = 0;

	} else {

		now.count = left;

	}

	world::cells_write ( in, from, in.types.pickup, now );

	if ( left == 0 && now.again > 0.0f )
		world::commands_add ( to, from, in.types.switched_off );
	else if ( left == 0 )
		world::commands_destroy ( to, from );

}