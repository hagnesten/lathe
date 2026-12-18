#include "tests/navigation_tests/navigation_tests.h"
#include "navigation/building/heights/heights.h"
#include "navigation/meshes/queries/queries.h"
#include "physics/geometry/hulls/hulls.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::navigation_box ( navigation::source_set& into, float x0, float y0, float z0, float x1, float y1, float z1, uint64_t key ) {

	navigation::sources_add_box ( into, { ( x0 + x1 ) * 0.5f, ( y0 + y1 ) * 0.5f, ( z0 + z1 ) * 0.5f }, { x1 - x0, y1 - y0, z1 - z0 }, stock::quaternion ( ), SOURCES_AREA_WALK, key );

}

void tests::navigation_slab ( navigation::source_set& into, float x0, float y0, float x1, float y1, float z0, float z1, uint64_t key ) {

	float dx = x1 - x0;
	float dy = y1 - y0;
	float length = stock::sqrt ( dx * dx + dy * dy );
	float cosine = dx / length;
	float sine = dy / length;
	float half_cosine = stock::sqrt ( ( 1.0f + cosine ) * 0.5f );
	float half_sine = stock::sqrt ( ( 1.0f - cosine ) * 0.5f ) * ( dy < 0.0f ? -1.0f : 1.0f );
	stock::vector3 normal = { -sine, cosine, 0.0f };
	stock::vector3 middle = stock::vector3 { ( x0 + x1 ) * 0.5f, ( y0 + y1 ) * 0.5f, ( z0 + z1 ) * 0.5f } - normal * 0.1f;

	navigation::sources_add_box ( into, middle, { length, 0.2f, z1 - z0 }, stock::quaternion { 0.0f, 0.0f, half_sine, half_cosine }, SOURCES_AREA_WALK, key );

}

void tests::navigation_build ( const navigation::source_set& sources, navigation::mesh& out ) {

	navigation::tiles_build_all ( navigation::mesh_settings ( ), nullptr, sources, out );

}

int32_t tests::navigation_islands ( const navigation::mesh_view& view ) {

	stock::list < int32_t > group;
	stock::list < int32_t > waiting;
	int32_t islands = 0;

	group.fill ( view.polygon_count, -1 );

	for ( int32_t start = 0; start < view.polygon_count; start++ ) {

		if ( group [ start ] >= 0 || view.polygons [ start ].kind != MESH_POLYGON_GROUND )
			continue;

		group [ start ] = islands;
		waiting.push ( start );

		while ( !waiting.empty ( ) ) {

			int32_t at = waiting.back ( );

			waiting.pop ( );

			for ( int32_t l = 0; l < view.polygons [ at ].links_count; l++ ) {

				const navigation::mesh_link& link = view.links [ view.polygons [ at ].links_first + l ];

				if ( link.kind == MESH_LINK_JUMP || link.to < 0 || group [ link.to ] >= 0 )
					continue;

				group [ link.to ] = islands;
				waiting.push ( link.to );

			}

		}

		islands++;

	}

	return islands;

}

float tests::navigation_area ( const navigation::mesh_view& view ) {

	float total = 0.0f;

	for ( int32_t p = 0; p < view.polygon_count; p++ ) {

		const navigation::mesh_polygon& one = view.polygons [ p ];

		if ( one.kind != MESH_POLYGON_GROUND )
			continue;

		stock::vector3 first = navigation::queries_corner ( view, p, 0 );

		for ( int32_t i = 1; i + 1 < one.count; i++ )
			total += navigation::queries_side ( first, navigation::queries_corner ( view, p, i ), navigation::queries_corner ( view, p, i + 1 ) ) * 0.5f;

	}

	return total;

}

bool tests::navigation_on ( const navigation::mesh_view& view, float x, float y, float z, float& height ) {

	int32_t found = navigation::queries_locate ( view, { x, y, z }, 0.5f, 0.5f );

	height = found >= 0 ? navigation::queries_height ( view, found, { x, y, z } ) : 0.0f;

	return found >= 0;

}

