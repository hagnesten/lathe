#include "play/winging/winging.h"
#include "play/drawing/drawing.h"
#include "play/navigating/navigating.h"
#include "play/probing/probing.h"
#include "play/sharing/sharing.h"
#include "stock/containers/heap/heap.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "world/store/store.h"

void play::winging_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, WINGING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( WINGING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = winging_tick;
	made.module = -1;

	if ( types ) {

		const int32_t writes [ 3 ] = { types->position, types->rotation, types->nav_flyer_3d };

		sharing_reads ( *types, made.reads );

		if ( types->scene_entry >= 0 )
			made.reads.push ( types->scene_entry );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::winging_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = WINGING_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( step > 0.0 )
		winging_fly ( in, static_cast < float > ( step ) );

}

void play::winging_fly ( world::world& in, float step ) {

	stock::list < world::entity > found;
	stock::list < winging_flyer > all;
	int32_t plans = 0;
	int32_t turn = 0;
	lathe::tick clock;

	navigating_sorted ( in, in.types.nav_flyer_3d, found );

	if ( found.empty ( ) )
		return;

	all.resize ( found.count ( ) );

	if ( world::cells_resource ( in, in.types.tick, clock ) )
		turn = static_cast < int32_t > ( static_cast < uint64_t > ( clock.number ) * WINGING_PLANS % static_cast < uint64_t > ( found.count ( ) ) );

	for ( int32_t k = 0; k < found.count ( ); k++ ) {

		int32_t i = ( k + turn ) % found.count ( );
		winging_flyer& of = all [ i ];

		of.one = found [ i ];
		world::cells_read ( in, of.one, in.types.nav_flyer_3d, of.made );
		of.at = stock::rough ( drawing_place ( in, of.one ).position );
		of.began = of.at;
		winging_path ( in, of.one, of.path );

		lathe::nav_flyer_3d& made = of.made;
		bool stale = !stock::bytes_equal ( &made.target, &made.planned, sizeof ( made.target ) );

		made.wait = made.wait > step ? made.wait - step : 0.0f;

		if ( !made.going ) {

			made.state = lathe::NAV_AGENT_IDLE;

			continue;

		}

		if ( made.state == lathe::NAV_AGENT_MOVING && !stale && made.wait <= 0.0f && made.corner >= 0 && made.corner < of.path.count ( ) )
			winging_watch ( in, of );

		bool lost = made.state == lathe::NAV_AGENT_MOVING && ( of.path.empty ( ) || made.corner >= of.path.count ( ) );
		bool again = made.state == lathe::NAV_AGENT_BLOCKED && made.wait <= 0.0f;

		if ( ( made.state == lathe::NAV_AGENT_IDLE || stale || lost || again ) && plans < WINGING_PLANS ) {

			winging_plan ( in, of );
			plans++;

		}

	}

	winging_part ( all );

	for ( winging_flyer& of : all ) {

		winging_move ( in, of, winging_wanted ( of, step ), step );
		winging_write ( in, of );

	}

}

bool play::winging_clear ( world::world& in, const winging_flyer& of, stock::vector3 from, stock::vector3 to, lathe::hit* met ) {

	lathe::probe what;
	lathe::hit hit;
	stock::vector3 gap = to - from;
	float distance = stock::length ( gap );

	if ( !( distance > 0.0f ) )
		return true;

	what.kind = lathe::PROBE_SWEEP;
	what.layers = of.made.layers;
	what.from = { from.x, from.y, from.z };
	what.direction = { gap.x / distance, gap.y / distance, gap.z / distance };
	what.distance = distance;
	what.shape.shape = lathe::COLLIDER_SPHERE;
	what.shape.radius = stock::max ( of.made.radius, WINGING_RADIUS_LEAST );
	stock::bytes_copy ( &what.ignore, &of.one, 8 );

	bool blocked = probing_run ( in, what, &hit, nullptr, 1 ) > 0;

	if ( met )
		*met = hit;

	return !blocked;

}

bool play::winging_reach ( world::world& in, const winging_flyer& of, stock::vector3 from, stock::vector3& to ) {

	lathe::hit met;
	lathe::hit there;
	lathe::probe what;

	if ( winging_clear ( in, of, from, to, &met ) )
		return true;

	stock::vector3 gap = to - from;
	float far = stock::length ( gap );
	float left = far - met.distance;
	float radius = stock::max ( of.made.radius, WINGING_RADIUS_LEAST );

	if ( !( left <= radius + stock::max ( of.made.stopping, 0.0f ) ) ) {

		what.kind = lathe::PROBE_TOUCHING;
		what.layers = of.made.layers;
		what.from = { to.x, to.y, to.z };
		what.shape.shape = lathe::COLLIDER_SPHERE;
		what.shape.radius = WINGING_RADIUS_LEAST;
		stock::bytes_copy ( &what.ignore, &of.one, 8 );

		if ( !( left <= radius * 2.0f + stock::max ( of.made.cell, WINGING_CELL_LEAST ) ) || probing_run ( in, what, &there, nullptr, 1 ) <= 0 || !( world::cells_link ( in, there.what ) == world::cells_link ( in, met.what ) ) )
			return false;

	}

	to = from + gap * ( stock::max ( met.distance - WINGING_SKIN * 2.0f, 0.0f ) / far );

	return true;

}

uint64_t play::winging_key ( int32_t x, int32_t y, int32_t z ) {

	return ( static_cast < uint64_t > ( x + WINGING_FAR ) << 42 ) | ( static_cast < uint64_t > ( y + WINGING_FAR ) << 21 ) | static_cast < uint64_t > ( z + WINGING_FAR );

}

bool play::winging_find ( world::world& in, const winging_flyer& of, stock::vector3 from, stock::vector3 to, stock::list < stock::vector3 >& out ) {

	stock::list < winging_node > closed;
	stock::table < uint64_t, int32_t > known;
	stock::heap < winging_step > open;
	auto before = [ ] ( const winging_step& a, const winging_step& b ) {

		return a.worth < b.worth || ( a.worth == b.worth && a.order < b.order );

	};
	float cell = stock::max ( stock::is_finite ( of.made.cell ) ? of.made.cell : 1.0f, WINGING_CELL_LEAST );
	float reach = stock::max ( stock::is_finite ( of.made.reach ) ? of.made.reach : 0.0f, 0.0f ) + stock::length ( to - from );
	int32_t order = 0;
	int32_t tried = 0;
	int32_t last = -1;
	stock::vector3 end = to;
	winging_step first;

	out.clear ( );

	if ( !stock::is_finite ( reach ) || reach > cell * static_cast < float > ( WINGING_FAR / 2 ) )
		return false;

	open.push ( first, before );

	while ( !open.empty ( ) && tried < WINGING_SEARCH && last < 0 ) {

		winging_step now = open.pop ( before );
		winging_node node = now.node;
		uint64_t key = winging_key ( node.x, node.y, node.z );
		stock::vector3 at = from + stock::vector3 { static_cast < float > ( node.x ), static_cast < float > ( node.y ), static_cast < float > ( node.z ) } * cell;

		if ( known.has ( key ) )
			continue;

		if ( node.from >= 0 ) {

			const winging_node& above = closed [ node.from ];
			stock::vector3 was = from + stock::vector3 { static_cast < float > ( above.x ), static_cast < float > ( above.y ), static_cast < float > ( above.z ) } * cell;

			tried++;

			if ( !winging_clear ( in, of, was, at ) )
				continue;

		}

		int32_t index = closed.count ( );

		known.set ( key, index );
		closed.push ( node );

		if ( stock::length ( to - at ) <= cell * 1.8f ) {

			end = to;
			tried++;

			if ( winging_reach ( in, of, at, end ) )
				last = index;

		}

		for ( int32_t side = 0; side < 27 && last < 0; side++ ) {

			int32_t dx = side % 3 - 1;
			int32_t dy = side / 3 % 3 - 1;
			int32_t dz = side / 9 - 1;
			winging_step next;

			if ( side == 13 || known.has ( winging_key ( node.x + dx, node.y + dy, node.z + dz ) ) )
				continue;

			next.node = { node.x + dx, node.y + dy, node.z + dz, index, node.walked + cell * stock::sqrt ( static_cast < float > ( dx * dx + dy * dy + dz * dz ) ) };

			stock::vector3 there = from + stock::vector3 { static_cast < float > ( next.node.x ), static_cast < float > ( next.node.y ), static_cast < float > ( next.node.z ) } * cell;
			float left = stock::length ( to - there );

			if ( stock::length ( there - from ) + left > reach * 2.0f )
				continue;

			next.worth = next.node.walked + left * WINGING_EAGER;
			next.order = ++order;
			open.push ( next, before );

		}

	}

	if ( last < 0 )
		return false;

	stock::list < stock::vector3 > back;

	back.push ( end );

	for ( int32_t i = last; i >= 0; i = closed [ i ].from )
		back.push ( from + stock::vector3 { static_cast < float > ( closed [ i ].x ), static_cast < float > ( closed [ i ].y ), static_cast < float > ( closed [ i ].z ) } * cell );

	for ( int32_t i = back.count ( ) - 1; i >= 0; i-- )
		out.push ( back [ i ] );

	return true;

}

void play::winging_pull ( world::world& in, const winging_flyer& of, const stock::list < stock::vector3 >& rough, stock::list < stock::vector3 >& out ) {

	int32_t at = 0;

	out.clear ( );
	out.push ( rough [ 0 ] );

	while ( at < rough.count ( ) - 1 && out.count ( ) < WINGING_CORNERS ) {

		int32_t next = at + 1;
		int32_t stride = 1;

		while ( stride > 0 ) {

			int32_t far = stock::min ( next + stride, rough.count ( ) - 1 );

			if ( far > next && winging_clear ( in, of, rough [ at ], rough [ far ] ) ) {

				next = far;
				stride *= 2;

			} else {

				stride /= 2;

			}

		}

		out.push ( rough [ next ] );
		at = next;

	}

}

void play::winging_plan ( world::world& in, winging_flyer& of ) {

	lathe::nav_flyer_3d& made = of.made;
	stock::vector3 to = { made.target.x, made.target.y, made.target.z };
	stock::vector3 end = to;
	stock::list < stock::vector3 > rough;

	made.planned = made.target;
	made.corner = 1;
	made.wait = WINGING_LOOK;
	made.state = lathe::NAV_AGENT_MOVING;
	of.path.clear ( );
	of.path_changed = true;

	if ( !stock::is_finite ( stock::length_squared ( to - of.at ) ) ) {

		made.state = lathe::NAV_AGENT_BLOCKED;
		made.wait = WINGING_PAUSE;

	} else if ( winging_reach ( in, of, of.at, end ) ) {

		of.path.push ( of.at );
		of.path.push ( end );

	} else if ( winging_find ( in, of, of.at, to, rough ) ) {

		winging_pull ( in, of, rough, of.path );

	} else {

		made.state = lathe::NAV_AGENT_BLOCKED;
		made.wait = WINGING_PAUSE;

	}

}

void play::winging_watch ( world::world& in, winging_flyer& of ) {

	of.made.wait = WINGING_LOOK;

	if ( !winging_clear ( in, of, of.at, of.path [ of.made.corner ] ) )
		of.made.corner = of.path.count ( );

}

stock::vector3 play::winging_wanted ( winging_flyer& of, float step ) {

	lathe::nav_flyer_3d& made = of.made;
	float speed = stock::is_finite ( made.speed ) ? stock::max ( made.speed, 0.0f ) : 0.0f;
	float push = stock::is_finite ( made.acceleration ) ? stock::max ( made.acceleration, 0.0f ) : 0.0f;
	float stopping = stock::is_finite ( made.stopping ) ? stock::max ( made.stopping, 0.0f ) : 0.0f;
	int32_t count = of.path.count ( );

	if ( !made.going || made.state != lathe::NAV_AGENT_MOVING || made.corner < 1 || made.corner >= count )
		return of.push;

	float near = stock::max ( stock::max ( made.radius, 0.0f ) * 0.5f, speed * step );

	while ( made.corner + 1 < count && stock::length ( of.path [ made.corner ] - of.at ) <= near )
		made.corner++;

	bool last = made.corner + 1 >= count;
	stock::vector3 gap = of.path [ made.corner ] - of.at;
	float apart = stock::length ( gap );
	float left = last ? apart - stopping : apart;
	float after = 0.0f;

	if ( last && left <= stock::max ( WINGING_SKIN, speed * step * 0.5f ) ) {

		made.state = lathe::NAV_AGENT_ARRIVED;

		return of.push;

	}

	if ( !( apart > 0.0f ) )
		return of.push;

	stock::vector3 along = gap * ( 1.0f / apart );

	if ( !last ) {

		stock::vector3 then = of.path [ made.corner + 1 ] - of.path [ made.corner ];
		float size = stock::length ( then );
		float turn = size > 0.0f ? stock::dot ( then, along ) / size : 1.0f;

		after = speed * stock::max ( ( turn + 1.0f ) * 0.5f, WINGING_CORNER_LEAST );

	}

	float fast = push > 0.0f ? stock::min ( speed, stock::sqrt ( after * after + 2.0f * push * stock::max ( left, 0.0f ) ) ) : speed;

	fast = last ? stock::min ( fast, stock::max ( left, 0.0f ) / step ) : fast;

	return along * fast + of.push;

}

void play::winging_move ( world::world& in, winging_flyer& of, stock::vector3 wanted, float step ) {

	lathe::nav_flyer_3d& made = of.made;
	float push = stock::is_finite ( made.acceleration ) ? stock::max ( made.acceleration, 0.0f ) : 0.0f;
	stock::vector3 moving = { made.velocity.x, made.velocity.y, made.velocity.z };

	if ( !stock::is_finite ( stock::length_squared ( moving ) ) )
		moving = stock::vector3 ( );

	stock::vector3 change = wanted - moving;
	float size = stock::length ( change );

	moving = push > 0.0f && size > push * step ? moving + change * ( push * step / size ) : wanted;

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		float distance = stock::length ( moving ) * step;
		lathe::hit met;

		if ( !( distance > 0.0f ) )
			break;

		stock::vector3 along = moving * ( step / distance );

		if ( winging_clear ( in, of, of.at, of.at + along * ( distance + WINGING_SKIN ), &met ) ) {

			of.at = of.at + along * distance;

			break;

		}

		stock::vector3 normal = { met.normal.x, met.normal.y, met.normal.z };
		float into = stock::dot ( moving, normal );

		of.at = of.at + along * stock::clamp ( met.distance - WINGING_SKIN, 0.0f, distance );

		if ( into < 0.0f )
			moving = moving - normal * into;
		else if ( met.distance <= 0.0f )
			of.at = of.at + along * distance;

		if ( into >= 0.0f )
			break;

	}

	made.velocity = { moving.x, moving.y, moving.z };

}

