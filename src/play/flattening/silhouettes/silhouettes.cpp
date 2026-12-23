#include "play/flattening/silhouettes/silhouettes.h"
#include "play/attaching/attaching.h"
#include "play/solids/solids.h"
#include "play/bodies/bodies.h"
#include "physics/geometry/meshes/meshes.h"
#include "world/queries/queries.h"
#include "world/links/transforms/transforms.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "sdk/lathe/lathe.h"

float play::silhouettes_wrap ( float degrees ) {

	if ( !( degrees == degrees ) )
		return 0.0f;

	float wrapped = stock::fmod ( degrees, 360.0f );

	if ( wrapped < 0.0f )
		wrapped += 360.0f;

	return wrapped >= 360.0f ? 0.0f : wrapped;

}

play::flat_view play::silhouettes_view ( float turn ) {

	const float sines [ 4 ] = { 0.0f, 1.0f, 0.0f, -1.0f };
	const float cosines [ 4 ] = { 1.0f, 0.0f, -1.0f, 0.0f };
	flat_view made;
	float wrapped = silhouettes_wrap ( turn );
	float quarters = wrapped / 90.0f;
	float sine = 0.0f;
	float cosine = 1.0f;

	if ( quarters == stock::floor ( quarters ) ) {

		int32_t which = static_cast < int32_t > ( quarters ) % 4;

		sine = sines [ which ];
		cosine = cosines [ which ];

	} else {

		stock::sin_cos ( wrapped * stock::pi_float / 180.0f, sine, cosine );

	}

	made.turn = wrapped;
	made.right = { cosine, 0.0f, -sine };
	made.toward = { sine, 0.0f, cosine };

	return made;

}

stock::vector2 play::silhouettes_place ( const flat_view& view, const stock::vector3d& point ) {

	double x = point.x * static_cast < double > ( view.right.x ) + point.y * static_cast < double > ( view.right.y ) + point.z * static_cast < double > ( view.right.z );
	double y = point.x * static_cast < double > ( view.up.x ) + point.y * static_cast < double > ( view.up.y ) + point.z * static_cast < double > ( view.up.z );

	return { static_cast < float > ( x ), static_cast < float > ( y ) };

}

double play::silhouettes_depth ( const flat_view& view, const stock::vector3d& point ) {

	return point.x * static_cast < double > ( view.toward.x ) + point.y * static_cast < double > ( view.toward.y ) + point.z * static_cast < double > ( view.toward.z );

}

stock::vector3d play::silhouettes_point ( const flat_view& view, double x, double y, double depth ) {

	stock::vector3d made;

	made.x = static_cast < double > ( view.right.x ) * x + static_cast < double > ( view.up.x ) * y + static_cast < double > ( view.toward.x ) * depth;
	made.y = static_cast < double > ( view.right.y ) * x + static_cast < double > ( view.up.y ) * y + static_cast < double > ( view.toward.y ) * depth;
	made.z = static_cast < double > ( view.right.z ) * x + static_cast < double > ( view.up.z ) * y + static_cast < double > ( view.toward.z ) * depth;

	return made;

}

stock::quaternion play::silhouettes_yaw ( float degrees ) {

	return stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, silhouettes_wrap ( degrees ) * stock::pi_float / 180.0f );

}