void tests::navigation_scene ( navigation::source_set& into ) {

	physics::shape ball;
	physics::shape pill;
	physics::shape drum;
	physics::hull prism;
	physics::pose at;

	navigation_box ( into, -12.0f, -0.5f, -12.0f, 12.0f, 0.0f, 12.0f, 1 );
	navigation_box ( into, -6.0f, 0.0f, -6.0f, -4.0f, 1.0f, -4.0f, 2 );
	navigation_box ( into, 2.0f, 0.0f, -8.0f, 3.0f, 2.0f, -2.0f, 3 );
	navigation_box ( into, -2.0f, 0.0f, 3.0f, 6.0f, 1.2f, 4.0f, 4 );
	navigation_box ( into, 7.0f, 0.0f, -11.0f, 11.0f, 1.5f, -5.0f, 5 );
	navigation_slab ( into, 3.0f, 0.0f, 7.0f, 1.5f, -10.0f, -6.0f, 6 );
	ball.kind = physics::shape_kind::SPHERE;
	ball.radius = 1.0f;
	at.position = { 6.0f, 0.4f, 7.0f };
	navigation::sources_add ( into, ball, nullptr, at, SOURCES_AREA_WALK, 7 );
	pill.kind = physics::shape_kind::CAPSULE;
	pill.radius = 0.5f;
	pill.half_height = 0.5f;
	at.position = { -8.0f, 1.0f, -1.0f };
	navigation::sources_add ( into, pill, nullptr, at, SOURCES_AREA_WALK, 8 );
	physics::hulls_prism ( 0.8f, 1.5f, 16, prism );
	drum.kind = physics::shape_kind::HULL;
	at.position = { -3.0f, 0.75f, -9.0f };
	navigation::sources_add ( into, drum, &prism, at, SOURCES_AREA_WALK, 9 );
	at.position = { -8.0f, 2.5f, 8.0f };
	navigation::sources_add_plane ( into, at, 3.0f, 3.0f, SOURCES_AREA_WALK, 10 );
	at.position = { 0.0f, 0.0f, -2.0f };
	navigation::sources_add_volume ( into, at, { 2.0f, 1.0f, 2.0f }, 2, 11 );
	navigation::sources_add_jump ( into, { -8.0f, 0.0f, 5.0f }, { -8.0f, 2.5f, 7.2f }, true, SOURCES_AREA_WALK, 12 );

}

void tests::navigation_voxels_mark_slopes ( check& report ) {

	float level = stock::cos ( 45.0f * stock::radians_per_degree_float );
	stock::vector3 a = { 0.0f, 0.0f, 0.0f };
	stock::vector3 b = { 0.0f, 0.0f, 2.0f };
	stock::vector3 c = { 2.0f, 0.7f, 2.0f };
	stock::vector3 d = { 2.0f, 0.7f, 0.0f };
	stock::vector3 e = { 3.0f, 0.0f, 0.0f };
	stock::vector3 f = { 3.0f, 0.0f, 2.0f };
	stock::vector3 g = { 5.0f, 4.0f, 2.0f };
	stock::vector3 h = { 5.0f, 4.0f, 0.0f };

	report.expect ( navigation::heights_area_of ( a, b, c, level, 1 ) == 1 && navigation::heights_area_of ( a, c, d, level, 1 ) == 1, "a ramp of 19 degrees faces up within a 45 degree slope and is walkable" );
	report.expect ( navigation::heights_area_of ( e, f, g, level, 1 ) == 0, "a ramp of 63 degrees is not" );
	report.expect ( navigation::heights_area_of ( a, c, b, level, 1 ) == 0, "nor is the same gentle ramp seen from below" );

	navigation::height_field field;

	navigation::heights_start ( field, -5, -5, 40, 30, 0.2f, 0.1f );
	navigation::heights_rasterize ( field, a, b, c, navigation::heights_area_of ( a, b, c, level, 1 ), 4 );
	navigation::heights_rasterize ( field, a, c, d, navigation::heights_area_of ( a, c, d, level, 1 ), 4 );
	navigation::heights_rasterize ( field, e, f, g, navigation::heights_area_of ( e, f, g, level, 1 ), 4 );
	navigation::heights_rasterize ( field, e, g, h, navigation::heights_area_of ( e, g, h, level, 1 ), 4 );

	int32_t gentle = 0;
	int32_t steep = 0;
	int32_t spans = 0;

	for ( int32_t z = 0; z < field.depth; z++ ) {

		for ( int32_t x = 0; x < field.width; x++ ) {

			for ( int32_t at = field.columns [ x + z * field.width ]; at != HEIGHTS_NONE; at = field.spans [ at ].next ) {

				spans++;

				if ( field.spans [ at ].area == 0 )
					continue;

				if ( x + field.cell_x < 10 )
					gentle++;
				else
					steep++;

			}

		}

	}

	stock::writer line;

	line.add ( "the voxelizer fills every cell under the gentle ramp with a walkable span and none under the steep one, got " ).number ( gentle ).add ( " and " ).number ( steep );
	report.expect ( gentle == 100 && steep == 0 && spans == 200, line.get ( ) );

}

