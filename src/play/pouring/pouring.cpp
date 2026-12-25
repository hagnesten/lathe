#include "play/pouring/pouring.h"
#include "play/bodies/bodies.h"
#include "play/draping/draping.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "play/taking/taking.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/schedule/schedule.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::pouring_ready ( world::world& in, shared_space& of, float step, int64_t tick, stock::list < pour >& before, pour_tick& out ) {

	stock::list < pour_spout > spouts;
	int32_t next = 0;

	moving_gather ( in, in.types.drops_3d, out.found );
	pouring_spouts ( in, spouts );
	out.any = !out.found.empty ( ) || !before.empty ( );

	for ( world::entity one : out.found ) {

		pour_work& job = out.work.emplace ( );
		pour_liquid& what = job.what;
		uint64_t key = bodies_key ( one );
		pour& made = out.now.emplace ( );

		pouring_look_up ( in, one, what );
		what.rule.touch.frame = enclosing_find ( of, enclosing_of ( in, one ) );

		while ( next < before.count ( ) && before [ next ].head.key < key )
			next++;

		if ( next < before.count ( ) && before [ next ].head.key == key && before [ next ].head.box == what.box )
			made = stock::move ( before [ next++ ] );
		else
			pouring_fill ( what, made );

		physics::soft_rips whole;

		job.taken = taking_soft ( in, one, -1, step, made.state, whole );
		made.head.key = key;
		made.head.box = what.box;

		if ( job.taken ) {

			pouring_number ( made );

			continue;

		}

		int32_t count = made.state.points.count ( );

		if ( what.what.keep > 0.0f ) {

			for ( float& age : made.ages )
				age += step;

			pouring_drop ( made, [ & ] ( int32_t i ) {

				return made.ages [ i ] > what.what.keep;

			} );

		}

		for ( const pour_spout& spout : spouts )
			if ( spout.liquid == one )
				pouring_spout ( what, spout, tick, step, made );

		if ( made.state.points.count ( ) != count )
			made.state.quiet = 0.0f;

		what.rule.touch.time = static_cast < double > ( tick ) * static_cast < double > ( step );

	}

}

void play::pouring_items ( pour_tick& from, float step, stock::list < mix_item >& out ) {

	for ( int32_t i = 0; i < from.work.count ( ); i++ ) {

		pour_work& job = from.work [ i ];

		if ( !job.taken )
			mixing_add ( { &job.run.form, &job.what.rule.touch, &job.pins, &from.now [ i ].state, &job.run.soft, &job.what.rule, &job.run }, from.now [ i ].head.key, job.what.mark, from.now [ i ].head.set, step, out );

	}

}

void play::pouring_end ( world::world& in, shared_space& of, float step, pour_tick& from ) {

	for ( const pour_work& job : from.work )
		if ( !job.taken )
			physics::softness_finish ( of.space, job.run.soft, step );

	if ( from.any )
		pouring_save ( in, from.now );

	pouring_measure ( in, from.found, from.now );

}

