#include "tests/physics_tests/physics_tests.h"
#include "tests/math_space_tests/math_space_tests.h"
#include "physics/geometry/distance/distance.h"
#include "physics/collision/tree/tree.h"
#include "physics/collision/casting/casting.h"
#include "physics/dynamics/queries/queries.h"
#include "stock/numbers/random/random.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

physics::shape tests::physics_sphere ( float radius ) {

	physics::shape made;

	made.kind = physics::shape_kind::SPHERE;
	made.radius = radius;

	return made;

}

physics::shape tests::physics_capsule ( float radius, float half_height ) {

	physics::shape made;

	made.kind = physics::shape_kind::CAPSULE;
	made.radius = radius;
	made.half_height = half_height;

	return made;

}

physics::shape tests::physics_box ( float x, float y, float z ) {

	physics::shape made;

	made.kind = physics::shape_kind::BOX;
	made.half = { x, y, z };

	return made;

}

physics::pose tests::physics_at ( float x, float y, float z ) {

	physics::pose made;

	made.position = { x, y, z };

	return made;

}

physics::pose tests::physics_turned ( float x, float y, float z, stock::vector3 axis, float angle ) {

	physics::pose made;

	made.position = { x, y, z };
	made.rotation = stock::axis_angle ( axis, angle );

	return made;

}

bool tests::physics_near ( float a, float b, float slack ) {

	return stock::abs ( a - b ) <= slack;

}

bool tests::physics_near ( stock::vector3 a, stock::vector3 b, float slack ) {

	return stock::near ( a, b, slack );

}

void tests::physics_cube_points ( float half, stock::list < stock::vector3 >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < 8; i++ )
		out.push ( { ( i & 1 ) ? half : -half, ( i & 2 ) ? half : -half, ( i & 4 ) ? half : -half } );

}

void tests::physics_box_topology_is_closed ( check& report ) {

	physics::box_hull box;

	physics::hulls_box ( { 0.5f, 1.0f, 1.5f }, box );

	physics::hull_view view = physics::hulls_box_view ( box );
	bool joined = true;
	bool outward = true;

	for ( int32_t e = 0; e < view.edge_count; e++ ) {

		const physics::hull_edge& edge = view.edges [ e ];
		const physics::hull_edge& twin = view.edges [ edge.twin ];

		joined = joined && twin.twin == e && twin.origin == view.edges [ edge.next ].origin && view.edges [ edge.next ].face == edge.face && twin.face != edge.face;

	}

	for ( int32_t f = 0; f < view.face_count; f++ ) {

		const physics::hull_face& face = view.faces [ f ];
		int32_t first = face.edge;
		stock::vector3 a = view.points [ view.edges [ first ].origin ];
		stock::vector3 b = view.points [ view.edges [ view.edges [ first ].next ].origin ];
		stock::vector3 c = view.points [ view.edges [ view.edges [ view.edges [ first ].next ].next ].origin ];
		stock::vector3 turn = stock::normalize ( stock::cross ( b - a, c - b ) );

		outward = outward && physics_near ( turn, face.normal, 1.0e-5f ) && physics_near ( stock::dot ( face.normal, a ), face.offset, 1.0e-5f );

		for ( int32_t i = 0; i < view.point_count; i++ )
			outward = outward && stock::dot ( face.normal, view.points [ i ] ) <= face.offset + 1.0e-5f;

	}

	report.expect ( joined, "every box edge has a twin running the other way on another face" );
	report.expect ( outward, "every box face winds counterclockwise seen from outside and holds the box behind it" );
	report.expect ( view.point_count - view.edge_count / 2 + view.face_count == 2, "a box has eight corners, twelve edges and six faces" );

}

void tests::physics_hulls_build_cubes_and_drop_inner_points ( check& report ) {

	stock::list < stock::vector3 > points;
	physics::hull made;
	stock::text why;

	physics_cube_points ( 0.5f, points );
	points.push ( { 0.0f, 0.0f, 0.0f } );
	points.push ( { 0.1f, 0.2f, -0.3f } );
	points.push ( { 0.5f, 0.0f, 0.0f } );
	points.push ( { 0.5f, 0.5f, 0.0f } );
	points.push ( { -0.25f, 0.5f, 0.25f } );

	if ( !report.expect ( physics::hulls_build ( points.data ( ), points.count ( ), made, why ), why.get ( ) ) )
		return;

	report.same ( made.points.count ( ), 8, "a cube's hull keeps only its eight corners" );
	report.same ( made.faces.count ( ), 6, "and merges its twelve triangles into six square faces" );
	report.same ( made.edges.count ( ), 24, "with twenty-four half edges" );
	report.close ( made.volume, 1.0, 1.0e-5, "a unit cube holds one cubic meter" );
	report.expect ( physics_near ( made.centroid, { 0.0f, 0.0f, 0.0f }, 1.0e-5f ), "its middle is its center" );
	report.close ( made.inertia.columns [ 0 ].x, 1.0 / 6.0, 1.0e-5, "its inertia per unit density is a sixth about each axis" );
	report.close ( made.inertia.columns [ 1 ].x, 0.0, 1.0e-5, "with no products of inertia" );
	report.expect ( physics::hulls_check ( made, why ), why.get ( ) );

	for ( const physics::hull_face& face : made.faces ) {

		int32_t corners = 0;
		int32_t edge = face.edge;

		do {

			corners++;
			edge = made.edges [ edge ].next;

		} while ( edge != face.edge && corners < 64 );

		report.same ( corners, 4, "every face of the cube has four corners" );

	}

}