void tests::navigation_voxels_climb_steps_and_stop_at_ledges ( check& report ) {

	navigation::source_set low;
	navigation::source_set high;
	navigation::mesh low_mesh;
	navigation::mesh high_mesh;
	float height = 0.0f;

	navigation_box ( low, -5.0f, -0.5f, -3.0f, 5.0f, 0.0f, 3.0f, 1 );
	navigation_box ( low, 1.0f, 0.0f, -3.0f, 5.0f, 0.3f, 3.0f, 2 );
	navigation_box ( high, -5.0f, -0.5f, -3.0f, 5.0f, 0.0f, 3.0f, 1 );
	navigation_box ( high, 1.0f, 0.0f, -3.0f, 5.0f, 0.6f, 3.0f, 2 );
	navigation_build ( low, low_mesh );
	navigation_build ( high, high_mesh );

	navigation::mesh_view low_view = navigation::mesh_view_of ( low_mesh );
	navigation::mesh_view high_view = navigation::mesh_view_of ( high_mesh );

	report.expect ( navigation_islands ( low_view ) == 1, "a 0.3 meter step is within a 0.4 meter climb, so the floor and the step are one walkable piece" );
	report.expect ( navigation_on ( low_view, 3.0f, 0.3f, 0.0f, height ) && stock::abs ( height - 0.3f ) < 0.02f, "with the step's top at its own height" );
	report.expect ( navigation_islands ( high_view ) == 2, "a 0.6 meter step is not, and splits them in two" );
	report.expect ( !navigation_on ( low_view, -4.9f, 0.0f, 0.0f, height ) && navigation_on ( low_view, -4.0f, 0.0f, 0.0f, height ), "the mesh keeps the agent's radius back from a ledge" );

}

void tests::navigation_voxels_leave_out_low_ceilings ( check& report ) {

	navigation::source_set low;
	navigation::source_set high;
	navigation::mesh low_mesh;
	navigation::mesh high_mesh;
	float height = 0.0f;

	navigation_box ( low, -5.0f, -0.5f, -3.0f, 5.0f, 0.0f, 3.0f, 1 );
	navigation_box ( low, -1.0f, 1.2f, -3.5f, 1.0f, 1.4f, 3.5f, 2 );
	navigation_box ( high, -5.0f, -0.5f, -3.0f, 5.0f, 0.0f, 3.0f, 1 );
	navigation_box ( high, -1.0f, 2.5f, -3.5f, 1.0f, 2.7f, 3.5f, 2 );
	navigation_build ( low, low_mesh );
	navigation_build ( high, high_mesh );

	navigation::mesh_view low_view = navigation::mesh_view_of ( low_mesh );
	navigation::mesh_view high_view = navigation::mesh_view_of ( high_mesh );

	report.expect ( !navigation_on ( low_view, 0.0f, 0.0f, 0.0f, height ), "a two meter agent cannot stand under a ceiling 1.2 meters up" );
	report.expect ( navigation_islands ( low_view ) == 3, "so the floor splits on either side of it, and the slab's top is a third piece" );
	report.expect ( navigation_on ( high_view, 0.0f, 0.0f, 0.0f, height ) && navigation_islands ( high_view ) == 2, "under a ceiling 2.5 meters up it walks through" );

}

