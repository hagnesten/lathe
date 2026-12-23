#include "play/taking/taking.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "play/bodies/bodies.h"
#include "play/breaking/breaking.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit play::taking_shelf play::taking_now;

void play::taking_add ( world::schedule& plan, const world::type_registry* types ) {

	world::system_record made;

	made.name = stock::text ( TAKING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = taking_tick;
	made.module = -1;
	made.before.push ( stock::text ( BODIES_SYSTEM ) );

	for ( int32_t i = 0; types && i < types->types.count ( ); i++ )
		made.writes.push ( i );

	world::schedule_add ( plan, made );
	made.name = stock::text ( TAKING_PLACES );
	made.run = taking_places;
	made.before.clear ( );
	made.after.push ( stock::text ( BODIES_SYSTEM ) );
	world::schedule_add ( plan, made );

}

void play::taking_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	stock::list < world::entity > found;
	stock::list < taking_one > all;
	stock::list < taking_row > rows;
	lathe::tick now;

	moving_gather ( in, in.types.take_3d, found );
	world::cells_resource ( in, in.types.tick, now );

	for ( world::entity one : found ) {

		taking_one made;

		if ( !taking_look_up ( in, one, made ) )
			continue;

		if ( !made.what.begun )
			taking_begin ( in, made );

		all.push ( made );

	}

	if ( all.empty ( ) || !( now.step > 0.0 ) )
		return;

	taking_gather ( in, rows );

	for ( taking_one& of : all ) {

		stock::list < taking_row > own;
		bool ended = of.what.playing && taking_advance ( of, now.step );

		for ( const taking_row& row : rows )
			if ( world::cells_link ( in, row.what.by ) == of.one )
				own.push ( row );

		for ( const taking_row& row : own ) {

			if ( row.what.kind == lathe::TAKEN_SOFT )
				continue;

			taking_break ( in, of, row );
			taking_drive ( in, of, row, now.step );

		}

		taking_pieces ( in, of, own );

		if ( ended && of.what.after == lathe::TAKE_LET_GO ) {

			taking_gather ( in, own );
			taking_let_go ( in, of, own );

		}

		world::cells_write ( in, of.one, in.types.take_3d, of.what );

		if ( !ended )
			continue;

		lathe::take_event told;

		told.one = world::cells_entity ( of.one );
		told.at = of.what.at;
		world::events_post ( in, in.types.take_event, &told, sizeof ( told ) );

	}

}

void play::taking_places ( world::system_context& context ) {

	world::world& in = *context.in;
	stock::list < taking_row > rows;
	taking_one of;

	taking_gather ( in, rows );

	for ( const taking_row& row : rows ) {

		world::entity by = world::cells_link ( in, row.what.by );
		stock::vector3d position;
		stock::quaternion rotation;

		if ( row.what.kind == lathe::TAKEN_SOFT || ( !( by == of.one ) && !taking_look_up ( in, by, of ) ) )
			continue;

		if ( !taking_pose ( of, row.what.track, static_cast < double > ( of.what.at ), position, rotation ) || !taking_moved ( in, row.one, position, rotation ) )
			continue;

		world::entity above = world::hierarchy_parent ( in, row.one );

		if ( above.valid ( ) )
			bodies_into_parent ( in, above, position, rotation );

		bodies_put_place ( in, row.one, position, rotation );

	}

}

bool play::taking_find ( const char* path, stock::shared < physics::take >& out, stock::text& why ) {

	stock::text full = animation::shelf_path ( path );
	stock::spin_hold held ( taking_now.guard );

	if ( !taking_now.open )
		taking_now.open = stock::create < stock::list < taking_kept > > ( stock::memory_tag::ASSETS );

	for ( const taking_kept& one : *taking_now.open ) {

		if ( one.full != full )
			continue;

		out = one.made;
		why = one.problem;

		return out.get ( ) != nullptr;

	}

	taking_kept& made = taking_now.open->emplace ( );
	stock::list < uint8_t > bytes;
	physics::take read;

	made.full = full;

	if ( os::file_load ( full, bytes ) != os::file_error::NONE )
		made.problem = stock::text ( "the file cannot be read" );
	else if ( physics::takes_read ( bytes.data ( ), bytes.count ( ), read, made.problem ) )
		made.made = stock::shared < physics::take > ( stock::move ( read ), stock::memory_tag::ASSETS );

	out = made.made;
	why = made.problem;

	return out.get ( ) != nullptr;

}

