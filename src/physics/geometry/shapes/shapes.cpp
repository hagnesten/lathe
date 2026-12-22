#include "physics/geometry/shapes/shapes.h"
#include "stock/math/scalar/scalar.h"

physics::mass_facts physics::shapes_mass ( const shape& one, const hull* solid ) {

	mass_facts made;
	stock::vector3 center;
	stock::matrix3 inertia;
	float r = one.radius;

	inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	if ( one.kind == shape_kind::SPHERE ) {

		made.mass = one.density * 4.0f / 3.0f * stock::pi_float * r * r * r;

		float spin = 0.4f * made.mass * r * r;

		inertia = stock::diagonal ( { spin, spin, spin } );

	} else if ( one.kind == shape_kind::CAPSULE ) {

		float h = one.half_height;
		float tube = one.density * stock::pi_float * r * r * 2.0f * h;
		float caps = one.density * 4.0f / 3.0f * stock::pi_float * r * r * r;
		float along = tube * r * r * 0.5f + caps * 0.4f * r * r;
		float across = tube * ( h * h / 3.0f + r * r * 0.25f ) + caps * ( 0.4f * r * r + h * h + 0.75f * h * r );

		made.mass = tube + caps;
		inertia = stock::diagonal ( { across, along, across } );

	} else if ( shapes_is_boxed ( one ) ) {

		stock::vector3 h = one.half;

		made.mass = one.density * 8.0f * h.x * h.y * h.z;

		float third = made.mass / 3.0f;

		inertia = stock::diagonal ( { third * ( h.y * h.y + h.z * h.z ), third * ( h.x * h.x + h.z * h.z ), third * ( h.x * h.x + h.y * h.y ) } );

	} else if ( solid ) {

		made.mass = one.density * solid->volume;
		center = solid->centroid;
		inertia = solid->inertia * one.density;

	}

	made.center = one.offset.position + stock::rotate ( one.offset.rotation, center );
	made.inertia = frames_rotate_inertia ( inertia, one.offset.rotation );

	return made;

}

physics::bounds physics::shapes_bounds ( const shape& one, const hull* solid, const pose& body ) {

	pose placed = pose_multiply ( body, one.offset );
	bounds made;

	if ( one.kind == shape_kind::SPHERE ) {

		made = bounds_grow ( bounds_around ( placed.position ), one.radius );

	} else if ( one.kind == shape_kind::CAPSULE ) {

		stock::vector3 along = pose_vector ( placed, { 0.0f, one.half_height, 0.0f } );

		made = bounds_add ( bounds_around ( placed.position + along ), placed.position - along );
		made = bounds_grow ( made, one.radius );

	} else if ( shapes_is_boxed ( one ) ) {

		stock::matrix3 turn = stock::rotation_matrix ( placed.rotation );
		stock::vector3 reach;

		for ( int32_t c = 0; c < 3; c++ ) {

			stock::vector3 column = stock::abs ( turn.columns [ c ] );
			float size = c == 0 ? one.half.x : c == 1 ? one.half.y : one.half.z;

			reach = reach + column * size;

		}

		made.least = placed.position - reach;
		made.most = placed.position + reach;

	} else if ( solid ) {

		for ( stock::vector3 p : solid->points )
			made = bounds_add ( made, pose_point ( placed, p ) );

	} else {

		made = bounds_around ( placed.position );

	}

	return made;

}

float physics::shapes_reach ( const shape& one, const hull* solid, stock::vector3 center ) {

	float most = 0.0f;

	if ( one.kind == shape_kind::SPHERE ) {

		most = stock::length ( one.offset.position - center ) + one.radius;

	} else if ( one.kind == shape_kind::CAPSULE ) {

		stock::vector3 along = stock::rotate ( one.offset.rotation, { 0.0f, one.half_height, 0.0f } );

		most = stock::max ( stock::length ( one.offset.position + along - center ), stock::length ( one.offset.position - along - center ) ) + one.radius;

	} else if ( shapes_is_boxed ( one ) ) {

		for ( int32_t i = 0; i < 8; i++ ) {

			stock::vector3 corner = { ( i & 1 ) ? one.half.x : -one.half.x, ( i & 2 ) ? one.half.y : -one.half.y, ( i & 4 ) ? one.half.z : -one.half.z };

			most = stock::max ( most, stock::length ( one.offset.position + stock::rotate ( one.offset.rotation, corner ) - center ) );

		}

	} else if ( solid ) {

		for ( stock::vector3 p : solid->points )
			most = stock::max ( most, stock::length ( one.offset.position + stock::rotate ( one.offset.rotation, p ) - center ) );

	}

	return most;

}

physics::proxy physics::shapes_proxy ( const shape& one, const hull* solid, shape_points& room ) {

	proxy made;

	if ( one.kind == shape_kind::SPHERE ) {

		room.points [ 0 ] = { 0.0f, 0.0f, 0.0f };
		made.points = room.points;
		made.count = 1;
		made.radius = one.radius;

	} else if ( one.kind == shape_kind::CAPSULE ) {

		room.points [ 0 ] = { 0.0f, -one.half_height, 0.0f };
		room.points [ 1 ] = { 0.0f, one.half_height, 0.0f };
		made.points = room.points;
		made.count = 2;
		made.radius = one.radius;

	} else if ( shapes_is_boxed ( one ) ) {

		for ( int32_t i = 0; i < 8; i++ )
			room.points [ i ] = { ( i & 1 ) ? one.half.x : -one.half.x, ( i & 2 ) ? one.half.y : -one.half.y, ( i & 4 ) ? one.half.z : -one.half.z };

		made.points = room.points;
		made.count = 8;

	} else if ( solid ) {

		made.points = solid->points.data ( );
		made.count = solid->points.count ( );

	} else {

		room.points [ 0 ] = { 0.0f, 0.0f, 0.0f };
		made.points = room.points;
		made.count = 1;

	}

	return made;

}

bool physics::shapes_is_boxed ( const shape& one ) {

	return one.kind == shape_kind::BOX || one.kind == shape_kind::MESH;

}

bool physics::shapes_is_hull ( const shape& one ) {

	return one.kind == shape_kind::BOX || one.kind == shape_kind::HULL;

}

physics::hull_view physics::shapes_hull_view ( const shape& one, const hull* solid, box_hull& room ) {

	if ( one.kind == shape_kind::HULL && solid )
		return hulls_view ( *solid );

	hulls_box ( one.half, room );

	return hulls_box_view ( room );

}