void tests::physics_hulls_hold_corners_nearly_level_with_a_face ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 31 );
	int32_t sound = 0;
	int32_t held = 0;

	for ( int32_t cloud = 0; cloud < 2000; cloud++ ) {

		stock::list < stock::vector3 > points;
		stock::vector3 rims [ 2 ] [ 12 ];
		stock::vector3 along = stock::normalize ( stock::vector3 { stock::random_between ( dice, -1.0f, 1.0f ), stock::random_between ( dice, 0.2f, 1.0f ), stock::random_between ( dice, -1.0f, 1.0f ) } );
		stock::vector3 across = stock::normalize ( stock::cross ( along, { 1.0f, 0.0f, 0.0f } ) );
		stock::vector3 over = stock::cross ( along, across );
		float narrow = stock::random_between ( dice, 0.3f, 1.0f );
		physics::hull made;
		stock::text why;
		float outside = 0.0f;

		for ( int32_t side = 0; side < 12; side++ ) {

			float turn = static_cast < float > ( side ) * 0.5235988f;
			stock::vector3 out = across * stock::cos ( turn ) + over * stock::sin ( turn );

			rims [ 0 ] [ side ] = out * 0.3f;
			rims [ 1 ] [ side ] = out * ( 0.3f * narrow ) + along * 0.4f;

		}

		for ( int32_t side = 0; side < 12; side++ ) {

			for ( int32_t rim = 0; rim < 2; rim++ ) {

				float share = stock::random_between ( dice, 0.0f, 1.0f );

				points.push ( rims [ rim ] [ side ] );
				points.push ( rims [ rim ] [ side ] * ( 1.0f - share ) + rims [ rim ] [ ( side + 1 ) % 12 ] * share );
				points.push ( rims [ 0 ] [ side ] * ( 1.0f - share ) + rims [ 1 ] [ side ] * share );

			}

		}

		sound += physics::hulls_build ( points.data ( ), points.count ( ), made, why ) && physics::hulls_check ( made, why ) ? 1 : 0;

		for ( stock::vector3 point : points )
			for ( const physics::hull_face& face : made.faces )
				outside = stock::max ( outside, stock::dot ( face.normal, point ) - face.offset );

		held += outside < 0.00001f ? 1 : 0;

	}

	report.same ( sound, 2000, "two thousand cones cut short, with corners along their edges, make sound hulls" );
	report.same ( held, 2000, "and every corner lies inside its hull" );

}

void tests::physics_hulls_refuse_degenerate_points ( check& report ) {

	physics::hull made;
	stock::text why;
	const stock::vector3 three [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
	const stock::vector3 same [ 5 ] = { { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, 3.0f } };
	const stock::vector3 line [ 5 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 2.0f, 2.0f, 2.0f }, { -1.0f, -1.0f, -1.0f }, { 0.5f, 0.5f, 0.5f } };
	const stock::vector3 flat [ 6 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 1.0f }, { 0.5f, 0.0f, 0.3f }, { 2.0f, 0.0f, -1.0f } };
	stock::vector3 broken [ 4 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

	broken [ 2 ].y = stock::float_nan;

	report.expect ( !physics::hulls_build ( three, 3, made, why ) && why == "a hull needs at least four points", "three points make no hull" );
	report.expect ( !physics::hulls_build ( same, 5, made, why ) && why == "all the points are the same", "five copies of one point make no hull" );
	report.expect ( !physics::hulls_build ( line, 5, made, why ) && why == "the points lie on one line", "points on a line make no hull" );
	report.expect ( !physics::hulls_build ( flat, 6, made, why ) && why == "the points lie in one plane", "points in a plane make no hull" );
	report.expect ( !physics::hulls_build ( broken, 4, made, why ) && why == "a point is not a finite number", "a point that is not a number makes no hull" );
	report.expect ( made.points.empty ( ) && made.faces.empty ( ), "a refused hull is left empty" );

}

void tests::physics_hulls_of_round_clouds_hold_every_point ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 77 );
	stock::list < stock::vector3 > points;
	physics::hull made;
	stock::text why;

	for ( int32_t i = 0; i < 300; i++ ) {

		stock::vector3 way = stock::normalize ( stock::vector3 { stock::random_between ( dice, -1.0f, 1.0f ), stock::random_between ( dice, -1.0f, 1.0f ), stock::random_between ( dice, -1.0f, 1.0f ) } );
		float size = i % 3 == 0 ? stock::random_between ( dice, 0.0f, 0.9f ) : 1.0f;

		points.push ( way * size );

	}

	if ( !report.expect ( physics::hulls_build ( points.data ( ), points.count ( ), made, why ), why.get ( ) ) )
		return;

	bool inside = true;

	for ( stock::vector3 p : points )
		for ( const physics::hull_face& face : made.faces )
			inside = inside && stock::dot ( face.normal, p ) - face.offset <= 1.0e-4f;

	report.expect ( physics::hulls_check ( made, why ), why.get ( ) );
	report.expect ( inside, "every point of a round cloud lies inside its hull" );
	report.expect ( made.volume > 0.8f * 4.18879f && made.volume < 4.18879f, "and the hull holds nearly the whole ball" );
	report.expect ( made.points.count ( ) <= 200 && made.points.count ( ) > 50, "the points inside the ball are dropped" );

}