void play::taking_forget ( const char* path ) {

	stock::text full = animation::shelf_path ( path );
	stock::spin_hold held ( taking_now.guard );

	for ( int32_t i = 0; taking_now.open && i < taking_now.open->count ( ); i++ ) {

		if ( ( *taking_now.open ) [ i ].full != full )
			continue;

		taking_now.open->remove ( i );

		return;

	}

}

void play::taking_close ( ) {

	stock::spin_hold held ( taking_now.guard );

	if ( taking_now.open )
		stock::destroy ( taking_now.open );

	taking_now.open = nullptr;

}

bool play::taking_look_up ( const world::world& in, world::entity one, taking_one& out ) {

	stock::text why;

	out = taking_one ( );

	if ( !world::cells_read ( in, one, in.types.take_3d, out.what ) )
		return false;

	const char* path = world::cells_text ( in, out.what.take );

	if ( !path || !path [ 0 ] || !taking_find ( path, out.made, why ) )
		return false;

	out.one = one;
	out.within = enclosing_of ( in, one );
	out.before = static_cast < double > ( out.what.at );
	out.now = out.before;

	return true;

}

void play::taking_span ( const taking_one& of, double& first, double& last ) {

	double whole = physics::takes_seconds ( *of.made.get ( ) );

	last = of.what.end > 0.0f ? stock::min ( static_cast < double > ( of.what.end ), whole ) : whole;
	first = stock::clamp ( static_cast < double > ( of.what.start ), 0.0, last );

}

void play::taking_begin ( world::world& in, taking_one& of ) {

	const physics::take& made = *of.made.get ( );
	world::placed_transform at = enclosing_place ( in, of.one );
	double first = 0.0;
	double last = 0.0;

	taking_span ( of, first, last );
	of.what.begun = true;
	of.what.back = false;
	of.what.at = static_cast < float > ( of.what.speed < 0.0f ? last : first );
	of.what.place = { at.position.x, at.position.y, at.position.z };
	of.what.turn = { at.rotation.x, at.rotation.y, at.rotation.z, at.rotation.w };
	of.before = static_cast < double > ( of.what.at );
	of.now = of.before;

	for ( int32_t t = 0; t < made.bodies.count ( ); t++ ) {

		if ( made.bodies [ t ].from >= 0 )
			continue;

		world::entity one = taking_entity ( in, of.one, made.bodies [ t ].path );
		lathe::rigid_body_3d rigid;

		if ( !one.valid ( ) )
			continue;

		taking_put ( in, one, of.one, t, lathe::TAKEN_BODY );

		if ( !world::cells_read ( in, one, in.types.rigid_body_3d, rigid ) || rigid.kind != lathe::BODY_DYNAMIC )
			continue;

		rigid.kind = lathe::BODY_KINEMATIC;
		world::cells_write ( in, one, in.types.rigid_body_3d, rigid );

	}

	for ( int32_t t = 0; t < made.softs.count ( ); t++ ) {

		world::entity one = taking_entity ( in, of.one, made.softs [ t ].path );

		if ( one.valid ( ) )
			taking_put ( in, one, of.one, t, lathe::TAKEN_SOFT );

	}

}

