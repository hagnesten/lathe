#include "play/sensing/sensing.h"
#include "play/characters/characters.h"
#include "play/probing/probing.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/resources/resources.h"
#include "world/store/store.h"

void play::sensing_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, SENSING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( SENSING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = sensing_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

stock::vector3 play::sensing_place ( const world::world& in, world::entity one ) {

	return stock::rough ( world::transforms_world ( in, one ).position );

}

void play::sensing_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = SENSING_STEP;
	int32_t count = 0;
	lathe::network network;
	stock::list < world::entity > all;
	stock::list < world::entity > seen;
	stock::list < sensing_mark > marks;
	stock::list < lathe::noise_made > noises;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) || in.types.senses < 0 || in.types.noticed < 0 )
		return;

	if ( world::cells_resource ( in, in.types.network, network ) && network.role == lathe::NETWORK_CLIENT )
		return;

	characters_gather ( in, in.types.senses, all );

	if ( all.empty ( ) )
		return;

	characters_gather ( in, in.types.noticed, seen );
	marks.reserve ( seen.count ( ) );

	for ( world::entity one : seen ) {

		sensing_mark made;

		made.one = one;

		if ( !world::cells_read ( in, one, in.types.noticed, made.made ) )
			continue;

		made.at = sensing_place ( in, one );
		marks.push ( made );

	}

	const uint8_t* events = in.types.noise_made >= 0 ? world::events_read ( in, in.types.noise_made, count ) : nullptr;

	if ( events && count > 0 ) {

		noises.resize ( count );
		stock::bytes_copy ( noises.data ( ), events, count * static_cast < int32_t > ( sizeof ( lathe::noise_made ) ) );

	}

	for ( world::entity one : all ) {

		sensing_run run;

		run.in = &in;
		run.one = one;
		sensing_one ( run, marks, noises, static_cast < float > ( step ) );

	}

}

void play::sensing_one ( sensing_run& run, const stock::list < sensing_mark >& marks, const stock::list < lathe::noise_made >& noises, float step ) {

	world::world& in = *run.in;

	if ( !world::cells_read ( in, run.one, in.types.senses, run.now ) || !run.now.on )
		return;

	world::placed_transform placed = world::transforms_world ( in, run.one );
	const stock::vector3 along = run.now.flat ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 0.0f, -1.0f };
	const lathe::senses before = run.now;

	run.at = stock::rough ( placed.position );
	run.at.y += run.now.flat ? 0.0f : run.now.height;
	run.ahead = stock::rotate ( placed.rotation, along );
	sensing_known ( in, run.one, run.known );
	sensing_forget ( run, step );

	for ( const lathe::noise_made& noise : noises ) {

		world::entity who = world::cells_link ( in, noise.who );
		stock::vector3 place = { noise.place.x, noise.place.y, noise.place.z };
		float range = noise.range * run.now.hearing;

		if ( who == run.one || !( noise.groups & run.now.groups ) || !( range > 0.0f ) || stock::length_squared ( place - run.at ) > range * range )
			continue;

		sensing_note ( run, who, place, lathe::SENSE_HEARD );

	}

	run.now.waited += step;

	if ( run.now.waited >= run.now.every ) {

		stock::list < world::entity > sighted;

		run.now.waited = 0.0f;

		for ( const sensing_mark& mark : marks ) {

			bool sees = !( mark.one == run.one ) && ( mark.made.groups & run.now.groups ) && sensing_sees ( run, mark );

			if ( !sees )
				continue;

			sensing_note ( run, mark.one, mark.at, lathe::SENSE_SEEN );
			sighted.push ( mark.one );

		}

		for ( lathe::sensed& known : run.known ) {

			bool still = false;

			for ( world::entity one : sighted )
				still = still || one == world::cells_link ( in, known.who );

			if ( known.how == lathe::SENSE_SEEN && !still )
				known.how = lathe::SENSE_REMEMBERED;

		}

	}

	for ( lathe::sensed& known : run.known ) {

		world::entity who = world::cells_link ( in, known.who );

		if ( known.how != lathe::SENSE_SEEN || !who.valid ( ) )
			continue;

		stock::vector3 at = sensing_place ( in, who );

		known.place = { at.x, at.y, at.z };

	}

	sensing_choose ( run );
	sensing_lead ( run, before );

	world::store_handle handle = world::cells_handle ( run.now.known );

	world::store_put ( in.data, handle, run.known.data ( ), run.known.count ( ) * static_cast < int32_t > ( sizeof ( lathe::sensed ) ) );
	world::cells_hold ( run.now.known, handle );
	world::cells_write ( in, run.one, in.types.senses, run.now );

}

bool play::sensing_sees ( sensing_run& run, const sensing_mark& mark ) {

	stock::vector3 aim = mark.at;

	aim.y += run.now.flat ? 0.0f : mark.made.height;

	stock::vector3 gap = aim - run.at;
	stock::vector3 feet = mark.at - sensing_place ( *run.in, run.one );
	float away = stock::length ( gap );
	bool near = stock::length ( feet ) <= run.now.around;

	if ( !( mark.made.ease > 0.0f ) || ( !near && away > run.now.sight * mark.made.ease ) )
		return false;

	if ( !near && away > SENSING_CLOSE && run.now.angle < SENSING_TURN && stock::dot ( gap, run.ahead ) < away * stock::cos ( run.now.angle * 0.5f ) )
		return false;

	return sensing_clear ( *run.in, run.at, aim, run.one, mark.one, run.now.layers, run.now.flat );

}