void tests::navigation_floor_with_a_hole_walks_around_it ( check& report ) {

	navigation::source_set floor;
	navigation::mesh built;
	float height = 0.0f;

	navigation_box ( floor, -5.0f, -0.5f, -5.0f, 5.0f, 0.0f, -1.0f, 1 );
	navigation_box ( floor, -5.0f, -0.5f, 1.0f, 5.0f, 0.0f, 5.0f, 2 );
	navigation_box ( floor, -5.0f, -0.5f, -1.0f, -1.0f, 0.0f, 1.0f, 3 );
	navigation_box ( floor, 1.0f, -0.5f, -1.0f, 5.0f, 0.0f, 1.0f, 4 );
	navigation_build ( floor, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );
	float area = navigation_area ( view );
	stock::writer line;

	report.expect ( !navigation_on ( view, 0.0f, 0.0f, 0.0f, height ) && !navigation_on ( view, 1.2f, 0.0f, 0.0f, height ), "nothing is walkable in a hole in the floor, nor within the radius of its rim" );
	report.expect ( navigation_on ( view, 0.0f, 0.0f, -2.5f, height ) && navigation_on ( view, 0.0f, 0.0f, 2.5f, height ) && navigation_on ( view, -2.5f, 0.0f, 0.0f, height ) && navigation_on ( view, 2.5f, 0.0f, 0.0f, height ), "the floor all around it is" );
	report.expect ( navigation_islands ( view ) == 1, "and it is one piece that goes around the hole" );
	line.add ( "the polygons cover the floor less the hole and the radius at every rim, 60 to 75 square meters, got " ).real ( area );
	report.expect ( area > 60.0f && area < 75.0f, line.get ( ) );

}

void tests::navigation_ramp_joins_two_floors ( check& report ) {

	navigation::source_set scene;
	navigation::mesh built;
	float low = 0.0f;
	float middle = 0.0f;
	float high = 0.0f;

	navigation_box ( scene, -8.0f, -0.5f, -3.0f, -2.0f, 0.0f, 3.0f, 1 );
	navigation_box ( scene, 2.0f, 1.0f, -3.0f, 8.0f, 1.5f, 3.0f, 2 );
	navigation_slab ( scene, -2.0f, 0.0f, 2.0f, 1.5f, -3.0f, 3.0f, 3 );
	navigation_build ( scene, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );
	bool on = navigation_on ( view, -5.0f, 0.0f, 0.0f, low ) && navigation_on ( view, 0.0f, 0.75f, 0.0f, middle ) && navigation_on ( view, 5.0f, 1.5f, 0.0f, high );
	stock::writer line;

	report.expect ( navigation_islands ( view ) == 1, "a ramp of 21 degrees joins a low floor and a floor 1.5 meters up into one piece" );
	line.add ( "and the mesh follows the floors and the ramp at their heights, got " ).real ( low ).letter ( ' ' ).real ( middle ).letter ( ' ' ).real ( high );
	report.expect ( on && stock::abs ( low ) < 0.05f && stock::abs ( middle - 0.75f ) < 0.15f && stock::abs ( high - 1.5f ) < 0.05f, line.get ( ) );

}