bool play::taking_advance ( taking_one& of, double step ) {

	double first = 0.0;
	double last = 0.0;

	taking_span ( of, first, last );

	double now = of.before + static_cast < double > ( of.what.back ? -of.what.speed : of.what.speed ) * step;
	double over = now > last ? now - last : now < first ? first - now : 0.0;
	double span = last - first;
	bool ended = over > 0.0 && ( of.what.after == lathe::TAKE_STAY || of.what.after == lathe::TAKE_LET_GO || !( span > 0.0 ) );

	if ( ended ) {

		now = stock::clamp ( now, first, last );
		of.what.playing = false;

	} else if ( over > 0.0 && of.what.after == lathe::TAKE_RETURN ) {

		now = now > last ? stock::max ( last - over, first ) : stock::min ( first + over, last );
		of.what.back = !of.what.back;

	} else if ( over > 0.0 ) {

		over -= stock::floor ( over / span ) * span;
		now = now > last ? first + over : last - over;

	}

	of.what.jumped = !ended && over > 0.0 && of.what.after == lathe::TAKE_AGAIN;
	of.what.at = static_cast < float > ( now );
	of.now = static_cast < double > ( of.what.at );

	if ( of.what.jumped )
		of.before = of.now;

	return ended;

}

void play::taking_gather ( const world::world& in, stock::list < taking_row >& out ) {

	stock::list < world::entity > found;

	out.clear ( );
	moving_gather ( in, in.types.taken_3d, found );

	for ( world::entity one : found ) {

		taking_row& row = out.emplace ( );

		row.one = one;
		world::cells_read ( in, one, in.types.taken_3d, row.what );

	}

	stock::sort_stable ( out, [ ] ( const taking_row& a, const taking_row& b ) {

		if ( a.what.by.index != b.what.by.index )
			return a.what.by.index < b.what.by.index;

		return a.what.track < b.what.track;

	} );

}

stock::text play::taking_name ( const world::world& in, world::entity one ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.name );
	world::store_handle handle;

	if ( cell )
		stock::bytes_copy ( &handle, cell, sizeof ( handle ) );

	return stock::text ( cell ? world::store_text ( in.data, handle ) : "" );

}

stock::text play::taking_path ( const world::world& in, world::entity root, world::entity one ) {

	stock::text path;

	while ( one.valid ( ) && !( one == root ) ) {

		world::entity above = world::hierarchy_parent ( in, one );
		stock::writer part;
		int32_t before = taking_same_before ( in, above, one );

		part.add ( taking_name ( in, one ) );

		if ( before > 0 )
			part.letter ( '#' ).number ( before );

		if ( !path.empty ( ) )
			part.letter ( '/' ).add ( path );

		path = stock::text ( part.get ( ), part.size ( ) );
		one = above;

	}

	return path;

}

int32_t play::taking_same_before ( const world::world& in, world::entity above, world::entity one ) {

	const world::entity* below = nullptr;
	int32_t count = above.valid ( ) ? world::hierarchy_children ( in, above, below ) : 0;
	int32_t same = 0;
	stock::text wanted = taking_name ( in, one );

	for ( int32_t i = 0; i < count && !( below [ i ] == one ); i++ )
		same += wanted == taking_name ( in, below [ i ] ) ? 1 : 0;

	return same;

}

world::entity play::taking_entity ( const world::world& in, world::entity root, const stock::text& path ) {

	stock::list < world::entity > open;

	open.push ( root );

	for ( int32_t at = 0; at < open.count ( ); at++ ) {

		const world::entity* below = nullptr;
		stock::text here = taking_path ( in, root, open [ at ] );

		if ( here == path )
			return open [ at ];

		if ( !here.empty ( ) && !path.starts ( here.get ( ) ) )
			continue;

		int32_t count = world::hierarchy_children ( in, open [ at ], below );

		for ( int32_t i = 0; i < count; i++ )
			open.push ( below [ i ] );

	}

	return world::entity ( );

}

bool play::taking_pose ( const taking_one& of, int32_t track, double at, stock::vector3d& position, stock::quaternion& rotation ) {

	const physics::take& made = *of.made.get ( );
	stock::vector3 local;
	stock::quaternion turned;

	if ( track < 0 || track >= made.bodies.count ( ) || !physics::takes_pose ( made.bodies [ track ], at / made.step, local, turned ) )
		return false;

	stock::quaternion turn = { of.what.turn.x, of.what.turn.y, of.what.turn.z, of.what.turn.w };

	position = stock::offset ( { of.what.place.x, of.what.place.y, of.what.place.z }, stock::rotate ( turn, local ) );
	rotation = stock::normalize ( turn * turned );

	return true;

}