void tests::physics_prisms_and_pyramids_have_their_volume ( check& report ) {

	physics::hull prism;
	physics::hull pyramid;
	stock::text why;
	float slice = 2.0f * stock::pi_float / 16.0f;
	float area = 0.5f * 16.0f * 0.25f * stock::sin ( slice );

	report.expect ( physics::hulls_prism ( 0.5f, 2.0f, 16, prism ) && physics::hulls_check ( prism, why ), why.get ( ) );
	report.expect ( physics::hulls_pyramid ( 0.5f, 1.0f, 16, pyramid ) && physics::hulls_check ( pyramid, why ), why.get ( ) );
	report.close ( prism.volume, area * 2.0f, 1.0e-4, "a sixteen-sided prism holds its base times its height" );
	report.close ( pyramid.volume, area / 3.0f, 1.0e-4, "a sixteen-sided pyramid holds a third of its base times its height" );
	report.close ( pyramid.centroid.y, -0.25, 1.0e-4, "and its middle is a quarter of the way up" );
	report.same ( prism.faces.count ( ), 18, "a prism has its sides and two caps" );
	report.same ( pyramid.points.count ( ), 17, "a pyramid has its base corners and a tip" );

}

void tests::physics_masses_follow_the_shapes ( check& report ) {

	physics::shape ball = physics_sphere ( 0.5f );
	physics::shape brick = physics_box ( 0.5f, 1.0f, 1.5f );
	physics::shape pill = physics_capsule ( 0.5f, 0.5f );
	stock::list < stock::vector3 > points;
	physics::hull cube;
	stock::text why;

	brick.density = 2.0f;

	physics::mass_facts round = physics::shapes_mass ( ball, nullptr );
	physics::mass_facts block = physics::shapes_mass ( brick, nullptr );
	physics::mass_facts tube = physics::shapes_mass ( pill, nullptr );

	report.close ( round.mass, 523.5988, 1.0e-2, "a ball half a meter across of water weighs 523.6 kg" );
	report.close ( round.inertia.columns [ 0 ].x, 0.4 * 523.5988 * 0.25, 1.0e-2, "and turns with two fifths of its mass times its radius squared" );
	report.close ( block.mass, 12.0, 1.0e-4, "a box takes its density times its volume" );
	report.close ( block.inertia.columns [ 0 ].x, 13.0, 1.0e-4, "and a third of its mass times the other two half sizes squared about x" );
	report.close ( block.inertia.columns [ 1 ].y, 10.0, 1.0e-4, "about y" );
	report.close ( block.inertia.columns [ 2 ].z, 5.0, 1.0e-4, "and about z" );
	report.close ( tube.mass, 1308.997, 1.0e-1, "a capsule weighs its tube and its two caps" );
	report.close ( tube.inertia.columns [ 1 ].y, 150.535, 1.0e-2, "and turns about its length as a tube and a ball" );

	physics_cube_points ( 0.5f, points );
	physics::hulls_build ( points.data ( ), points.count ( ), cube, why );

	physics::shape solid;

	solid.kind = physics::shape_kind::HULL;
	solid.hull = 0;
	solid.offset.position = { 1.0f, 0.0f, 0.0f };

	physics::mass_facts hulled = physics::shapes_mass ( solid, &cube );

	report.close ( hulled.mass, 1000.0, 1.0e-2, "a cube hull of water weighs a metric ton" );
	report.close ( hulled.inertia.columns [ 2 ].z, 1000.0 / 6.0, 1.0e-2, "and turns like a box of the same size" );
	report.expect ( physics_near ( hulled.center, { 1.0f, 0.0f, 0.0f }, 1.0e-5f ), "a moved shape moves the center of mass with it" );

	physics::body heavy;

	heavy.kind = physics::body_kind::DYNAMIC;
	heavy.has_shape = true;
	heavy.collider = physics_box ( 0.5f, 0.5f, 0.5f );
	physics::bodies_mass ( heavy, nullptr, 2.0f );
	report.close ( heavy.inverse_mass, 0.5, 1.0e-6, "a given mass replaces the shape's" );
	report.close ( heavy.inverse_inertia.columns [ 0 ].x, 3.0, 1.0e-4, "and scales its inertia to match" );

	physics::body fixed;

	fixed.kind = physics::body_kind::STATIC;
	fixed.has_shape = true;
	physics::bodies_mass ( fixed, nullptr, 5.0f );
	report.expect ( fixed.inverse_mass == 0.0f && fixed.inverse_inertia.columns [ 0 ].x == 0.0f, "a static body never moves" );

}

