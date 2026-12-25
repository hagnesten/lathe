#include "models/usd/patches/patches.h"
#include "models/forms/facing/facing.h"
#include "models/patchwork/patchwork.h"
#include "models/usd/looks/looks.h"
#include "models/usd/shapes/shapes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void models::patches_wholes ( const usd_scene& in, const stage_prim& prim, const char* name, stock::list < int32_t >& out ) {

	usd_value value;
	out.clear ( );

	if ( stage_rest ( in.from, prim, stock::text ( name ), value ) )
		for ( double one : value.numbers )
			out.push ( stock::to_int32 ( one ) );

}

void models::patches_reals ( const usd_scene& in, const stage_prim& prim, const char* name, stock::list < double >& out ) {

	usd_value value;
	out.clear ( );

	if ( stage_rest ( in.from, prim, stock::text ( name ), value ) )
		out = stock::move ( value.numbers );

}

void models::patches_values ( const usd_scene& in, const stage_prim& prim, const char* name, int32_t width, int32_t points, stock::list < double >& out ) {

	shape_values given;
	int32_t held = 0;
	out.clear ( );

	if ( !shapes_values ( in, prim, name, width, given ) )
		return;

	held = given.values.numbers.count ( ) / width;

	if ( given.indices.empty ( ) ) {

		if ( held == points || held == 4 )
			out = stock::move ( given.values.numbers );

		return;

	}

	if ( given.indices.count ( ) != points && given.indices.count ( ) != 4 )
		return;

	for ( int32_t index : given.indices )
		for ( int32_t k = 0; k < width; k++ )
			out.push ( index >= 0 && index < held ? given.values.numbers [ index * width + k ] : 0.0 );

}

bool models::patches_side ( const usd_scene& in, const stage_prim& prim, int32_t side, form_quilt& out ) {

	const char* const names [ 2 ] [ 4 ] = { { "uVertexCount", "uOrder", "uKnots", "uRange" }, { "vVertexCount", "vOrder", "vKnots", "vRange" } };
	stock::list < double > knots;
	stock::list < double > range;
	int32_t count = stock::to_int32 ( stage_number ( in.from, prim, stock::text ( names [ side ] [ 0 ] ), 0.0 ) );
	int32_t order = stock::to_int32 ( stage_number ( in.from, prim, stock::text ( names [ side ] [ 1 ] ), 0.0 ) );

	patches_reals ( in, prim, names [ side ] [ 2 ], knots );
	patches_reals ( in, prim, names [ side ] [ 3 ], range );

	if ( order < 2 || count < order || !form_knots_whole ( knots, 0, knots.count ( ), order, count, out.surface.knots [ side ] ) )
		return false;

	out.surface.degrees [ side ] = order - 1;
	out.surface.counts [ side ] = count;

	if ( range.count ( ) != 2 )
		return true;

	out.lows [ side ] = range [ 0 ];
	out.highs [ side ] = range [ 1 ];
	out.narrowed [ side ] = true;
	return true;

}

bool models::patches_trims ( const usd_scene& in, const stage_prim& prim, form_quilt& out, stock::text& why ) {

	form_trims trims;
	stock::list < double > ranges;

	patches_wholes ( in, prim, "trimCurve:counts", trims.loops );
	if ( trims.loops.empty ( ) )
		return true;

	patches_wholes ( in, prim, "trimCurve:orders", trims.orders );
	patches_wholes ( in, prim, "trimCurve:vertexCounts", trims.counts );
	patches_reals ( in, prim, "trimCurve:knots", trims.knots );
	patches_reals ( in, prim, "trimCurve:ranges", ranges );
	patches_reals ( in, prim, "trimCurve:points", trims.spots );

	for ( int32_t i = 0; i + 1 < ranges.count ( ); i += 2 ) {

		trims.lows.push ( ranges [ i ] );
		trims.highs.push ( ranges [ i + 1 ] );

	}

	return form_quilt_trim ( out, trims, why );

}

bool models::patches_build ( usd_scene& in, int32_t prim, model& out, stock::text& why ) {

	int32_t look = looks_of ( in, prim, prim, out );
	const stage_prim& from = in.from.prims [ prim ];
	form_quilt patch;
	form_mesh mesh;
	patch_values values;
	stock::list < double > points;
	stock::list < double > weights;
	stock::text wrong;

	patches_reals ( in, from, "points", points );
	if ( points.empty ( ) )
		return true;

	if ( !patches_side ( in, from, 0, patch ) || !patches_side ( in, from, 1, patch ) )
		wrong = stock::text ( "it has knots that do not fit its points" );

	patches_reals ( in, from, "pointWeights", weights );

	if ( !stage_work ( in.from, points.count ( ) * 4ll, why ) )
		return false;

	if ( !wrong.empty ( ) || !form_quilt_ready ( patch, points, weights, wrong ) || !patches_trims ( in, from, patch, wrong ) || !form_quilt_mesh ( patch, mesh, wrong ) ) {

		why = stock::writer ( ).add ( from.path ).add ( ": " ).add ( wrong ).take ( );
		return false;

	}

	if ( !stage_work ( in.from, patch_effort ( patch, mesh.corners.count ( ) ), why ) )
		return false;

	stock::text uv = shapes_uv_name ( in, from, in.looks [ look ].uv );
	int32_t held = points.count ( ) / 3;

	if ( !uv.empty ( ) )
		patches_values ( in, from, uv.get ( ), 2, held, values.uvs );

	if ( in.looks [ look ].material < 0 ) {

		patches_values ( in, from, "primvars:displayColor", 3, held, values.colors );
		if ( !values.colors.empty ( ) )
			patches_values ( in, from, "primvars:displayOpacity", 1, held, values.opacity );

	}

	values.against = stage_word ( in.from, from, stock::text ( "orientation" ) ) == "leftHanded";
	in.shape.look = look;
	patch_weave ( patch, mesh, values, in.shape );
	return true;

}