bool play::taking_moved ( const world::world& in, world::entity one, stock::vector3d position, stock::quaternion rotation ) {

	world::placed_transform at = enclosing_place ( in, one );

	return !stock::bytes_equal ( &at.position, &position, sizeof ( position ) ) || !stock::bytes_equal ( &at.rotation, &rotation, sizeof ( rotation ) );

}

void play::taking_drive ( world::world& in, const taking_one& of, const taking_row& row, double step ) {

	stock::vector3d from;
	stock::vector3d to;
	stock::quaternion turned;
	stock::quaternion turning;
	lathe::rigid_body_3d rigid;

	if ( !taking_pose ( of, row.what.track, of.before, from, turned ) || !taking_pose ( of, row.what.track, of.now, to, turning ) || !world::cells_read ( in, row.one, in.types.rigid_body_3d, rigid ) )
		return;

	stock::quaternion change = turning * stock::conjugate ( turned );
	float side = change.w < 0.0f ? -1.0f : 1.0f;
	stock::vector3 axis = stock::vector3 { change.x, change.y, change.z } * side;
	float size = stock::length ( axis );
	float rate = static_cast < float > ( 1.0 / step );
	stock::vector3 velocity = stock::relative ( to, from ) * rate;
	stock::vector3 spin = size > 0.0f ? axis * ( 2.0f * stock::atan2 ( size, change.w * side ) * rate / size ) : stock::vector3 ( );

	if ( taking_moved ( in, row.one, from, turned ) ) {

		world::entity above = world::hierarchy_parent ( in, row.one );

		if ( above.valid ( ) )
			bodies_into_parent ( in, above, from, turned );

		bodies_put_place ( in, row.one, from, turned );

	}

	if ( stock::bytes_equal ( &rigid.velocity, &velocity, sizeof ( velocity ) ) && stock::bytes_equal ( &rigid.angular_velocity, &spin, sizeof ( spin ) ) )
		return;

	rigid.velocity = { velocity.x, velocity.y, velocity.z };
	rigid.angular_velocity = { spin.x, spin.y, spin.z };
	world::cells_write ( in, row.one, in.types.rigid_body_3d, rigid );

}

void play::taking_break ( world::world& in, const taking_one& of, const taking_row& row ) {

	const physics::take& made = *of.made.get ( );

	if ( row.what.track < 0 || row.what.track >= made.bodies.count ( ) || !world::world_has ( in, row.one, in.types.breakable_3d ) )
		return;

	const physics::take_body& track = made.bodies [ row.what.track ];
	double tick = of.now / made.step;
	const physics::take_mask* mask = physics::takes_mask ( track, tick );
	break_mask held;

	if ( !mask ) {

		breaking_mend ( in, row.one );

		return;

	}

	if ( tick < static_cast < double > ( track.gone ) )
		stock::bytes_copy ( &held, mask->held, sizeof ( held ) );

	breaking_show ( in, row.one, held, track.hit, track.moves );

}

void play::taking_pieces ( world::world& in, const taking_one& of, const stock::list < taking_row >& rows ) {

	const physics::take& made = *of.made.get ( );
	double tick = of.now / made.step;

	for ( int32_t t = 0; t < made.bodies.count ( ); t++ ) {

		const physics::take_body& track = made.bodies [ t ];
		bool alive = track.from >= 0 && static_cast < double > ( track.born ) <= tick && tick < static_cast < double > ( track.gone );
		world::entity known;
		world::entity whole;
		int32_t root = t;

		while ( made.bodies [ root ].from >= 0 )
			root = made.bodies [ root ].from;

		for ( const taking_row& row : rows ) {

			if ( row.what.kind == lathe::TAKEN_PIECE && row.what.track == t )
				known = row.one;

			if ( row.what.kind == lathe::TAKEN_BODY && row.what.track == root )
				whole = row.one;

		}

		if ( known.valid ( ) && !alive )
			world::hierarchy_destroy_tree ( in, known );

		if ( known.valid ( ) || !alive || !whole.valid ( ) || track.masks.empty ( ) )
			continue;

		break_mask first;
		stock::vector3d position;
		stock::quaternion rotation;

		stock::bytes_copy ( &first, track.masks [ 0 ].held, sizeof ( first ) );
		taking_pose ( of, t, of.before, position, rotation );

		world::entity piece = breaking_piece ( in, whole, first, position, rotation );

		if ( !piece.valid ( ) )
			continue;

		taking_row row;

		taking_put ( in, piece, of.one, t, lathe::TAKEN_PIECE );
		row.one = piece;
		row.what.track = t;
		taking_break ( in, of, row );
		taking_drive ( in, of, row, made.step );

	}

}