bool play::pouring_look_up ( const world::world& in, world::entity one, pour_liquid& out ) {

	const uint8_t* bytes = in.types.drops_3d >= 0 ? world::world_read ( in, one, in.types.drops_3d ) : nullptr;

	if ( !bytes )
		return false;

	lathe::drops_3d& what = out.what;
	world::entity within = enclosing_of ( in, one );

	stock::bytes_copy ( &what, bytes, sizeof ( what ) );
	what.spacing = stock::max ( what.spacing, POURING_SPACING_LEAST );
	what.most = stock::clamp ( what.most, 0, FORMS_POINTS_MOST );
	out.place = draping_place ( in, within, one );
	out.size = stock::vector3 { what.size.x, what.size.y, what.size.z } * drawing_place ( in, one ).scale;
	out.rule.spacing = what.spacing;
	out.rule.density = stock::max ( what.density, POURING_LIGHTEST );
	out.rule.thick = stock::max ( what.thick, 0.0f );
	out.rule.cling = stock::max ( what.cling, 0.0f );
	out.rule.touch.thickness = what.spacing * 0.5f;
	out.rule.touch.friction = stock::max ( what.friction, 0.0f );
	out.rule.touch.damping = stock::max ( what.damping, 0.0f );
	out.rule.touch.gravity_scale = what.gravity_scale;
	out.rule.touch.rate = stock::clamp ( what.rate, POURING_RATE_LEAST, POURING_RATE_MOST );
	out.rule.touch.layer = stock::min ( what.layer, static_cast < uint32_t > ( SHAPES_LAYERS - 1 ) );
	out.rule.touch.collide = what.collide;
	out.box = stock::hash_bytes ( &out.size, sizeof ( out.size ), stock::hash_bytes ( &what.spacing, sizeof ( what.spacing ) ) );
	out.mark = stock::hash_bytes ( &what, sizeof ( what ) );

	if ( within.valid ( ) )
		out.box = stock::hash_bytes ( &within, sizeof ( within ), out.box );

	return true;

}

void play::pouring_fill ( const pour_liquid& what, pour& of ) {

	const float sizes [ 3 ] = { what.size.x, what.size.y, what.size.z };
	int32_t counts [ 3 ] = { };

	of = pour ( );
	of.state.from = physics::softness_origin ( what.place.at.position ) + what.place.block;

	for ( int32_t i = 0; i < 3; i++ )
		counts [ i ] = stock::clamp ( stock::floor_to_int32 ( sizes [ i ] / what.what.spacing + 0.01f ), sizes [ i ] > 0.0f ? 1 : 0, FORMS_POINTS_MOST );

	for ( int32_t y = 0; y < counts [ 1 ]; y++ ) {

		for ( int32_t z = 0; z < counts [ 2 ]; z++ ) {

			for ( int32_t x = 0; x < counts [ 0 ]; x++ ) {

				stock::vector3 at = { static_cast < float > ( 2 * x + 1 - counts [ 0 ] ), static_cast < float > ( 2 * y + 1 - counts [ 1 ] ), static_cast < float > ( 2 * z + 1 - counts [ 2 ] ) };

				if ( of.state.points.count ( ) == what.what.most )
					return;

				pouring_add ( what.place, at * ( what.what.spacing * 0.5f ), { }, 0.0f, of );

			}

		}

	}

}

void play::pouring_add ( const physics::far_pose& from, stock::vector3 at, stock::vector3 velocity, float age, pour& to ) {

	stock::vector3 point = physics::pose_point ( physics::far_near ( from, to.state.from ), at );

	to.state.points.push ( point );
	to.state.before.push ( point );
	to.state.velocities.push ( velocity );
	to.ages.push ( age );
	to.serials.push ( to.head.born++ );

}

void play::pouring_number ( pour& of ) {

	of.head.born = of.state.points.count ( );
	of.ages.fill ( of.head.born, 0.0f );
	of.serials.resize ( of.head.born );

	for ( int32_t i = 0; i < of.head.born; i++ )
		of.serials [ i ] = i;

}

void play::pouring_drop ( pour& of, auto&& gone ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < of.state.points.count ( ); i++ ) {

		if ( gone ( i ) )
			continue;

		of.state.points [ kept ] = of.state.points [ i ];
		of.state.before [ kept ] = of.state.before [ i ];
		of.state.velocities [ kept ] = of.state.velocities [ i ];
		of.serials [ kept ] = of.serials [ i ];
		of.ages [ kept++ ] = of.ages [ i ];

	}

	of.state.points.cut ( kept );
	of.state.before.cut ( kept );
	of.state.velocities.cut ( kept );
	of.ages.cut ( kept );
	of.serials.cut ( kept );

}