void tests::physics_distance_finds_gaps_and_overlaps ( check& report ) {

	const stock::vector3 origin [ 1 ] = { { 0.0f, 0.0f, 0.0f } };
	const stock::vector3 far [ 1 ] = { { 2.0f, 0.0f, 0.0f } };
	stock::vector3 corners [ 8 ];
	const stock::vector3 bar [ 2 ] = { { -2.0f, 3.0f, 0.0f }, { 2.0f, 3.0f, 0.0f } };
	physics::proxy first;
	physics::proxy second;
	physics::proxy box;
	physics::proxy segment;

	for ( int32_t i = 0; i < 8; i++ )
		corners [ i ] = { ( i & 1 ) ? 1.0f : -1.0f, ( i & 2 ) ? 1.0f : -1.0f, ( i & 4 ) ? 1.0f : -1.0f };

	first.points = origin;
	first.count = 1;
	first.radius = 0.5f;
	second.points = far;
	second.count = 1;
	second.radius = 0.25f;
	box.points = corners;
	box.count = 8;
	segment.points = bar;
	segment.count = 2;

	physics::distance_result spheres = physics::distance_between ( first, second, physics::pose ( ) );

	report.close ( spheres.distance, 1.25, 1.0e-6, "two balls are apart by their centers less their radii" );
	report.expect ( physics_near ( spheres.normal, { 1.0f, 0.0f, 0.0f }, 1.0e-6f ) && physics_near ( spheres.point_a, { 0.5f, 0.0f, 0.0f }, 1.0e-6f ) && physics_near ( spheres.point_b, { 1.75f, 0.0f, 0.0f }, 1.0e-6f ), "and their nearest points face each other" );

	stock::vector3 probe [ 1 ] = { { 3.0f, 2.0f, 0.0f } };
	physics::proxy point;

	point.points = probe;
	point.count = 1;

	physics::distance_result corner = physics::distance_between ( box, point, physics::pose ( ) );

	report.close ( corner.distance, 2.2360680, 1.0e-5, "a point beyond a box edge is measured to the edge" );
	report.expect ( physics_near ( corner.point_a, { 1.0f, 1.0f, 0.0f }, 1.0e-5f ), "and the nearest point is on that edge" );

	probe [ 0 ] = { 0.5f, 0.0f, 0.0f };

	report.expect ( physics::distance_between ( box, point, physics::pose ( ) ).overlap, "a point inside a box overlaps it" );

	physics::distance_result bar_gap = physics::distance_between ( segment, box, physics::pose ( ) );

	report.close ( bar_gap.distance, 2.0, 1.0e-5, "a bar over a box is measured straight down" );
	report.expect ( physics_near ( bar_gap.normal, { 0.0f, -1.0f, 0.0f }, 1.0e-5f ), "and the normal points from the bar to the box" );

	physics::distance_result turned = physics::distance_between ( first, box, physics_turned ( 3.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.25f * stock::pi_float ) );

	report.close ( turned.distance, 3.0 - 1.4142136 - 0.5, 1.0e-5, "a box turned to point a corner is measured to the corner" );

}

void tests::physics_tree_queries_match_brute_force ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 9 );
	physics::tree boxes;
	stock::list < int32_t > leaves;
	stock::list < uint8_t > alive;

	auto random_box = [ & ] ( ) {

		stock::vector3 center = { stock::random_between ( dice, -50.0f, 50.0f ), stock::random_between ( dice, -50.0f, 50.0f ), stock::random_between ( dice, -50.0f, 50.0f ) };
		stock::vector3 half = { stock::random_between ( dice, 0.1f, 3.0f ), stock::random_between ( dice, 0.1f, 3.0f ), stock::random_between ( dice, 0.1f, 3.0f ) };
		physics::bounds made;

		made.least = center - half;
		made.most = center + half;

		return made;

	};

	for ( int32_t i = 0; i < 300; i++ ) {

		leaves.push ( physics::tree_insert ( boxes, physics::bounds_grow ( random_box ( ), 0.1f ), i ) );
		alive.push ( 1 );

	}

	for ( int32_t i = 0; i < 150; i++ )
		physics::tree_move ( boxes, leaves [ i * 2 ], random_box ( ), 0.1f );

	for ( int32_t i = 0; i < 60; i++ ) {

		physics::tree_remove ( boxes, leaves [ i * 5 ] );
		alive [ i * 5 ] = 0;

	}

	report.expect ( physics::tree_valid ( boxes ), "the tree stays whole through inserts, moves and removals" );
	report.expect ( physics::tree_height ( boxes ) <= 20, "and stays shallow" );

	bool same = true;
	bool rays = true;

	for ( int32_t q = 0; q < 40; q++ ) {

		physics::bounds area = random_box ( );
		stock::list < int32_t > found;
		stock::list < int32_t > wanted;

		physics::tree_query ( boxes, area, found );

		for ( int32_t i = 0; i < leaves.count ( ); i++ )
			if ( alive [ i ] && physics::bounds_overlap ( boxes.nodes [ leaves [ i ] ].box, area ) )
				wanted.push ( i );

		stock::sort_stable ( found, [ ] ( int32_t a, int32_t b ) {

			return a < b;

		} );

		same = same && found.count ( ) == wanted.count ( );

		for ( int32_t i = 0; same && i < found.count ( ); i++ )
			same = found [ i ] == wanted [ i ];

		stock::vector3 from = { stock::random_between ( dice, -60.0f, 60.0f ), stock::random_between ( dice, -60.0f, 60.0f ), stock::random_between ( dice, -60.0f, 60.0f ) };
		stock::vector3 way = { stock::random_between ( dice, -60.0f, 60.0f ), stock::random_between ( dice, -60.0f, 60.0f ), stock::random_between ( dice, -60.0f, 60.0f ) };

		found.clear ( );
		wanted.clear ( );
		physics::tree_ray ( boxes, from, way, 1.0f, found );

		for ( int32_t i = 0; i < leaves.count ( ); i++ )
			if ( alive [ i ] && physics::bounds_ray ( boxes.nodes [ leaves [ i ] ].box, from, way, 1.0f ) )
				wanted.push ( i );

		rays = rays && found.count ( ) == wanted.count ( );

	}

	report.expect ( same, "a box query finds exactly the leaves a full search finds" );
	report.expect ( rays, "and so does a ray" );

}