void tests::navigation_heights_follow_a_ramp_to_its_ends ( check& report ) {

	navigation::source_set scene;
	navigation::mesh built;
	float worst = 0.0f;
	int32_t missed = 0;

	navigation_box ( scene, -15.0f, -1.0f, -15.0f, 15.0f, 0.0f, 15.0f, 1 );
	navigation_box ( scene, -10.0f, 0.0f, -3.0f, -4.0f, 1.0f, 3.0f, 2 );
	navigation_slab ( scene, -4.0f, 1.0f, 0.0f, 0.0f, -1.5f, 1.5f, 3 );
	navigation_build ( scene, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );

	for ( int32_t row = -2; row <= 2; row++ ) {

		for ( int32_t step = 0; step <= 60; step++ ) {

			float x = 2.0f - static_cast < float > ( step ) * 0.125f;
			float z = static_cast < float > ( row ) * 0.4f;
			float wanted = stock::clamp ( -x * 0.25f, 0.0f, 1.0f );
			int32_t found = navigation::queries_locate ( view, { x, wanted, z }, 0.3f, 0.3f );

			if ( found < 0 ) {

				missed++;

				continue;

			}

			worst = stock::max ( worst, stock::abs ( navigation::queries_height ( view, found, { x, wanted, z } ) - wanted ) );

		}

	}

	stock::writer line;

	line.add ( "along a ramp from the ground up to a platform, the mesh's height is the ground's within 6 cm at every point, the ramp's thin ends included, worst " ).real ( worst );
	report.expect ( missed == 0 && worst < 0.06f, line.get ( ) );

}

void tests::navigation_radius_closes_a_narrow_gap ( check& report ) {

	navigation::source_set narrow;
	navigation::source_set wide;
	navigation::mesh narrow_mesh;
	navigation::mesh wide_mesh;

	navigation_box ( narrow, -6.0f, -0.5f, -3.0f, 6.0f, 0.0f, 3.0f, 1 );
	navigation_box ( narrow, -0.2f, 0.0f, -3.0f, 0.2f, 2.0f, -0.3f, 2 );
	navigation_box ( narrow, -0.2f, 0.0f, 0.3f, 0.2f, 2.0f, 3.0f, 3 );
	navigation_box ( wide, -6.0f, -0.5f, -3.0f, 6.0f, 0.0f, 3.0f, 1 );
	navigation_box ( wide, -0.2f, 0.0f, -3.0f, 0.2f, 2.0f, -0.8f, 2 );
	navigation_box ( wide, -0.2f, 0.0f, 0.8f, 0.2f, 2.0f, 3.0f, 3 );
	navigation_build ( narrow, narrow_mesh );
	navigation_build ( wide, wide_mesh );

	report.expect ( navigation_islands ( navigation::mesh_view_of ( narrow_mesh ) ) == 2, "a 0.6 meter gap in a wall is closed for an agent of radius 0.4, leaving two rooms" );
	report.expect ( navigation_islands ( navigation::mesh_view_of ( wide_mesh ) ) == 1, "a 1.6 meter gap stays open and joins them" );

}

void tests::navigation_polygons_are_convex_and_linked_both_ways ( check& report ) {

	navigation::source_set scene;
	navigation::mesh built;
	navigation::mesh_settings settings;
	bool convex = true;
	bool sized = true;
	bool paired = true;
	int32_t links = 0;

	navigation_scene ( scene );
	settings.tile_cells = 32;
	navigation::tiles_build_all ( settings, nullptr, scene, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );

	for ( int32_t p = 0; p < view.polygon_count; p++ ) {

		const navigation::mesh_polygon& one = view.polygons [ p ];

		if ( one.kind != MESH_POLYGON_GROUND )
			continue;

		sized = sized && one.count >= 3 && one.count <= POLYGONS_SIDES;

		for ( int32_t i = 0; i < one.count; i++ ) {

			stock::vector3 a = navigation::queries_corner ( view, p, i );
			stock::vector3 b = navigation::queries_corner ( view, p, ( i + 1 ) % one.count );
			stock::vector3 c = navigation::queries_corner ( view, p, ( i + 2 ) % one.count );

			convex = convex && navigation::queries_side ( a, b, c ) >= -1.0e-4f;

		}

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			const navigation::mesh_link& link = view.links [ one.links_first + l ];

			if ( link.kind == MESH_LINK_JUMP )
				continue;

			bool back = false;
			const navigation::mesh_polygon& other = view.polygons [ link.to ];

			links++;

			for ( int32_t k = 0; k < other.links_count && !back; k++ ) {

				const navigation::mesh_link& returning = view.links [ other.links_first + k ];

				back = returning.to == p && returning.kind == link.kind && stock::abs ( returning.left.x - link.right.x ) < 1.0e-4f && stock::abs ( returning.left.z - link.right.z ) < 1.0e-4f && stock::abs ( returning.right.x - link.left.x ) < 1.0e-4f && stock::abs ( returning.right.z - link.left.z ) < 1.0e-4f;

			}

			paired = paired && back;

		}

	}

	report.expect ( view.polygon_count > 0 && sized && convex, "every polygon of a scene of boxes, a ball, a capsule, a drum, a ramp and a plane is convex with three to six corners, wound one way" );
	report.expect ( links > 0 && paired, "and every link between two polygons has one coming back through the same portal" );

}

