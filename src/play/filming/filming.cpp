#include "play/filming/filming.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "play/taking/taking.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/bytes/bytes.h"

void play::filming_start ( const world::world& in, world::entity root, double step, int32_t every, filming& out ) {

	stock::list < world::entity > open;

	out = filming ( );
	out.root = root;
	out.within = enclosing_of ( in, root );
	out.place = enclosing_place ( in, root );
	out.every = every;
	out.made.step = step;
	open.push ( root );

	while ( !open.empty ( ) ) {

		const world::entity* below = nullptr;
		world::entity one = open.back ( );

		open.pop ( );
		filming_add ( in, one, out );

		for ( int32_t i = world::hierarchy_children ( in, one, below ) - 1; i >= 0; i-- )
			open.push ( below [ i ] );

	}

	filming_sample ( in, out );

}

void play::filming_add ( const world::world& in, world::entity one, filming& to ) {

	lathe::rigid_body_3d rigid;
	bool moves = world::cells_read ( in, one, in.types.rigid_body_3d, rigid ) && rigid.kind != lathe::BODY_STATIC;
	bool liquid = world::world_has ( in, one, in.types.drops_3d );

	if ( !( enclosing_of ( in, one ) == to.within ) )
		return;

	if ( liquid || draping_soft ( in, one ) ) {

		filming_soft& soft = to.softs.emplace ( );

		soft.one = one;
		soft.liquid = liquid;
		to.made.softs.emplace ( ).path = taking_path ( in, to.root, one );

		return;

	}

	if ( !moves && !world::world_has ( in, one, in.types.breakable_3d ) )
		return;

	filming_body& body = to.bodies.emplace ( );
	physics::take_body& track = to.made.bodies.emplace ( );

	body.one = one;
	body.track = to.made.bodies.count ( ) - 1;
	track.path = taking_path ( in, to.root, one );
	track.moves = moves && rigid.kind == lathe::BODY_DYNAMIC;

}

void play::filming_tick ( const world::world& in, filming& of ) {

	of.made.ticks++;
	filming_sample ( in, of );

}

void play::filming_sample ( const world::world& in, filming& of ) {

	filming_pieces ( in, of );
	filming_bodies ( in, of );
	filming_softs ( in, of );

}

void play::filming_bodies ( const world::world& in, filming& of ) {

	stock::quaternion back = stock::conjugate ( of.place.rotation );

	for ( filming_body& body : of.bodies ) {

		physics::take_body& track = of.made.bodies [ body.track ];
		lathe::broken_3d state;

		if ( body.gone )
			continue;

		if ( !world::entities_alive ( in.entities, body.one ) ) {

			body.gone = true;
			track.gone = of.made.ticks;

			continue;

		}

		world::placed_transform at = enclosing_place ( in, body.one );
		physics::take_key& key = track.keys.emplace ( );

		key.tick = of.made.ticks;
		key.position = stock::rotate ( back, stock::relative ( at.position, of.place.position ) );
		key.rotation = stock::normalize ( back * at.rotation );

		if ( world::cells_read ( in, body.one, in.types.broken_3d, state ) )
			filming_mask ( state, of.made.ticks, track );

	}

}

void play::filming_mask ( const lathe::broken_3d& state, int32_t tick, physics::take_body& to ) {

	physics::take_mask mask;

	mask.tick = tick;
	stock::bytes_copy ( mask.held, state.held, sizeof ( mask.held ) );

	if ( to.masks.empty ( ) )
		to.hit = { state.hit.x, state.hit.y, state.hit.z };
	else if ( stock::bytes_equal ( to.masks.back ( ).held, mask.held, sizeof ( mask.held ) ) )
		return;

	to.masks.push ( mask );

}

void play::filming_pieces ( const world::world& in, filming& of ) {

	stock::list < world::entity > found;

	moving_gather ( in, in.types.broken_3d, found );

	for ( world::entity one : found ) {

		lathe::broken_3d state;
		int32_t from = -1;
		bool known = false;

		world::cells_read ( in, one, in.types.broken_3d, state );

		world::entity whole = world::cells_link ( in, state.from );

		for ( const filming_body& body : of.bodies ) {

			known = known || body.one == one;

			if ( whole.valid ( ) && body.one == whole )
				from = body.track;

		}

		if ( known || from < 0 )
			continue;

		filming_body& body = of.bodies.emplace ( );
		physics::take_body& track = of.made.bodies.emplace ( );

		body.one = one;
		body.track = of.made.bodies.count ( ) - 1;
		track.from = from;
		track.born = of.made.ticks;
		track.moves = true;

	}

}

void play::filming_softs ( const world::world& in, filming& of ) {

	stock::list < drape > drapes;
	stock::list < pour > pours;
	stock::quaternion back = stock::conjugate ( of.place.rotation );
	if ( of.softs.empty ( ) )
		return;

	draping_read ( in, drapes );
	pouring_read ( in, pours );

	for ( int32_t i = 0; i < of.softs.count ( ); i++ ) {

		filming_soft& soft = of.softs [ i ];
		physics::take_soft& track = of.made.softs [ i ];
		stock::list < stock::vector3 > points;
		forming_cloth cloth;
		stock::vector3 from;
		int32_t splits = track.rips.splits.count ( );

		if ( !world::entities_alive ( in.entities, soft.one ) )
			continue;

		if ( soft.liquid )
			pouring_shown ( in, soft.one, pours, points, from );
		else
			draping_shown ( in, soft.one, drapes, cloth, points, from );

		for ( const drape& one : drapes )
			if ( !soft.liquid && one.head.key == bodies_key ( soft.one ) )
				track.rips = one.rips;

		bool torn = track.rips.splits.count ( ) != splits;

		if ( torn )
			track.torn.push ( { of.made.ticks, track.rips.splits.count ( ), track.rips.tears.count ( ) } );

		if ( !torn && of.made.ticks % of.every != 0 )
			continue;

		stock::vector3 shift = stock::relative ( stock::precise ( from ), of.place.position );

		for ( stock::vector3& point : points )
			point = stock::rotate ( back, point + shift );

		filming_frame ( points, of.made.ticks, soft );

	}

}

void play::filming_frame ( const stock::list < stock::vector3 >& points, int32_t tick, filming_soft& to ) {

	stock::list < physics::take_frame >& frames = to.rough.frames;
	stock::list < stock::vector3 >& kept = to.rough.points;

	if ( !frames.empty ( ) ) {

		physics::take_frame last = frames.back ( );

		if ( last.count == points.count ( ) && stock::bytes_equal ( kept.data ( ) + last.first, points.data ( ), static_cast < int64_t > ( points.count ( ) ) * sizeof ( stock::vector3 ) ) ) {

			to.still = tick;

			return;

		}

		if ( to.still > last.tick ) {

			last.tick = to.still;
			frames.push ( last );

		}

	}

	frames.push ( { tick, kept.count ( ), points.count ( ) } );
	kept.add ( points.data ( ), points.count ( ) );

}

void play::filming_finish ( filming& of ) {

	for ( const filming_body& body : of.bodies )
		if ( !body.gone )
			of.made.bodies [ body.track ].gone = of.made.ticks + 1;

	for ( physics::take_body& track : of.made.bodies )
		physics::takes_thin ( track.keys );

	for ( int32_t i = 0; i < of.softs.count ( ); i++ )
		physics::takes_settle ( of.softs [ i ].rough, of.made.softs [ i ] );

}