void tests::physics_every_shape_pair_is_apart_touching_or_deep ( check& report ) {

	stock::list < stock::vector3 > points;
	physics::hull cube;
	stock::text why;
	physics::collide_room room;
	const char* names [ 4 ] = { "sphere", "capsule", "box", "hull" };
	const float reach [ 4 ] = { 0.5f, 0.7f, 0.5f, 0.5f };
	const float gaps [ 3 ] = { 0.5f, 0.0f, -0.1f };
	physics::shape shapes [ 4 ] = { physics_sphere ( 0.5f ), physics_capsule ( 0.3f, 0.4f ), physics_box ( 0.5f, 0.5f, 0.5f ), physics::shape ( ) };

	physics_cube_points ( 0.5f, points );
	physics::hulls_build ( points.data ( ), points.count ( ), cube, why );
	shapes [ 3 ].kind = physics::shape_kind::HULL;
	shapes [ 3 ].hull = 0;

	for ( int32_t a = 0; a < 4; a++ ) {

		for ( int32_t b = 0; b < 4; b++ ) {

			for ( float gap : gaps ) {

				physics::manifold found;
				float height = reach [ a ] + reach [ b ] + gap;
				float aside = a >= 2 || b >= 2 ? 0.1f : 0.0f;

				physics::manifolds_collide ( shapes [ a ], a == 3 ? &cube : nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), shapes [ b ], b == 3 ? &cube : nullptr, physics_at ( aside, height, -aside * 0.5f ), 0.02f, room, found );

				bool fine = gap > 0.1f ? found.count == 0 : found.count > 0 && physics_near ( found.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-3f );

				for ( int32_t k = 0; gap <= 0.1f && k < found.count; k++ )
					fine = fine && physics_near ( found.points [ k ].separation, gap, 2.0e-3f );

				stock::writer line;

				line.add ( names [ a ] ).add ( " and " ).add ( names [ b ] ).add ( gap > 0.1f ? " apart have no contact" : gap == 0.0f ? " touching meet with no gap" : " overlapping report the depth" );
				line.add ( ", got " ).number ( found.count ).add ( " points" );

				if ( found.count > 0 )
					line.add ( ", separation " ).real ( found.points [ 0 ].separation ).add ( ", normal y " ).real ( found.normal.y );

				report.expect ( fine, line.get ( ) );

			}

		}

	}

}

void tests::physics_resting_boxes_give_four_steady_points ( check& report ) {

	physics::collide_room room;
	physics::manifold found;
	physics::shape ground = physics_box ( 2.0f, 0.5f, 2.0f );
	physics::shape crate = physics_box ( 0.5f, 0.5f, 0.5f );

	physics::manifolds_collide ( ground, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), crate, nullptr, physics_at ( 0.0f, 0.99f, 0.0f ), 0.02f, room, found );

	if ( !report.same ( found.count, 4, "a box resting on a box touches at its four corners" ) )
		return;

	bool flat = physics_near ( found.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-5f );
	uint32_t ids [ 4 ] = { };

	for ( int32_t k = 0; k < 4; k++ ) {

		flat = flat && physics_near ( found.points [ k ].separation, -0.01f, 1.0e-4f ) && physics_near ( stock::abs ( found.points [ k ].point.x ), 0.5f, 1.0e-4f ) && physics_near ( stock::abs ( found.points [ k ].point.z ), 0.5f, 1.0e-4f ) && physics_near ( found.points [ k ].point.y, 0.495f, 1.0e-4f );
		ids [ k ] = found.points [ k ].id;

	}

	report.expect ( flat, "the corners sit midway between the faces, a centimeter deep, with the normal straight up" );

	physics::manifolds_collide ( ground, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), crate, nullptr, physics_turned ( 0.05f, 0.989f, 0.03f, { 0.0f, 1.0f, 0.0f }, 0.03f ), 0.02f, room, found );

	bool steady = found.count == 4;

	for ( int32_t k = 0; steady && k < 4; k++ ) {

		bool seen = false;

		for ( uint32_t id : ids )
			seen = seen || id == found.points [ k ].id;

		steady = seen;

	}

	report.expect ( steady, "a small slide and turn keeps the same four corner ids" );

	physics::manifolds_collide ( ground, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), crate, nullptr, physics_at ( 2.2f, 0.99f, 0.0f ), 0.02f, room, found );

	bool hanging = found.count == 4;

	for ( int32_t k = 0; hanging && k < 4; k++ )
		hanging = found.points [ k ].point.x >= 1.7f - 1.0e-4f && found.points [ k ].point.x <= 2.0f + 1.0e-4f;

	report.expect ( hanging, "a box hanging over the edge is clipped to the part that rests" );

	physics::manifolds_collide ( crate, nullptr, physics_at ( 0.0f, 0.99f, 0.0f ), ground, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), 0.02f, room, found );
	report.expect ( found.count == 4 && physics_near ( found.normal, { 0.0f, -1.0f, 0.0f }, 1.0e-5f ), "swapping the boxes flips the normal" );

}