void tests::navigation_tiles_join_at_their_edges ( check& report ) {

	navigation::source_set floor;
	navigation::mesh built;
	navigation::mesh_settings settings;
	int32_t across = 0;

	settings.tile_cells = 16;
	navigation_box ( floor, -6.0f, -0.5f, -6.0f, 6.0f, 0.0f, 6.0f, 1 );
	navigation_box ( floor, -0.3f, 0.0f, -0.3f, 0.3f, 2.0f, 0.3f, 2 );
	navigation::tiles_build_all ( settings, nullptr, floor, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );
	int32_t islands = navigation_islands ( view );
	float height = 0.0f;
	stock::writer line;

	for ( int32_t l = 0; l < view.link_count; l++ )
		if ( view.links [ l ].kind == MESH_LINK_TILE )
			across++;

	report.expect ( built.tiles.count ( ) >= 16 && across > 0, "a floor built in 3.2 meter tiles has links across every tile edge it spans" );
	line.add ( "and walks as one piece around the pillar where four tiles meet, got " ).number ( islands ).add ( " pieces" );
	report.expect ( islands == 1 && !navigation_on ( view, 0.0f, 0.0f, 0.0f, height ) && navigation_on ( view, 1.0f, 0.0f, 0.0f, height ), line.get ( ) );

}

void tests::navigation_tile_rebuild_matches_a_full_build ( check& report ) {

	navigation::source_set before;
	navigation::source_set after;
	navigation::mesh kept;
	navigation::mesh fresh;
	navigation::mesh_settings settings;
	navigation::tile_work work;
	stock::list < uint8_t > kept_bytes;
	stock::list < uint8_t > fresh_bytes;

	settings.tile_cells = 24;
	navigation_scene ( before );
	navigation_scene ( after );
	navigation::tiles_build_all ( settings, nullptr, before, kept );

	int32_t tiles = kept.tiles.count ( );

	after.solids [ 1 ] = navigation::source ( );
	after.solids [ 1 ].form.half = { 1.0f, 0.5f, 1.0f };
	after.solids [ 1 ].at.position = { -6.0f, 0.5f, -7.5f };
	after.solids [ 1 ].key = 2;
	navigation::sources_seal ( after, after.solids [ 1 ] );

	navigation::tile_change change = navigation::tiles_update ( settings, nullptr, after, kept, work );

	navigation::tiles_build_all ( settings, nullptr, after, fresh );
	navigation::mesh_pack ( kept, kept_bytes );
	navigation::mesh_pack ( fresh, fresh_bytes );

	stock::writer line;

	line.add ( "moving one box rebuilds only the tiles it touched, " ).number ( change.rebuilt ).add ( " of " ).number ( tiles );
	report.expect ( change.changed && change.rebuilt > 0 && change.rebuilt * 3 < tiles && change.kept > 0, line.get ( ) );
	report.expect ( kept_bytes.count ( ) == fresh_bytes.count ( ) && stock::bytes_equal ( kept_bytes.data ( ), fresh_bytes.data ( ), kept_bytes.count ( ) ), "and gives the same bytes as building the whole scene again" );

	navigation::tile_change idle = navigation::tiles_update ( settings, nullptr, after, kept, work );

	report.expect ( !idle.changed && idle.rebuilt == 0, "nothing is rebuilt when nothing changed" );

}