void play::silhouettes_project ( const world::world& in, const flat_view& view, uint32_t layers, bool meshes, flat_shapes& out, const stock::list < world::moved_transform >* moved ) {

	const int32_t kinds [ 2 ] = { in.types.collider_3d, meshes ? in.types.mesh_3d : TYPES_NONE };
	stock::list < world::entity > found;

	out.outlines.clear ( );
	out.points.clear ( );

	for ( int32_t kind : kinds ) {

		if ( kind < 0 )
			continue;

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, kind, world::query_access::READ );

		while ( world::query_next ( const_cast < world::world& > ( in ), all, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				found.push ( chunk.ids [ r ] );

	}

	stock::sort_stable ( found, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	physics::space scratch;
	uint8_t collider [ SILHOUETTES_COLLIDER_BYTES ] = { };

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		if ( i > 0 && found [ i ] == found [ i - 1 ] )
			continue;

		if ( silhouettes_counts ( in, found [ i ], layers, meshes, collider ) )
			silhouettes_solid ( in, found [ i ], collider, view, scratch, out, moved );

	}

}

bool play::silhouettes_counts ( const world::world& in, world::entity one, uint32_t layers, bool meshes, uint8_t* collider ) {

	if ( ( in.types.rigid_body_2d >= 0 && world::world_has ( in, one, in.types.rigid_body_2d ) ) || ( in.types.collider_2d >= 0 && world::world_has ( in, one, in.types.collider_2d ) ) )
		return false;

	if ( in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d ) ) {

		uint32_t layer = 0;

		stock::bytes_copy ( collider, world::world_read ( in, one, in.types.collider_3d ), SILHOUETTES_COLLIDER_BYTES );
		stock::bytes_copy ( &layer, collider + 44, 4 );

		return layer < 32 && ( layers & ( 1u << layer ) ) != 0;

	}

	if ( !meshes || in.types.mesh_3d < 0 || !world::world_has ( in, one, in.types.mesh_3d ) || ( layers & 1u ) == 0 )
		return false;

	if ( in.types.model_3d >= 0 && world::world_has ( in, one, in.types.model_3d ) )
		return false;

	uint32_t shape = lathe::MESH_3D_CUBE;

	stock::bytes_copy ( &shape, world::world_read ( in, one, in.types.mesh_3d ), 4 );

	if ( shape == lathe::MESH_3D_CARD )
		return false;

	lathe::collider_3d made = solids_collider ( shape );

	stock::bytes_copy ( collider, &made, SILHOUETTES_COLLIDER_BYTES );

	return true;

}

void play::silhouettes_solid ( const world::world& in, world::entity one, const uint8_t* collider, const flat_view& view, physics::space& scratch, flat_shapes& out, const stock::list < world::moved_transform >* moved ) {

	world::placed_transform placed = world::transforms_world ( in, one, moved );
	stock::list < physics::shape > forms;
	physics::shape made;

	if ( in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d ) )
		bodies_shapes ( in, one, placed.scale, false, scratch, forms );
	else if ( bodies_shape_3d ( collider, placed.scale, scratch, made ) )
		forms.push ( made );

	for ( const physics::shape& form : forms )
		silhouettes_form ( in, one, placed, form, view, scratch, out );

}

void play::silhouettes_form ( const world::world& in, world::entity one, const world::placed_transform& placed, const physics::shape& form, const flat_view& view, const physics::space& scratch, flat_shapes& out ) {
	flat_outline made;
	stock::quaternion turn = stock::normalize ( placed.rotation );
	stock::vector3 middle = form.offset.position;
	const uint8_t* rigid = attaching_rigid ( in, one, false );

	auto spot = [ & ] ( stock::vector3 local ) {

		return stock::offset ( placed.position, stock::rotate ( turn, local ) );

	};

	made.owner = one;
	made.key = bodies_key ( one );
	made.friction = form.friction;
	made.bounce = form.restitution;
	made.layer = form.layer;
	made.sensor = form.sensor;
	made.depth = silhouettes_depth ( view, spot ( middle ) );
	made.first = out.points.count ( );

	if ( rigid ) {

		uint32_t kind = TYPES_BODY_DYNAMIC;
		stock::vector3 velocity;

		stock::bytes_copy ( &kind, rigid, 4 );
		stock::bytes_copy ( &velocity, rigid + 20, 12 );
		made.moving = kind != TYPES_BODY_STATIC;
		made.velocity = { stock::dot ( velocity, view.right ), stock::dot ( velocity, view.up ) };

	}

	if ( const physics::mesh* ground = physics::space_mesh_of ( scratch, form ) ) {

		for ( int32_t f = 0; f < physics::meshes_count ( *ground ); f++ ) {

			stock::vector3 corners [ 3 ];
			stock::list < stock::vector2 > projected;

			if ( physics::meshes_hole ( *ground, f ) )
				continue;

			physics::meshes_corners ( *ground, f, corners );

			for ( stock::vector3 corner : corners )
				projected.push ( silhouettes_place ( view, spot ( middle + corner ) ) );

			silhouettes_polygon ( projected, made, out );

		}

		return;

	}

	if ( form.kind == physics::shape_kind::SPHERE ) {

		made.form = flat_form::CIRCLE;
		made.radius = form.radius;
		made.count = 1;
		out.points.push ( silhouettes_place ( view, spot ( middle ) ) );

	} else if ( form.kind == physics::shape_kind::CAPSULE ) {

		stock::vector2 top = silhouettes_place ( view, spot ( middle + stock::vector3 { 0.0f, form.half_height, 0.0f } ) );
		stock::vector2 bottom = silhouettes_place ( view, spot ( middle - stock::vector3 { 0.0f, form.half_height, 0.0f } ) );

		made.radius = form.radius;

		if ( stock::distance ( top, bottom ) <= SILHOUETTES_WELD ) {

			made.form = flat_form::CIRCLE;
			made.count = 1;
			out.points.push ( ( top + bottom ) * 0.5f );

		} else {

			made.form = flat_form::CAPSULE;
			made.count = 2;
			out.points.push ( bottom );
			out.points.push ( top );

		}

	} else {

		stock::list < stock::vector2 > projected;

		if ( form.kind == physics::shape_kind::BOX ) {

			for ( int32_t c = 0; c < 8; c++ ) {

				stock::vector3 corner = { ( c & 1 ) ? form.half.x : -form.half.x, ( c & 2 ) ? form.half.y : -form.half.y, ( c & 4 ) ? form.half.z : -form.half.z };

				projected.push ( silhouettes_place ( view, spot ( middle + corner ) ) );

			}

		} else {

			for ( stock::vector3 point : physics::space_hull_of ( scratch, form )->points )
				projected.push ( silhouettes_place ( view, spot ( middle + point ) ) );

		}

		silhouettes_polygon ( projected, made, out );

		return;

	}

	silhouettes_finish ( out, made );

}