void tests::physics_boxes_touch_as_their_hulls_do ( check& report ) {

	stock::random_state random = stock::random_seeded ( 71 );
	physics::collide_room room;
	stock::writer line;
	int32_t touching = 0;
	int32_t split = 0;
	int32_t turned = 0;
	float worst = 0.0f;

	auto deepest = [ ] ( const physics::manifold& of ) {

		float least = FRAMES_HUGE;

		for ( int32_t k = 0; k < of.count; k++ )
			least = stock::min ( least, of.points [ k ].separation );

		return least;

	};

	for ( int32_t i = 0; i < 20000; i++ ) {

		physics::shape both [ 2 ];
		physics::pose at [ 2 ];
		physics::box_hull rooms [ 2 ];
		physics::manifold fast;
		physics::manifold slow;

		for ( int32_t k = 0; k < 2; k++ ) {

			both [ k ] = physics_box ( stock::random_between ( random, 0.1f, 1.0f ), stock::random_between ( random, 0.1f, 1.0f ), stock::random_between ( random, 0.1f, 1.0f ) );
			at [ k ].position = space_random_vector ( random, 0.8f );
			at [ k ].rotation = space_random_rotation ( random );

		}

		physics::manifolds_collide ( both [ 0 ], nullptr, at [ 0 ], both [ 1 ], nullptr, at [ 1 ], 0.02f, room, fast );
		physics::manifolds_hulls ( physics::shapes_hull_view ( both [ 0 ], nullptr, rooms [ 0 ] ), at [ 0 ], physics::shapes_hull_view ( both [ 1 ], nullptr, rooms [ 1 ] ), at [ 1 ], 0.02f, room, slow );

		if ( ( fast.count > 0 ) != ( slow.count > 0 ) ) {

			split++;

			continue;

		}

		if ( fast.count == 0 )
			continue;

		touching++;

		if ( stock::dot ( fast.normal, slow.normal ) < 0.999f )
			turned++;
		else
			worst = stock::max ( worst, stock::abs ( deepest ( fast ) - deepest ( slow ) ) );

	}

	line.add ( "of " ).number ( touching ).add ( " random touching pairs, " ).number ( turned ).add ( " are pushed another way, " ).number ( split ).add ( " touch only one way, and the depths differ by up to " ).fixed ( worst, 6 );
	report.expect ( touching > 5000 && split == 0 && turned * 1000 < touching && worst < 1.0e-4f, line.get ( ) );

}

void tests::physics_crossed_edges_give_one_point ( check& report ) {

	physics::collide_room room;
	physics::manifold found;
	physics::shape crate = physics_box ( 0.5f, 0.5f, 0.5f );
	float high = 1.4142136f - 0.05f;

	physics::manifolds_collide ( crate, nullptr, physics_turned ( 0.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.25f * stock::pi_float ), crate, nullptr, physics_turned ( 0.0f, high, 0.0f, { 1.0f, 0.0f, 0.0f }, 0.25f * stock::pi_float ), 0.02f, room, found );

	report.same ( found.count, 1, "two boxes meeting edge across edge touch at one point" );
	report.expect ( found.count == 1 && physics_near ( found.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-4f ) && physics_near ( found.points [ 0 ].separation, -0.05f, 1.0e-4f ) && physics_near ( found.points [ 0 ].point, { 0.0f, 0.7071068f - 0.025f, 0.0f }, 1.0e-4f ), "along the edges' common normal, at the right depth" );

}

void tests::physics_lying_capsules_give_two_points ( check& report ) {

	physics::collide_room room;
	physics::manifold found;
	physics::shape ground = physics_box ( 2.0f, 0.5f, 2.0f );
	physics::shape pill = physics_capsule ( 0.25f, 0.5f );
	stock::list < stock::vector3 > points;
	physics::hull cube;
	physics::shape solid;
	stock::text why;

	physics::manifolds_collide ( ground, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), pill, nullptr, physics_turned ( 0.0f, 0.74f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.5f * stock::pi_float ), 0.02f, room, found );

	bool both = found.count == 2 && physics_near ( found.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-4f );

	for ( int32_t k = 0; both && k < 2; k++ )
		both = physics_near ( found.points [ k ].separation, -0.01f, 1.0e-4f ) && physics_near ( stock::abs ( found.points [ k ].point.x ), 0.5f, 1.0e-4f );

	report.expect ( both, "a capsule lying on a box touches at both ends of its core" );

	physics::manifolds_collide ( pill, nullptr, physics_turned ( 0.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.5f * stock::pi_float ), pill, nullptr, physics_turned ( 0.3f, 0.49f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.5f * stock::pi_float ), 0.02f, room, found );

	both = found.count == 2 && physics_near ( found.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-4f );

	for ( int32_t k = 0; both && k < 2; k++ )
		both = physics_near ( found.points [ k ].separation, -0.01f, 1.0e-4f );

	report.expect ( both, "a capsule lying on a capsule touches along the stretch they share" );

	physics_cube_points ( 1.0f, points );
	physics::hulls_build ( points.data ( ), points.count ( ), cube, why );
	solid.kind = physics::shape_kind::HULL;
	solid.hull = 0;
	physics::manifolds_collide ( solid, &cube, physics_at ( 0.0f, 0.0f, 0.0f ), pill, nullptr, physics_turned ( 0.0f, 1.24f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.5f * stock::pi_float ), 0.02f, room, found );
	report.same ( found.count, 2, "and so does a capsule lying on a hull" );

}

