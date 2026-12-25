#include "models/alembic/patches/patches.h"
#include "models/fixtures/fixtures.h"
#include "models/forms/facing/facing.h"
#include "models/forms/surfaces/surfaces.h"
#include "models/patchwork/patchwork.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"

bool models::alembic_patch ( const stock::text& schema ) {

	return schema.starts ( "AbcGeom_NuPatch" );

}

bool models::alembic_patch_wholes ( archive& from, const stock::list < archive_property >& geometry, const char* name, stock::list < int32_t >& out ) {

	const archive_property* found = archive_find ( geometry, name );
	out.clear ( );

	return !found || archive_wholes ( from, *found, 0, out );

}

bool models::alembic_patch_reals ( archive& from, const stock::list < archive_property >& geometry, const char* name, stock::list < double >& out ) {

	const archive_property* found = archive_find ( geometry, name );
	out.clear ( );

	return !found || found->kind != archive_kind::ARRAY || archive_doubles ( from, *found, 0, out );

}

bool models::alembic_patch_side ( archive& from, const stock::list < archive_property >& geometry, int32_t side, form_quilt& out ) {

	stock::list < int32_t > count;
	stock::list < int32_t > order;
	stock::list < double > knots;

	if ( !alembic_patch_wholes ( from, geometry, side == 0 ? "nu" : "nv", count ) || !alembic_patch_wholes ( from, geometry, side == 0 ? "uOrder" : "vOrder", order ) || !alembic_patch_reals ( from, geometry, side == 0 ? "uKnot" : "vKnot", knots ) )
		return false;

	if ( count.empty ( ) || order.empty ( ) || order [ 0 ] < 2 || count [ 0 ] < order [ 0 ] || !form_knots_whole ( knots, 0, knots.count ( ), order [ 0 ], count [ 0 ], out.surface.knots [ side ] ) )
		return archive_fail ( from, "a smooth patch has knots that do not fit its points" );

	out.surface.degrees [ side ] = order [ 0 ] - 1;
	out.surface.counts [ side ] = count [ 0 ];
	return true;

}

bool models::alembic_patch_trims ( archive& from, const stock::list < archive_property >& geometry, form_quilt& out ) {

	form_trims trims;
	stock::list < double > parts [ 3 ];
	const char* const names [ 3 ] = { "trim_u", "trim_v", "trim_w" };
	stock::text wrong;

	if ( !alembic_patch_wholes ( from, geometry, "trim_ncurves", trims.loops ) )
		return false;

	if ( trims.loops.empty ( ) )
		return true;

	if ( !alembic_patch_wholes ( from, geometry, "trim_n", trims.counts ) || !alembic_patch_wholes ( from, geometry, "trim_order", trims.orders ) || !alembic_patch_reals ( from, geometry, "trim_knot", trims.knots ) || !alembic_patch_reals ( from, geometry, "trim_min", trims.lows ) || !alembic_patch_reals ( from, geometry, "trim_max", trims.highs ) )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		if ( !alembic_patch_reals ( from, geometry, names [ k ], parts [ k ] ) )
			return false;

	if ( parts [ 1 ].count ( ) != parts [ 0 ].count ( ) || ( !parts [ 2 ].empty ( ) && parts [ 2 ].count ( ) != parts [ 0 ].count ( ) ) )
		return archive_fail ( from, "a smooth patch has trims that do not fit their numbers" );

	for ( int32_t i = 0; i < parts [ 0 ].count ( ); i++ ) {

		trims.spots.push ( parts [ 0 ] [ i ] );
		trims.spots.push ( parts [ 1 ] [ i ] );
		trims.spots.push ( parts [ 2 ].empty ( ) ? 1.0 : parts [ 2 ] [ i ] );

	}

	return form_quilt_trim ( out, trims, wrong ) || archive_fail ( from, "a smooth patch has trims that do not fit their numbers" );

}