void play::silhouettes_polygon ( const stock::list < stock::vector2 >& projected, flat_outline made, flat_shapes& out ) {

	stock::list < stock::vector2 > hull;

	if ( stock::polygon_hull ( projected.data ( ), projected.count ( ), hull ) < 3 )
		return;

	made.form = flat_form::POLYGON;
	made.first = out.points.count ( );
	made.count = hull.count ( );
	out.points.add ( hull.data ( ), hull.count ( ) );
	silhouettes_finish ( out, made );

}

void play::silhouettes_finish ( flat_shapes& out, flat_outline& made ) {

	const stock::vector2* points = out.points.data ( ) + made.first;

	if ( made.form == flat_form::POLYGON ) {

		made.bounds = stock::polygon_bounds ( points, made.count );
		made.box = stock::polygon_is_box ( points, made.count, SILHOUETTES_WELD, made.bounds );
		made.bounds = stock::polygon_bounds ( points, made.count );

	} else {

		made.bounds = stock::polygon_bounds ( points, made.count );
		made.bounds.low_x -= made.radius;
		made.bounds.low_y -= made.radius;
		made.bounds.high_x += made.radius;
		made.bounds.high_y += made.radius;
		made.box = false;

	}

	out.outlines.push ( made );

}

bool play::silhouettes_mergeable ( const flat_outline& one ) {

	return one.form == flat_form::POLYGON && one.box && !one.moving && !one.sensor;

}

void play::silhouettes_copy ( const flat_shapes& from, int32_t index, flat_shapes& out ) {

	flat_outline made = from.outlines [ index ];

	made.first = out.points.count ( );
	out.points.add ( from.points.data ( ) + from.outlines [ index ].first, from.outlines [ index ].count );
	out.outlines.push ( made );

}

void play::silhouettes_merge ( const flat_shapes& from, flat_shapes& out ) {

	stock::list < int32_t > joined;
	stock::list < stock::polygon_box > boxes;
	stock::list < stock::polygon_box > merged;
	stock::list < int32_t > members;

	out.outlines.clear ( );
	out.points.clear ( );

	for ( int32_t i = 0; i < from.outlines.count ( ); i++ )
		if ( silhouettes_mergeable ( from.outlines [ i ] ) )
			joined.push ( i );

	stock::sort_stable ( joined, [ & ] ( int32_t a, int32_t b ) {

		const flat_outline& first = from.outlines [ a ];
		const flat_outline& second = from.outlines [ b ];

		if ( first.layer != second.layer )
			return first.layer < second.layer;

		if ( first.friction != second.friction )
			return first.friction < second.friction;

		return first.bounce < second.bounce;

	} );

	for ( int32_t at = 0; at < joined.count ( ); ) {

		const flat_outline& lead = from.outlines [ joined [ at ] ];

		members.clear ( );
		boxes.clear ( );

		while ( at < joined.count ( ) ) {

			const flat_outline& next = from.outlines [ joined [ at ] ];

			if ( next.layer != lead.layer || next.friction != lead.friction || next.bounce != lead.bounce )
				break;

			members.push ( joined [ at ] );
			boxes.push ( next.bounds );
			at++;

		}

		stock::polygon_union ( boxes, SILHOUETTES_WELD, merged );

		for ( const stock::polygon_box& box : merged ) {

			int32_t picked = -1;

			for ( int32_t pass = 0; pass < 2 && picked < 0; pass++ ) {

				for ( int32_t m : members ) {

					const stock::polygon_box& own = from.outlines [ m ].bounds;
					bool inside = own.low_x < box.high_x - SILHOUETTES_WELD && box.low_x < own.high_x - SILHOUETTES_WELD && own.low_y < box.high_y - SILHOUETTES_WELD && box.low_y < own.high_y - SILHOUETTES_WELD;

					if ( ( pass == 0 ? inside : stock::polygon_boxes_touch ( own, box, SILHOUETTES_WELD ) ) && ( picked < 0 || from.outlines [ m ].key < from.outlines [ picked ].key ) )
						picked = m;

				}

			}

			flat_outline made = from.outlines [ picked < 0 ? members [ 0 ] : picked ];

			made.first = out.points.count ( );
			made.count = 4;
			made.bounds = box;
			made.box = true;
			out.points.push ( { box.low_x, box.low_y } );
			out.points.push ( { box.high_x, box.low_y } );
			out.points.push ( { box.high_x, box.high_y } );
			out.points.push ( { box.low_x, box.high_y } );
			out.outlines.push ( made );

		}

	}

	for ( int32_t i = 0; i < from.outlines.count ( ); i++ )
		if ( !silhouettes_mergeable ( from.outlines [ i ] ) )
			silhouettes_copy ( from, i, out );

}