void tests::physics_cores_inside_hulls_push_out_the_short_way ( check& report ) {

	physics::collide_room room;
	physics::manifold found;
	physics::shape crate = physics_box ( 0.5f, 0.5f, 0.5f );

	physics::manifolds_collide ( physics_sphere ( 0.2f ), nullptr, physics_at ( 0.0f, 0.4f, 0.0f ), crate, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), 0.02f, room, found );
	report.expect ( found.count == 1 && physics_near ( found.normal, { 0.0f, -1.0f, 0.0f }, 1.0e-5f ) && physics_near ( found.points [ 0 ].separation, -0.3f, 1.0e-5f ), "a ball whose center is inside a box is pushed out through the nearest face" );

	physics::manifolds_collide ( physics_capsule ( 0.1f, 0.3f ), nullptr, physics_turned ( 0.0f, 0.45f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.5f * stock::pi_float ), crate, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), 0.02f, room, found );

	bool both = found.count == 2 && physics_near ( found.normal, { 0.0f, -1.0f, 0.0f }, 1.0e-4f );

	for ( int32_t k = 0; both && k < 2; k++ )
		both = physics_near ( found.points [ k ].separation, -0.15f, 1.0e-4f );

	report.expect ( both, "a capsule whose core runs through a box is pushed out through the nearest face at both ends" );

	physics::manifolds_collide ( crate, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), crate, nullptr, physics_at ( 0.0f, 0.3f, 0.0f ), 0.02f, room, found );
	report.expect ( found.count == 4 && physics_near ( found.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-5f ) && physics_near ( found.points [ 0 ].separation, -0.7f, 1.0e-4f ), "two boxes sunk deep into each other still part along the shallowest axis" );

}

void tests::physics_rays_hit_every_shape ( check& report ) {

	physics::ray_hit hit;
	stock::list < stock::vector3 > points;
	physics::hull cube;
	physics::shape solid;
	stock::text why;

	report.expect ( physics::casting_ray ( physics_sphere ( 1.0f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), { -3.0f, 0.0f, 0.0f }, { 6.0f, 0.0f, 0.0f }, hit ) && physics_near ( hit.fraction, 1.0f / 3.0f, 1.0e-6f ) && physics_near ( hit.normal, { -1.0f, 0.0f, 0.0f }, 1.0e-6f ), "a ray meets a ball at its near side" );
	report.expect ( !physics::casting_ray ( physics_sphere ( 1.0f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), { 0.0f, 0.0f, 0.0f }, { 6.0f, 0.0f, 0.0f }, hit ), "a ray that starts inside a ball does not hit it" );
	report.expect ( !physics::casting_ray ( physics_sphere ( 1.0f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), { -3.0f, 2.0f, 0.0f }, { 6.0f, 0.0f, 0.0f }, hit ), "a ray passing above a ball misses it" );
	report.expect ( physics::casting_ray ( physics_capsule ( 0.5f, 1.0f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), { -3.0f, 0.5f, 0.0f }, { 6.0f, 0.0f, 0.0f }, hit ) && physics_near ( hit.fraction, 2.5f / 6.0f, 1.0e-6f ) && physics_near ( hit.normal, { -1.0f, 0.0f, 0.0f }, 1.0e-6f ), "a ray meets a capsule's side" );
	report.expect ( physics::casting_ray ( physics_capsule ( 0.5f, 1.0f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), { 0.0f, 5.0f, 0.0f }, { 0.0f, -10.0f, 0.0f }, hit ) && physics_near ( hit.fraction, 0.35f, 1.0e-6f ) && physics_near ( hit.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-6f ), "and its round end" );
	report.expect ( physics::casting_ray ( physics_box ( 1.0f, 2.0f, 3.0f ), nullptr, physics_turned ( 10.0f, 0.0f, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.5f * stock::pi_float ), { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, hit ) && physics_near ( hit.fraction, 0.35f, 1.0e-5f ) && physics_near ( hit.normal, { -1.0f, 0.0f, 0.0f }, 1.0e-5f ), "a ray meets a turned box at the face turned toward it" );

	physics_cube_points ( 0.5f, points );
	physics::hulls_build ( points.data ( ), points.count ( ), cube, why );
	solid.kind = physics::shape_kind::HULL;
	solid.hull = 0;

	report.expect ( physics::casting_ray ( solid, &cube, physics_at ( 0.0f, 0.0f, 5.0f ), { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 10.0f }, hit ) && physics_near ( hit.fraction, 0.45f, 1.0e-6f ) && physics_near ( hit.normal, { 0.0f, 0.0f, -1.0f }, 1.0e-6f ), "a ray meets a hull at its nearest face" );
	report.expect ( !physics::casting_ray ( solid, &cube, physics_at ( 0.0f, 0.0f, 5.0f ), { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 4.0f }, hit ), "a ray that stops short of a hull misses it" );

}

void tests::physics_shape_casts_stop_at_the_first_touch ( check& report ) {

	physics::ray_hit hit;

	report.expect ( physics::casting_shape ( physics_sphere ( 0.5f ), nullptr, physics_at ( 0.0f, 5.0f, 0.0f ), { 0.0f, -10.0f, 0.0f }, physics_box ( 0.5f, 0.5f, 0.5f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), hit ) && physics_near ( hit.fraction, 0.4f, 2.0e-3f ) && physics_near ( hit.normal, { 0.0f, 1.0f, 0.0f }, 1.0e-3f ), "a ball dropped on a box stops where they first touch" );
	report.expect ( physics::casting_shape ( physics_box ( 0.5f, 0.5f, 0.5f ), nullptr, physics_at ( -5.0f, 0.0f, 0.0f ), { 10.0f, 0.0f, 0.0f }, physics_sphere ( 0.5f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), hit ) && physics_near ( hit.fraction, 0.4f, 2.0e-3f ) && physics_near ( hit.normal, { -1.0f, 0.0f, 0.0f }, 1.0e-3f ), "a box pushed into a ball stops at its face" );
	report.expect ( !physics::casting_shape ( physics_sphere ( 0.5f ), nullptr, physics_at ( -5.0f, 2.0f, 0.0f ), { 10.0f, 0.0f, 0.0f }, physics_box ( 0.5f, 0.5f, 0.5f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), hit ), "a ball passing over a box misses it" );
	report.expect ( physics::casting_shape ( physics_sphere ( 0.5f ), nullptr, physics_at ( 0.0f, 0.2f, 0.0f ), { 10.0f, 0.0f, 0.0f }, physics_box ( 0.5f, 0.5f, 0.5f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), hit ) && hit.fraction == 0.0f, "a ball that starts inside a box hits it at once" );

}

void tests::physics_shapes_deep_in_boxes_overlap ( check& report ) {

	const float sizes [ 5 ] = { 0.5f, 2.0f, 5.0f, 20.0f, 100.0f };
	const float places [ 6 ] = { 0.0f, 0.1f, -0.39f, 0.25f, 0.0000001f, -0.4905f };
	const physics::shape small [ 3 ] = { physics_box ( 0.5f, 0.5f, 0.5f ), physics_sphere ( 0.5f ), physics_capsule ( 0.25f, 0.25f ) };
	int32_t missed [ 3 ] = { };

	for ( int32_t i = 0; i < 125; i++ ) {

		physics::shape large = physics_box ( sizes [ i % 5 ], sizes [ i / 5 % 5 ], sizes [ i / 25 ] );

		for ( int32_t p = 0; p < 648; p++ ) {

			stock::vector3 normal;
			stock::vector3 on_a;
			stock::vector3 on_b;
			bool overlap = false;

			physics::casting_distance ( large, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), small [ p / 216 ], nullptr, physics_at ( places [ p % 6 ], places [ p / 6 % 6 ], places [ p / 36 % 6 ] ), normal, on_a, on_b, overlap );
			missed [ p / 216 ] += overlap ? 0 : 1;

		}

	}

	report.same ( missed [ 0 ], 0, "a box inside a larger one overlaps it, however their sides line up" );
	report.same ( missed [ 1 ], 0, "so does a ball" );
	report.same ( missed [ 2 ], 0, "and a capsule" );

}