bool play::sensing_clear ( world::world& in, stock::vector3 from, stock::vector3 to, world::entity self, world::entity aim, uint32_t layers, bool flat ) {

	stock::vector3 gap = to - from;
	float away = stock::length ( gap );
	lathe::probe what;
	lathe::hit hit;

	if ( !( away > SENSING_CLOSE ) || layers == 0 )
		return true;

	what.kind = lathe::PROBE_RAY;
	what.flat = flat;
	what.layers = layers;
	what.from = { from.x, from.y, from.z };
	what.direction = { gap.x / away, gap.y / away, gap.z / away };
	what.distance = away;
	what.ignore = world::cells_entity ( self );

	if ( probing_run ( in, what, &hit, nullptr, 1 ) <= 0 )
		return true;

	for ( world::entity met = world::cells_link ( in, hit.what ); met.valid ( ); met = world::hierarchy_parent ( in, met ) )
		if ( met == aim || met == self )
			return true;

	return false;

}

void play::sensing_known ( const world::world& in, world::entity one, stock::list < lathe::sensed >& out ) {

	lathe::senses now;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.senses, now ) )
		return;

	world::store_handle handle = world::cells_handle ( now.known );
	const uint8_t* bytes = world::store_bytes ( in.data, handle );
	int32_t count = bytes ? world::store_size ( in.data, handle ) / static_cast < int32_t > ( sizeof ( lathe::sensed ) ) : 0;

	out.resize ( stock::min ( count, SENSING_KNOWN_MOST ) );

	if ( !out.empty ( ) )
		stock::bytes_copy ( out.data ( ), bytes, out.count ( ) * static_cast < int32_t > ( sizeof ( lathe::sensed ) ) );

}

void play::sensing_forget ( sensing_run& run, float step ) {

	for ( int32_t i = run.known.count ( ) - 1; i >= 0; i-- ) {

		lathe::sensed& one = run.known [ i ];
		bool gone = one.who.valid ( ) && !world::cells_link ( *run.in, one.who ).valid ( );

		if ( one.how == lathe::SENSE_SEEN ) {

			one.seconds += step;

		} else {

			one.seconds = 0.0f;
			one.since += step;
			one.how = one.since > run.now.every ? static_cast < uint32_t > ( lathe::SENSE_REMEMBERED ) : one.how;

		}

		if ( gone || one.since > run.now.memory )
			run.known.remove ( i );

	}

}

void play::sensing_note ( sensing_run& run, world::entity who, stock::vector3 place, uint32_t how ) {

	int32_t at = -1;
	int32_t oldest = -1;

	for ( int32_t i = 0; i < run.known.count ( ); i++ ) {

		const lathe::sensed& one = run.known [ i ];
		stock::vector3 was = { one.place.x, one.place.y, one.place.z };
		bool same = who.valid ( ) ? world::cells_link ( *run.in, one.who ) == who : !one.who.valid ( ) && stock::length_squared ( was - place ) < 1.0f;

		at = same ? i : at;
		oldest = oldest < 0 || one.since > run.known [ oldest ].since ? i : oldest;

	}

	if ( at >= 0 && how == lathe::SENSE_HEARD && run.known [ at ].how == lathe::SENSE_SEEN )
		return;

	if ( at < 0 && run.known.count ( ) >= SENSING_KNOWN_MOST ) {

		run.known.remove ( oldest );
		at = -1;

	}

	if ( at < 0 ) {

		at = run.known.count ( );
		run.known.push ( lathe::sensed ( ) );
		run.known [ at ].who = who.valid ( ) ? world::cells_entity ( who ) : lathe::entity ( );

	}

	run.known [ at ].place = { place.x, place.y, place.z };
	run.known [ at ].how = how;
	run.known [ at ].since = 0.0f;

}

void play::sensing_choose ( sensing_run& run ) {

	int32_t best = -1;
	float least = 0.0f;

	for ( int32_t i = 0; i < run.known.count ( ); i++ ) {

		const lathe::sensed& one = run.known [ i ];
		stock::vector3 place = { one.place.x, one.place.y, one.place.z };
		bool seen = one.how == lathe::SENSE_SEEN;
		bool before = best >= 0 && run.known [ best ].how == lathe::SENSE_SEEN;
		float weight = seen ? stock::length ( place - run.at ) : one.since;

		if ( best >= 0 && ( before == seen ? weight >= least : before ) )
			continue;

		best = i;
		least = weight;

	}

	run.now.how = best < 0 ? static_cast < uint32_t > ( lathe::SENSE_NOTHING ) : run.known [ best ].how;
	run.now.who = best < 0 ? lathe::entity ( ) : run.known [ best ].who;
	run.now.since = best < 0 ? 0.0f : run.known [ best ].since;

	if ( best >= 0 )
		run.now.place = run.known [ best ].place;

}

void play::sensing_lead ( sensing_run& run, const lathe::senses& before ) {

	lathe::mind* mind = run.now.leads ? world::cells_edit < lathe::mind > ( *run.in, run.one, run.in->types.mind ) : nullptr;
	bool sees = run.now.how == lathe::SENSE_SEEN;
	bool saw = before.how == lathe::SENSE_SEEN;
	bool heard = run.now.how == lathe::SENSE_HEARD && run.now.since == 0.0f;

	if ( !mind )
		return;

	if ( sees )
		mind->about = run.now.who;
	else if ( saw )
		mind->about = lathe::entity ( );

	if ( !sees && ( heard || ( saw && run.now.how != lathe::SENSE_NOTHING ) ) )
		mind->goal = run.now.place;

}