bool play::silhouettes_top ( const flat_shapes& shapes, const flat_outline& one, float x, float& top ) {

	if ( x < one.bounds.low_x || x > one.bounds.high_x )
		return false;

	const stock::vector2* points = shapes.points.data ( ) + one.first;
	float low = 0.0f;

	if ( one.form == flat_form::POLYGON )
		return stock::polygon_span ( points, one.count, x, low, top );

	bool found = false;
	float r = one.radius;

	for ( int32_t end = 0; end < one.count; end++ ) {

		float across = x - points [ end ].x;

		if ( stock::abs ( across ) > r )
			continue;

		float height = points [ end ].y + stock::sqrt ( stock::max ( r * r - across * across, 0.0f ) );

		top = found ? stock::max ( top, height ) : height;
		found = true;

	}

	if ( one.form != flat_form::CAPSULE )
		return found;

	stock::vector2 along = points [ 1 ] - points [ 0 ];
	float length = stock::length ( along );

	if ( !( length > 0.0f ) )
		return found;

	stock::vector2 side = stock::perpendicular ( along ) / length;

	if ( side.y < 0.0f )
		side = -side;

	stock::vector2 from = points [ 0 ] + side * r;
	stock::vector2 to = points [ 1 ] + side * r;

	if ( from.x != to.x && x >= stock::min ( from.x, to.x ) && x <= stock::max ( from.x, to.x ) ) {

		float height = from.y + ( to.y - from.y ) * ( ( x - from.x ) / ( to.x - from.x ) );

		top = found ? stock::max ( top, height ) : height;
		found = true;

	}

	return found;

}

int32_t play::silhouettes_ground ( const flat_shapes& shapes, float x, float bottom, float reach, bool touching ) {

	int32_t best = -1;
	float best_top = 0.0f;

	for ( int32_t i = 0; i < shapes.outlines.count ( ); i++ ) {

		const flat_outline& one = shapes.outlines [ i ];
		float top = 0.0f;

		if ( one.sensor || !silhouettes_top ( shapes, one, x, top ) )
			continue;

		if ( top > bottom + reach || ( touching && top < bottom - reach ) )
			continue;

		bool better = best < 0 || top > best_top + SILHOUETTES_WELD;

		if ( !better && top >= best_top - SILHOUETTES_WELD ) {

			const flat_outline& held = shapes.outlines [ best ];

			better = one.depth > held.depth || ( one.depth == held.depth && one.key < held.key );

		}

		if ( !better )
			continue;

		best = i;
		best_top = top;

	}

	return best;

}