void tests::physics_tests ( suite& into ) {

	into.add ( "physics_box_topology_is_closed", physics_box_topology_is_closed );
	into.add ( "physics_hulls_build_cubes_and_drop_inner_points", physics_hulls_build_cubes_and_drop_inner_points );
	into.add ( "physics_hulls_hold_corners_nearly_level_with_a_face", physics_hulls_hold_corners_nearly_level_with_a_face );
	into.add ( "physics_hulls_refuse_degenerate_points", physics_hulls_refuse_degenerate_points );
	into.add ( "physics_hulls_of_round_clouds_hold_every_point", physics_hulls_of_round_clouds_hold_every_point );
	into.add ( "physics_prisms_and_pyramids_have_their_volume", physics_prisms_and_pyramids_have_their_volume );
	into.add ( "physics_masses_follow_the_shapes", physics_masses_follow_the_shapes );
	into.add ( "physics_distance_finds_gaps_and_overlaps", physics_distance_finds_gaps_and_overlaps );
	into.add ( "physics_tree_queries_match_brute_force", physics_tree_queries_match_brute_force );
	into.add ( "physics_every_shape_pair_is_apart_touching_or_deep", physics_every_shape_pair_is_apart_touching_or_deep );
	into.add ( "physics_resting_boxes_give_four_steady_points", physics_resting_boxes_give_four_steady_points );
	into.add ( "physics_boxes_touch_as_their_hulls_do", physics_boxes_touch_as_their_hulls_do );
	into.add ( "physics_crossed_edges_give_one_point", physics_crossed_edges_give_one_point );
	into.add ( "physics_lying_capsules_give_two_points", physics_lying_capsules_give_two_points );
	into.add ( "physics_cores_inside_hulls_push_out_the_short_way", physics_cores_inside_hulls_push_out_the_short_way );
	into.add ( "physics_rays_hit_every_shape", physics_rays_hit_every_shape );
	into.add ( "physics_shape_casts_stop_at_the_first_touch", physics_shape_casts_stop_at_the_first_touch );
	into.add ( "physics_shapes_deep_in_boxes_overlap", physics_shapes_deep_in_boxes_overlap );

}