void play::winging_part ( stock::list < winging_flyer >& all ) {

	stock::list < uint64_t > keys;
	stock::list < int32_t > order;
	float widest = 0.0f;

	for ( int32_t i = 0; i < all.count ( ); i++ ) {

		uint32_t bits = stock::float_bits ( all [ i ].at.x );

		keys.push ( ( bits & 0x80000000u ) ? ~bits : bits | 0x80000000u );
		order.push ( i );
		widest = stock::max ( widest, all [ i ].made.radius );

	}

	stock::sort_by_keys ( keys, order );

	for ( int32_t a = 0; a < order.count ( ); a++ ) {

		winging_flyer& first = all [ order [ a ] ];

		for ( int32_t b = a + 1; b < order.count ( ); b++ ) {

			winging_flyer& second = all [ order [ b ] ];
			float room = ( first.made.radius + second.made.radius ) * 1.5f;
			stock::vector3 gap = second.at - first.at;

			if ( !( gap.x < ( first.made.radius + widest ) * 1.5f ) )
				break;

			float apart = stock::length ( gap );

			if ( apart >= room )
				continue;

			stock::vector3 away = apart > 0.0001f ? gap * ( 1.0f / apart ) : stock::vector3 { 0.0f, 1.0f, 0.0f };
			float share = ( room - apart ) / room;

			first.push = first.push - away * ( share * stock::max ( first.made.speed, 0.0f ) );
			second.push = second.push + away * ( share * stock::max ( second.made.speed, 0.0f ) );

		}

	}

}