void play::silhouettes_add ( const flat_shapes& shapes, physics::space& space, stock::list < world::entity >& owners ) {

	for ( int32_t i = 0; i < shapes.outlines.count ( ); i++ ) {

		const flat_outline& one = shapes.outlines [ i ];
		const stock::vector2* points = shapes.points.data ( ) + one.first;
		physics::body_definition made;
		float middle_x = ( one.bounds.low_x + one.bounds.high_x ) * 0.5f;
		float middle_y = ( one.bounds.low_y + one.bounds.high_y ) * 0.5f;

		made.key = SILHOUETTES_SHAPE_KEY | static_cast < uint64_t > ( i );
		made.kind = one.moving ? physics::body_kind::KINEMATIC : physics::body_kind::STATIC;
		made.locks = BODIES_PLANE;
		made.has_shape = true;
		made.position = { middle_x, middle_y, 0.0f };
		made.collider.friction = one.friction;
		made.collider.restitution = one.bounce;
		made.collider.layer = one.layer;
		made.collider.sensor = one.sensor;

		if ( one.moving )
			made.velocity = { one.velocity.x, one.velocity.y, 0.0f };

		if ( one.form == flat_form::CIRCLE ) {

			made.position = { points [ 0 ].x, points [ 0 ].y, 0.0f };
			made.collider.kind = physics::shape_kind::SPHERE;
			made.collider.radius = stock::max ( one.radius, BODIES_SMALLEST );

		} else if ( one.form == flat_form::CAPSULE ) {

			stock::vector2 along = points [ 1 ] - points [ 0 ];
			stock::vector2 mid = ( points [ 0 ] + points [ 1 ] ) * 0.5f;

			made.position = { mid.x, mid.y, 0.0f };
			made.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::atan2 ( -along.x, along.y ) );
			made.collider.kind = physics::shape_kind::CAPSULE;
			made.collider.radius = stock::max ( one.radius, BODIES_SMALLEST );
			made.collider.half_height = stock::length ( along ) * 0.5f;

		} else if ( one.box ) {

			made.collider.kind = physics::shape_kind::BOX;
			made.collider.half = { stock::max ( ( one.bounds.high_x - one.bounds.low_x ) * 0.5f, BODIES_SMALLEST ), stock::max ( ( one.bounds.high_y - one.bounds.low_y ) * 0.5f, BODIES_SMALLEST ), BODIES_FLAT_DEPTH };

		} else {

			stock::list < stock::vector3 > prism;
			stock::text why;

			for ( int32_t k = 0; k < one.count; k++ ) {

				prism.push ( { points [ k ].x - middle_x, points [ k ].y - middle_y, -BODIES_FLAT_DEPTH } );
				prism.push ( { points [ k ].x - middle_x, points [ k ].y - middle_y, BODIES_FLAT_DEPTH } );

			}

			made.collider.kind = physics::shape_kind::HULL;
			made.collider.hull = physics::space_add_hull ( space, prism.data ( ), prism.count ( ), why );

			if ( made.collider.hull == SHAPES_NO_HULL )
				continue;

		}

		physics::space_add_body ( space, made );
		owners.push ( one.owner );

	}

}

void play::silhouettes_lines ( const flat_shapes& shapes, const flat_view& view, double depth, stock::list < stock::vector3d >& out ) {

	auto line = [ & ] ( stock::vector2 a, stock::vector2 b ) {

		out.push ( silhouettes_point ( view, a.x, a.y, depth ) );
		out.push ( silhouettes_point ( view, b.x, b.y, depth ) );

	};

	auto ring = [ & ] ( stock::vector2 middle, float radius ) {

		for ( int32_t s = 0; s < SILHOUETTES_RING_STEPS; s++ ) {

			float a = 2.0f * stock::pi_float * static_cast < float > ( s ) / static_cast < float > ( SILHOUETTES_RING_STEPS );
			float b = 2.0f * stock::pi_float * static_cast < float > ( s + 1 ) / static_cast < float > ( SILHOUETTES_RING_STEPS );

			line ( middle + stock::vector2 { stock::cos ( a ) * radius, stock::sin ( a ) * radius }, middle + stock::vector2 { stock::cos ( b ) * radius, stock::sin ( b ) * radius } );

		}

	};

	for ( const flat_outline& one : shapes.outlines ) {

		const stock::vector2* points = shapes.points.data ( ) + one.first;

		if ( one.form == flat_form::POLYGON ) {

			for ( int32_t k = 0; k < one.count; k++ )
				line ( points [ k ], points [ ( k + 1 ) % one.count ] );

			continue;

		}

		for ( int32_t k = 0; k < one.count; k++ )
			ring ( points [ k ], one.radius );

		if ( one.form != flat_form::CAPSULE )
			continue;

		stock::vector2 along = points [ 1 ] - points [ 0 ];
		float length = stock::length ( along );

		if ( !( length > 0.0f ) )
			continue;

		stock::vector2 side = stock::perpendicular ( along ) * ( one.radius / length );

		line ( points [ 0 ] + side, points [ 1 ] + side );
		line ( points [ 0 ] - side, points [ 1 ] - side );

	}

}