void play::pouring_spouts ( const world::world& in, stock::list < pour_spout >& out ) {

	stock::list < world::entity > found;

	out.clear ( );
	moving_gather ( in, in.types.liquid_spout_3d, found );

	for ( world::entity one : found ) {

		pour_spout made;

		stock::bytes_copy ( &made.what, world::world_read ( in, one, in.types.liquid_spout_3d ), sizeof ( made.what ) );
		stock::bytes_copy ( &made.liquid, &made.what.liquid, 8 );

		if ( !made.liquid.valid ( ) )
			for ( made.liquid = one; made.liquid.valid ( ) && !world::world_has ( in, made.liquid, in.types.drops_3d ); )
				made.liquid = world::hierarchy_parent ( in, made.liquid );

		made.place = draping_place ( in, enclosing_of ( in, made.liquid ), one );
		out.push ( made );

	}

}

void play::pouring_spout ( const pour_liquid& what, const pour_spout& from, int64_t tick, float step, pour& of ) {

	float square = what.what.spacing * what.what.spacing;
	double rate = static_cast < double > ( stock::abs ( from.what.flow ) ) / static_cast < double > ( square * what.what.spacing * POURING_LITERS );
	int64_t first = static_cast < int64_t > ( rate * static_cast < double > ( tick ) * static_cast < double > ( step ) );
	int64_t last = static_cast < int64_t > ( rate * static_cast < double > ( tick + 1 ) * static_cast < double > ( step ) );

	if ( from.what.flow < 0.0f ) {

		stock::vector3 middle = physics::far_near ( from.place, of.state.from ).position;

		pouring_drop ( of, [ & ] ( int32_t i ) {

			bool taken = first < last && stock::length ( of.state.points [ i ] - middle ) <= from.what.radius;

			first += taken ? 1 : 0;

			return taken;

		} );

		return;

	}

	float wide = stock::max ( from.what.radius, what.what.spacing * 0.5f );
	int32_t places = stock::clamp ( stock::round_to_int32 ( stock::pi_float * wide * wide / square ), 1, FORMS_POINTS_MOST );
	float speed = stock::max ( from.what.speed, from.what.flow / ( POURING_LITERS * static_cast < float > ( places ) * square ) );
	stock::vector3 way = physics::pose_vector ( from.place.at, { 0.0f, -1.0f, 0.0f } );

	if ( of.state.points.empty ( ) )
		of.state.from = physics::softness_origin ( from.place.at.position ) + from.place.block;

	for ( int64_t n = first; n < last && of.state.points.count ( ) < what.what.most; n++ ) {

		double left = static_cast < double > ( tick + 1 ) * static_cast < double > ( step ) - static_cast < double > ( n + 1 ) / rate;
		int32_t slot = static_cast < int32_t > ( n % places );
		float turn = static_cast < float > ( stock::fmod ( static_cast < double > ( slot ) * POURING_TURN, 2.0 * stock::pi ) );
		float out = places == 1 ? 0.0f : wide * stock::sqrt ( ( static_cast < float > ( slot ) + 0.5f ) / static_cast < float > ( places ) );
		stock::vector3 at = { stock::cos ( turn ) * out, -speed * static_cast < float > ( left ), stock::sin ( turn ) * out };

		pouring_add ( from.place, at, way * speed, 0.0f, of );

	}

}