void play::taking_let_go ( world::world& in, const taking_one& of, const stock::list < taking_row >& rows ) {

	const physics::take& made = *of.made.get ( );

	for ( const taking_row& row : rows ) {

		lathe::rigid_body_3d rigid;

		if ( !( world::cells_link ( in, row.what.by ) == of.one ) )
			continue;

		if ( row.what.kind != lathe::TAKEN_SOFT && row.what.track < made.bodies.count ( ) && made.bodies [ row.what.track ].moves && world::cells_read ( in, row.one, in.types.rigid_body_3d, rigid ) ) {

			rigid.kind = lathe::BODY_DYNAMIC;
			world::cells_write ( in, row.one, in.types.rigid_body_3d, rigid );

		}

		world::world_remove ( in, row.one, in.types.taken_3d );

	}

}

void play::taking_put ( world::world& in, world::entity one, world::entity by, int32_t track, lathe::taken_kind kind ) {

	lathe::taken_3d made;

	made.by = world::cells_entity ( by );
	made.track = track;
	made.kind = kind;
	world::cells_put ( in, one, in.types.taken_3d, made );

}

bool play::taking_soft ( const world::world& in, world::entity one, int32_t rest, float step, physics::soft_state& state, physics::soft_rips& rips ) {

	lathe::taken_3d what;
	taking_one of;

	if ( !world::cells_read ( in, one, in.types.taken_3d, what ) || what.kind != lathe::TAKEN_SOFT || !taking_look_up ( in, world::cells_link ( in, what.by ), of ) )
		return false;

	const physics::take& made = *of.made.get ( );

	if ( what.track < 0 || what.track >= made.softs.count ( ) || !( enclosing_of ( in, one ) == of.within ) )
		return false;

	const physics::take_soft& track = made.softs [ what.track ];
	double tick = of.now / made.step;
	const physics::take_rip* torn = physics::takes_rip ( track, tick );
	int32_t splits = torn ? torn->splits : 0;
	stock::list < stock::vector3 > points;
	stock::quaternion turn = { of.what.turn.x, of.what.turn.y, of.what.turn.z, of.what.turn.w };
	stock::vector3 block;
	stock::vector3 place = physics::frames_split ( { of.what.place.x, of.what.place.y, of.what.place.z }, block );

	physics::takes_points ( track, tick, points );

	if ( rest >= 0 && points.count ( ) != rest + splits )
		return false;

	stock::vector3 from = physics::softness_origin ( place );
	stock::vector3 whole = from + block;

	for ( stock::vector3& point : points )
		point = stock::rotate ( turn, point ) + ( place - from );

	bool known = !of.what.jumped && state.points.count ( ) == points.count ( ) && state.from == whole;

	state.before = known ? state.points : points;
	state.points = stock::move ( points );
	state.from = whole;
	state.quiet = 0.0f;
	state.velocities.resize ( state.points.count ( ) );

	for ( int32_t i = 0; i < state.points.count ( ); i++ )
		state.velocities [ i ] = ( state.points [ i ] - state.before [ i ] ) / step;

	rips = physics::soft_rips ( );

	for ( int32_t i = 0; i < splits; i++ )
		rips.splits.push ( track.rips.splits [ i ] );

	for ( int32_t i = 0; torn && i < torn->tears; i++ )
		rips.tears.push ( track.rips.tears [ i ] );

	return true;

}