void tests::navigation_mesh_bytes_are_fixed ( check& report ) {

	navigation::source_set scene;
	navigation::mesh first;
	navigation::mesh second;
	stock::list < uint8_t > first_bytes;
	stock::list < uint8_t > second_bytes;

	navigation_scene ( scene );
	navigation_build ( scene, first );
	navigation_build ( scene, second );
	navigation::mesh_pack ( first, first_bytes );
	navigation::mesh_pack ( second, second_bytes );

	uint64_t hash = stock::hash_bytes ( first_bytes.data ( ), first_bytes.count ( ) );
	stock::writer line;

	report.expect ( first_bytes.count ( ) == second_bytes.count ( ) && stock::bytes_equal ( first_bytes.data ( ), second_bytes.data ( ), first_bytes.count ( ) ), "the same scene built twice gives the same bytes" );
	line.add ( "and the bits this test fixes for every system and build, got 0x" ).hex ( hash, 16 ).add ( " from " ).number ( first.polygons.count ( ) ).add ( " polygons" );
	report.expect ( hash == NAVIGATION_SCENE_HASH, line.get ( ) );

}

void tests::navigation_mesh_packs_and_unpacks ( check& report ) {

	navigation::source_set scene;
	navigation::mesh built;
	navigation::mesh again;
	navigation::mesh_view view;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > repacked;

	navigation_scene ( scene );
	navigation_build ( scene, built );
	navigation::mesh_pack ( built, bytes );

	bool read = navigation::mesh_unpack ( bytes.data ( ), bytes.count ( ), again );

	navigation::mesh_pack ( again, repacked );
	report.expect ( read && repacked.count ( ) == bytes.count ( ) && stock::bytes_equal ( repacked.data ( ), bytes.data ( ), bytes.count ( ) ), "a packed mesh unpacks to one that packs to the same bytes" );
	report.expect ( navigation::mesh_view_bytes ( bytes.data ( ), bytes.count ( ), view ) && view.polygon_count == built.polygons.count ( ) && view.link_count == built.links.count ( ) && navigation_islands ( view ) == navigation_islands ( navigation::mesh_view_of ( built ) ), "and can be walked in place without unpacking" );

	bytes [ 0 ] ^= 0xFF;
	report.expect ( !navigation::mesh_view_bytes ( bytes.data ( ), bytes.count ( ), view ) && !navigation::mesh_view_bytes ( bytes.data ( ), 16, view ), "damaged or short bytes are refused" );

}

void tests::navigation_tests ( suite& into ) {

	into.add ( "navigation_voxels_mark_slopes", navigation_voxels_mark_slopes );
	into.add ( "navigation_voxels_climb_steps_and_stop_at_ledges", navigation_voxels_climb_steps_and_stop_at_ledges );
	into.add ( "navigation_voxels_leave_out_low_ceilings", navigation_voxels_leave_out_low_ceilings );
	into.add ( "navigation_floor_with_a_hole_walks_around_it", navigation_floor_with_a_hole_walks_around_it );
	into.add ( "navigation_ramp_joins_two_floors", navigation_ramp_joins_two_floors );
	into.add ( "navigation_heights_follow_a_ramp_to_its_ends", navigation_heights_follow_a_ramp_to_its_ends );
	into.add ( "navigation_radius_closes_a_narrow_gap", navigation_radius_closes_a_narrow_gap );
	into.add ( "navigation_polygons_are_convex_and_linked_both_ways", navigation_polygons_are_convex_and_linked_both_ways );
	into.add ( "navigation_tiles_join_at_their_edges", navigation_tiles_join_at_their_edges );
	into.add ( "navigation_tile_rebuild_matches_a_full_build", navigation_tile_rebuild_matches_a_full_build );
	into.add ( "navigation_mesh_bytes_are_fixed", navigation_mesh_bytes_are_fixed );
	into.add ( "navigation_mesh_packs_and_unpacks", navigation_mesh_packs_and_unpacks );

}