bool models::alembic_patches ( alembic_scene& in, int32_t object, model& out ) {

	stock::list < archive_property > geometry;
	stock::list < double > places;
	stock::list < double > weights;
	stock::list < int32_t > normal_of;
	alembic_values uvs;
	alembic_mesh mesh;
	form_mesh made;
	patch_values values;
	stock::matrix3 turning;
	stock::text why;
	int32_t node = in.node_of [ object ];

	if ( !alembic_inner ( in.from, in.from.objects [ object ], ".geom", geometry ) )
		return false;

	const archive_property* points = archive_find ( geometry, "P" );
	const archive_property* knots [ 2 ] = { archive_find ( geometry, "uKnot" ), archive_find ( geometry, "vKnot" ) };

	if ( !points || points->samples == 0 || node < 0 )
		return true;

	if ( !archive_doubles ( in.from, *points, 0, places ) || !alembic_patch_reals ( in.from, geometry, "w", weights ) || !alembic_values_read ( in.from, geometry, "uv", 2, 0, uvs ) )
		return false;

	if ( places.empty ( ) )
		return true;

	if ( !alembic_patch_side ( in.from, geometry, 0, mesh.patch ) || !alembic_patch_side ( in.from, geometry, 1, mesh.patch ) )
		return false;

	if ( !form_quilt_ready ( mesh.patch, places, weights, why ) )
		return archive_fail ( in.from, "a smooth patch has points or weights that cannot be used" );

	if ( !alembic_patch_trims ( in.from, geometry, mesh.patch ) )
		return false;

	if ( !form_quilt_mesh ( mesh.patch, made, why ) )
		return archive_fail ( in.from, "a smooth patch has trims that leave nothing or cross each other" );

	in.from.work += patch_effort ( mesh.patch, made.corners.count ( ) );
	if ( in.from.work > ARCHIVE_WORK_MOST )
		return archive_fail ( in.from, "it holds more than Lathe takes" );

	int32_t held = places.count ( ) / 3;
	int32_t spreads = uvs.values.count ( ) / 2;

	for ( int32_t i = 0; i < held && uvs.points && ( uvs.indices.empty ( ) ? spreads : uvs.indices.count ( ) ) == held; i++ ) {

		int32_t at = uvs.at ( i, i );
		values.uvs.push ( at >= 0 && at < spreads ? uvs.values [ at * 2 ] : 0.0 );
		values.uvs.push ( at >= 0 && at < spreads ? uvs.values [ at * 2 + 1 ] : 0.0 );

	}

	const stock::matrix4 world = out.nodes [ node ].rest_world;
	if ( !stock::normal_matrix ( world, turning ) )
		turning = stock::upper ( world );

	in.shape.positions.clear ( );
	in.shape.normals.clear ( );
	in.shape.flats.clear ( );
	in.shape.uvs.clear ( );
	in.shape.smoothed = false;
	in.shape.smooth = false;
	in.shape.look = gather_look ( in.shape, stock::text ( ) );

	for ( stock::list < gathered_corner >& group : in.shape.groups )
		group.clear ( );

	values.against = true;
	values.turned = true;
	patch_weave ( mesh.patch, made, values, in.shape );

	for ( int32_t i = 0; i < made.corners.count ( ); i++ ) {

		float* place = in.shape.positions.data ( ) + i * 3;
		float* normal = in.shape.normals.data ( ) + i * 3;
		stock::vector3 at = stock::transform_point ( world, stock::vector3 { place [ 0 ], place [ 1 ], place [ 2 ] } );
		stock::vector3 facing = turning * stock::vector3 { normal [ 0 ], normal [ 1 ], normal [ 2 ] };
		const float parts [ 3 ] = { at.x, at.y, at.z };

		facing = stock::dot ( facing, facing ) > 0.0f ? stock::normalize ( facing ) : stock::vector3 { 0.0f, 1.0f, 0.0f };
		const float turned [ 3 ] = { facing.x, facing.y, facing.z };

		for ( int32_t k = 0; k < 3; k++ ) {

			place [ k ] = parts [ k ];
			normal [ k ] = turned [ k ];

		}

		mesh.spots.push ( made.corners [ i ].at );

	}

	int32_t base = out.vertices.count ( );
	int32_t first_part = out.parts.count ( );

	if ( !gather_build ( in.shape, stock::text ( ), node, -1, out, why ) )
		return archive_fail ( in.from, why.get ( ) );

	if ( stock::determinant ( stock::upper ( world ) ) < 0.0f && out.parts.count ( ) > first_part )
		gather_turn_over ( out, out.parts [ first_part ].first_index );

	normal_of.fill ( out.vertices.count ( ) - base, -1 );
	mesh.object = object;
	mesh.node = node;
	mesh.points = *points;
	mesh.patched = true;

	bool moves = points->samples > 1 && points->last > 0 && knots [ 0 ]->last == 0 && knots [ 1 ]->last == 0;

	if ( moves && out.vertices.count ( ) > base && !alembic_frames ( in, mesh, base, normal_of, out ) )
		return false;

	mesh.spots.clear ( );
	mesh.patch = form_quilt ( );
	in.meshes.push ( stock::move ( mesh ) );
	return true;

}

bool models::alembic_patch_place ( archive& from, alembic_mesh& mesh, stock::list < float >& places ) {

	form_surface& surface = mesh.patch.surface;
	int32_t wide = surface.counts [ 0 ];
	int32_t tall = surface.counts [ 1 ];

	from.work += patch_effort ( mesh.patch, mesh.spots.count ( ) );
	if ( from.work > ARCHIVE_WORK_MOST )
		return archive_fail ( from, "it holds more than Lathe takes" );

	if ( places.count ( ) != wide * tall * 3 )
		return archive_fail ( from, "a mesh changes how many points it has while it moves" );

	for ( int32_t u = 0; u < wide; u++ )
		for ( int32_t v = 0; v < tall; v++ ) {

			const float* at = places.data ( ) + ( v * wide + u ) * 3;
			surface.poles [ u * tall + v ] = { at [ 0 ], at [ 1 ], at [ 2 ] };

		}

	places.clear ( );

	for ( const form_spot& spot : mesh.spots ) {

		form_touch touch;
		form_surface_at ( surface, spot, touch );

		const float parts [ 3 ] = { fixture_real ( touch.point.x, 0.0f ), fixture_real ( touch.point.y, 0.0f ), fixture_real ( touch.point.z, 0.0f ) };
		places.add ( parts, 3 );

	}

	return true;

}