void play::pouring_measure ( world::world& in, const stock::list < world::entity >& liquids, const stock::list < pour >& all ) {

	stock::list < world::entity > meters;

	moving_gather ( in, in.types.liquid_meter_3d, meters );

	for ( world::entity one : meters ) {

		lathe::liquid_meter_3d what;
		world::entity wanted;
		float liters = 0.0f;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.liquid_meter_3d ), sizeof ( what ) );
		stock::bytes_copy ( &wanted, &what.liquid, 8 );

		for ( int32_t i = 0; i < liquids.count ( ); i++ ) {

			pour_liquid how;
			int32_t inside = 0;

			if ( ( wanted.valid ( ) && liquids [ i ] != wanted ) || !pouring_look_up ( in, liquids [ i ], how ) )
				continue;

			physics::far_pose place = draping_place ( in, enclosing_of ( in, liquids [ i ] ), one );

			for ( stock::vector3 point : all [ i ].state.points ) {

				stock::vector3 at = physics::pose_point_back ( place.at, point + ( all [ i ].state.from - place.block ) );

				inside += stock::abs ( at.x ) * 2.0f <= what.size.x && stock::abs ( at.y ) * 2.0f <= what.size.y && stock::abs ( at.z ) * 2.0f <= what.size.z ? 1 : 0;

			}

			liters += static_cast < float > ( inside ) * how.what.spacing * how.what.spacing * how.what.spacing * POURING_LITERS;

		}

		if ( liters != what.liters )
			world::cells_edit < lathe::liquid_meter_3d > ( in, one, in.types.liquid_meter_3d )->liters = liters;

	}

}

void play::pouring_read ( const world::world& in, stock::list < pour >& out ) {

	static_assert ( sizeof ( pour_head ) == POURING_HEAD_BYTES, "a saved liquid has no padding" );

	int32_t size = 0;
	int32_t at = 0;
	const uint8_t* bytes = bodies_saved ( in, BODIES_LIQUIDS, size );

	auto take = [ & ] ( auto& into, int32_t count ) {

		int32_t wide = static_cast < int32_t > ( sizeof ( into [ 0 ] ) );

		if ( count < 0 || count > ( size - at ) / wide )
			return false;

		into.resize ( count );
		stock::bytes_copy ( into.data ( ), bytes + at, count * wide );
		at += count * wide;

		return true;

	};

	out.clear ( );

	while ( at + POURING_HEAD_BYTES <= size ) {

		pour& made = out.emplace ( );

		stock::bytes_copy ( &made.head, bytes + at, POURING_HEAD_BYTES );
		at += POURING_HEAD_BYTES;

		if ( !take ( made.state.points, made.head.count ) || !take ( made.state.before, made.head.count ) || !take ( made.state.velocities, made.head.count ) || !take ( made.ages, made.head.count ) || !take ( made.serials, made.head.count ) ) {

			out.pop ( );

			return;

		}

		made.state.quiet = made.head.quiet;
		made.state.from = made.head.from;

	}

}

void play::pouring_save ( world::world& in, const stock::list < pour >& from ) {

	stock::list < uint8_t > bytes;

	auto put = [ & ] ( const auto& list ) {

		bytes.add ( reinterpret_cast < const uint8_t* > ( list.data ( ) ), list.count ( ) * static_cast < int32_t > ( sizeof ( list [ 0 ] ) ) );

	};

	for ( const pour& one : from ) {

		pour_head head = one.head;

		head.count = one.state.points.count ( );
		head.quiet = one.state.quiet;
		head.from = one.state.from;
		bytes.add ( reinterpret_cast < const uint8_t* > ( &head ), POURING_HEAD_BYTES );
		put ( one.state.points );
		put ( one.state.before );
		put ( one.state.velocities );
		put ( one.ages );
		put ( one.serials );

	}

	bodies_save ( in, BODIES_LIQUIDS, bytes );

}

bool play::pouring_shown ( const world::world& in, world::entity one, const stock::list < pour >& all, stock::list < stock::vector3 >& points, stock::vector3& from ) {

	pour_liquid what;
	pour filled;
	const pour* held = nullptr;
	float blend = in.smooth ? in.smooth->blend : 1.0f;

	points.clear ( );

	if ( !pouring_look_up ( in, one, what ) )
		return false;

	for ( const pour& kept : all )
		if ( kept.head.key == bodies_key ( one ) && kept.head.box == what.box )
			held = &kept;

	if ( !held ) {

		pouring_fill ( what, filled );
		held = &filled;

	}

	from = held->state.from;

	for ( int32_t i = 0; i < held->state.points.count ( ); i++ )
		points.push ( stock::lerp ( held->state.before [ i ], held->state.points [ i ], blend ) );

	return true;

}