void play::winging_write ( world::world& in, winging_flyer& of ) {

	lathe::nav_flyer_3d& made = of.made;

	if ( of.path_changed ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, &made.path, 8 );
		world::store_put ( in.data, handle, of.path.data ( ), of.path.count ( ) * 12 );
		stock::bytes_copy ( &made.path, &handle, 8 );

	}

	if ( uint8_t* cell = world::world_write ( in, of.one, in.types.nav_flyer_3d ) )
		stock::bytes_copy ( cell, &made, sizeof ( made ) );

	float flat = made.velocity.x * made.velocity.x + made.velocity.z * made.velocity.z;
	bool turning = made.face && flat > WINGING_TURN_LEAST * WINGING_TURN_LEAST;

	if ( of.at == of.began && !turning )
		return;

	float half = 0.5f * stock::atan2 ( made.velocity.x, made.velocity.z );
	stock::quaternion turn = { 0.0f, stock::sin ( half ), 0.0f, stock::cos ( half ) };

	navigating_place ( in, of.one, stock::precise ( of.at ), turning ? &turn : nullptr );

}

bool play::winging_path ( const world::world& in, world::entity one, stock::list < stock::vector3 >& out ) {

	lathe::nav_flyer_3d read;
	world::store_handle handle;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.nav_flyer_3d, read ) )
		return false;

	stock::bytes_copy ( &handle, &read.path, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );
	int32_t count = bytes ? world::store_size ( in.data, handle ) / 12 : 0;

	out.resize ( count );

	if ( count > 0 )
		stock::bytes_copy ( out.data ( ), bytes, count * 12 );

	return count > 0;

}