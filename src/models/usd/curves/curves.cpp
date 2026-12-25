#include "models/usd/curves/curves.h"
#include "models/fixtures/fixtures.h"
#include "models/usd/looks/looks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::curves_are ( const stock::text& type ) {

	return type == "BasisCurves" || type == "NurbsCurves" || type == "Points";

}

void models::curves_reals ( const usd_value& from, stock::list < float >& out ) {

	out.clear ( );
	out.reserve ( from.numbers.count ( ) );

	for ( double one : from.numbers )
		out.push ( fixture_real ( one, 0.0f ) );

}

void models::curves_kind ( const usd_scene& in, const stage_prim& prim, strand_set& out ) {

	stock::text basis = stage_word ( in.from, prim, stock::text ( "basis" ) );
	stock::text wrap = stage_word ( in.from, prim, stock::text ( "wrap" ) );
	usd_value value;

	if ( prim.type == "Points" ) {

		out.shape = strand_shape::LOOSE;

		return;

	}

	if ( stage_rest ( in.from, prim, stock::text ( "curveVertexCounts" ), value ) )
		for ( double one : value.numbers )
			out.counts.push ( stock::to_int32 ( one ) );

	if ( prim.type == "NurbsCurves" ) {

		out.shape = strand_shape::KNOTTED;

		if ( stage_rest ( in.from, prim, stock::text ( "order" ), value ) )
			for ( double one : value.numbers )
				out.orders.push ( stock::to_int32 ( one ) );

		if ( stage_rest ( in.from, prim, stock::text ( "knots" ), value ) )
			out.knots = value.numbers;

		if ( stage_rest ( in.from, prim, stock::text ( "pointWeights" ), value ) )
			out.weights = value.numbers;

		return;

	}

	out.ends = wrap == "periodic" ? strand_ends::CLOSED : wrap == "pinned" ? strand_ends::PINNED : strand_ends::OPEN;

	if ( stage_word ( in.from, prim, stock::text ( "type" ) ) != "linear" )
		out.shape = basis == "bspline" ? strand_shape::SPLINE : basis == "catmullRom" ? strand_shape::THROUGH : strand_shape::BEZIER;

}

bool models::curves_build ( usd_scene& in, int32_t prim, model& out, stock::text& why ) {

	int32_t look = looks_of ( in, prim, prim, out );
	const stage_prim& from = in.from.prims [ prim ];
	usd_value value;
	strand_set set;
	strand_plan plan;
	stock::list < float > points;
	stock::list < float > widths;
	stock::list < float > colors;
	stock::list < float > opacity;
	stock::list < float > given;
	stock::list < int32_t > tints;
	stock::text wrong;

	if ( !stage_rest ( in.from, from, stock::text ( "points" ), value ) )
		return true;

	curves_reals ( value, points );
	set.points = points.count ( ) / 3;
	curves_kind ( in, from, set );

	if ( !strands_plan ( set, plan, wrong ) ) {

		why = stock::writer ( ).add ( from.path ).add ( ": " ).add ( wrong ).take ( );

		return false;

	}

	if ( !stage_work ( in.from, points.count ( ) + plan.from.count ( ) + static_cast < int64_t > ( plan.samples.count ( ) ) * plan.sides * 3, why ) )
		return false;

	if ( stage_rest ( in.from, from, stock::text ( "widths" ), value ) )
		curves_reals ( value, widths );

	if ( in.looks [ look ].material < 0 && stage_rest ( in.from, from, stock::text ( "primvars:displayColor" ), value ) && value.numbers.count ( ) > 3 ) {

		curves_reals ( value, given );

		if ( strands_spread ( plan, given, 3, colors ) && stage_rest ( in.from, from, stock::text ( "primvars:displayOpacity" ), value ) ) {

			curves_reals ( value, given );
			strands_spread ( plan, given, 1, opacity );

		}

	}

	for ( int32_t i = 0; i + 2 < colors.count ( ); i += 3 ) {

		tints.push ( in.shape.tints.count ( ) );
		in.shape.tints.push ( { colors [ i ], colors [ i + 1 ], colors [ i + 2 ], opacity.empty ( ) ? 1.0f : opacity [ i / 3 ] } );

	}

	in.shape.look = look;
	in.shape.smooth = true;
	strands_place ( plan, points, widths, in.shape.positions );

	if ( !in.shape.positions.empty ( ) )
		strands_faces ( plan, tints, in.shape );

	return true;

}