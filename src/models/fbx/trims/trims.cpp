#include "models/fbx/trims/trims.h"
#include "models/fbx/spreading/spreading.h"
#include "models/forms/curves/curves.h"
#include "models/forms/facing/facing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_trim ( fbx_file& file, int32_t object, bool& cut, stock::text& why ) {

	fbx_document& into = file.document;
	int32_t surface = fbx_down ( file, object, fbx_class::SURFACE );
	int32_t element = file.objects [ object ].element;
	fbx_surface_side sides [ 2 ];
	form_quilt quilt;
	form_mesh mesh;
	fbx_net net;
	stock::text missed;

	cut = false;

	if ( surface < 0 )
		return true;

	int32_t under = file.objects [ surface ].element;

	if ( !fbx_surface_open ( into, under, sides, net.points, why ) || !fbx_trim_quilt ( into, sides, net.points, quilt, why ) )
		return false;

	bool flat = true;
	bool trimmed = fbx_down ( file, object, fbx_class::BOUNDARY ) >= 0;

	if ( !fbx_trim_loops ( file, object, quilt, flat, why ) )
		return false;

	if ( !flat || ( trimmed && quilt.loops.empty ( ) ) || !form_quilt_mesh ( quilt, mesh, missed ) )
		return true;

	net.sides = sides;
	net.flips = ( fbx_whole_of ( into, fbx_child ( into, element, "FlipNormals" ), 0, 0 ) != 0 ) != ( fbx_whole_of ( into, fbx_child ( into, under, "FlipNormals" ), 0, 0 ) != 0 );

	for ( const form_corner& one : mesh.corners ) {

		const double place [ 3 ] = { one.point.x, one.point.y, one.point.z };
		const double normal [ 3 ] = { one.normal.x, one.normal.y, one.normal.z };

		net.spots.push ( one.at );
		net.places.add ( place, 3 );

		for ( double part : normal )
			net.normals.push ( net.flips ? -part : part );

	}

	for ( int32_t i = 0; i + 2 < mesh.triangles.count ( ); i += 3 ) {

		net.corners.push ( mesh.triangles [ i ] );
		net.corners.push ( mesh.triangles [ i + ( net.flips ? 2 : 1 ) ] );
		net.corners.push ( -1 - static_cast < int64_t > ( mesh.triangles [ i + ( net.flips ? 1 : 2 ) ] ) );

	}

	cut = true;

	if ( !fbx_trim_materials ( into, under, element ) ) {

		why = stock::text ( "the file has more elements than Lathe takes" );

		return false;

	}

	net.under = under;

	return fbx_spread ( file, object, net, why );

}

bool models::fbx_trim_quilt ( const fbx_document& from, const fbx_surface_side* sides, const fbx_value& points, form_quilt& out, stock::text& why ) {

	stock::list < double > places;
	stock::list < double > weights;

	if ( static_cast < int64_t > ( sides [ 0 ].count ) * sides [ 1 ].count > FORM_POLES_MOST ) {

		why = stock::text ( "it has more points than Lathe takes" );

		return false;

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		out.surface.degrees [ side ] = sides [ side ].order - 1;
		out.surface.counts [ side ] = sides [ side ].count;
		out.surface.knots [ side ] = sides [ side ].knots;

	}

	for ( int32_t y = 0; y < sides [ 1 ].count; y++ )
		for ( int32_t x = 0; x < sides [ 0 ].count; x++ ) {

			int32_t at = ( y % sides [ 1 ].held * sides [ 0 ].held + x % sides [ 0 ].held ) * 4;

			for ( int32_t k = 0; k < 3; k++ )
				places.push ( fbx_real_at ( from, &points, at + k ) );

			weights.push ( fbx_real_at ( from, &points, at + 3 ) );

		}

	return form_quilt_ready ( out, places, weights, why );

}

bool models::fbx_trim_loops ( const fbx_file& file, int32_t object, form_quilt& out, bool& flat, stock::text& why ) {

	const form_surface& surface = out.surface;
	double close = stock::max ( surface.highs [ 0 ] - surface.lows [ 0 ], surface.highs [ 1 ] - surface.lows [ 1 ] ) * FBX_TRIM_CLOSE;
	int64_t curves = 0;
	int64_t spots = 0;
	form_trims trims;

	for ( int32_t at = file.objects [ object ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		int32_t boundary = file.links [ at ].child;
		stock::list < fbx_edge > edges;

		if ( file.objects [ boundary ].kind != fbx_class::BOUNDARY )
			continue;

		for ( int32_t down = file.objects [ boundary ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			int32_t curve = file.links [ down ].child;
			fbx_edge edge;

			if ( file.objects [ curve ].kind != fbx_class::EDGE )
				continue;

			if ( !fbx_edge_read ( file.document, file.objects [ curve ].element, edge, flat, why ) )
				return false;

			curves++;
			spots += edge.spots.count ( );

			if ( curves > FORM_PATCH_CURVES_MOST || spots > FORM_POLES_MOST ) {

				why = stock::text ( "it has more trims than Lathe takes" );

				return false;

			}

			edges.push ( stock::move ( edge ) );

		}

		fbx_edges_chain ( edges, close );
		trims.loops.push ( edges.count ( ) );

		for ( const fbx_edge& edge : edges ) {

			trims.counts.push ( edge.spots.count ( ) / 3 );
			trims.orders.push ( edge.order );
			trims.knots.add ( edge.knots.data ( ), edge.knots.count ( ) );
			trims.spots.add ( edge.spots.data ( ), edge.spots.count ( ) );

		}

	}

	return !flat || form_quilt_trim ( out, trims, why );

}

bool models::fbx_edge_read ( const fbx_document& from, int32_t element, fbx_edge& out, bool& flat, stock::text& why ) {

	const fbx_value* points = fbx_array_of ( from, element, "Points" );
	const fbx_value* knots = fbx_array_of ( from, element, "KnotVector" );
	int64_t order = fbx_whole_of ( from, fbx_child ( from, element, "Order" ), 0, 0 );
	bool even = fbx_whole_of ( from, fbx_child ( from, element, "Rational" ), 0, 1 ) == 0;
	bool deep = fbx_whole_of ( from, fbx_child ( from, element, "Dimension" ), 0, 2 ) > 2;
	int32_t held = fbx_array_count ( points ) / 4;
	int64_t count = fbx_array_count ( knots ) - order;
	form_curve curve;

	if ( order < 2 || order > FORM_DEGREE_MOST + 1 || held < 2 || count < order || count < held || count > held + order ) {

		why = stock::writer ( ).add ( "an edge has " ).number ( fbx_array_count ( knots ) ).add ( " knots for " ).number ( held ).add ( " points of order " ).number ( order ).take ( );

		return false;

	}

	out.order = static_cast < int32_t > ( order );
	curve.kind = form_curve_kind::SPLINE;
	curve.spline.degree = out.order - 1;

	for ( int32_t i = 0; i < knots->count; i++ )
		out.knots.push ( fbx_real_at ( from, knots, i ) );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t at = i % held * 4;
		double weight = even ? 1.0 : fbx_real_at ( from, points, at + 3 );
		form_point pole = { fbx_real_at ( from, points, at ), fbx_real_at ( from, points, at + 1 ), 0.0 };

		out.spots.push ( pole.x * weight );
		out.spots.push ( pole.y * weight );
		out.spots.push ( weight );
		curve.spline.poles.push ( pole );
		curve.spline.weights.push ( weight );
		flat = flat && !( deep && fbx_real_at ( from, points, at + 2 ) != 0.0 );

	}

	curve.spline.knots = out.knots;

	if ( !form_curve_fine ( curve ) ) {

		why = stock::text ( "an edge has knots, points or weights that cannot be used" );

		return false;

	}

	double first = 0.0;
	double last = 0.0;

	form_curve_range ( curve, first, last );

	for ( int32_t end = 0; end < 2; end++ ) {

		form_point at = form_curve_at ( curve, end == 0 ? first : last );

		out.ends [ end ] = { at.x, at.y };

	}

	return true;

}

void models::fbx_edge_turn ( fbx_edge& edge ) {

	int32_t knots = edge.knots.count ( );
	int32_t spots = edge.spots.count ( ) / 3;
	double whole = edge.knots [ 0 ] + edge.knots [ knots - 1 ];

	for ( int32_t i = 0; i < knots / 2; i++ )
		stock::swap ( edge.knots [ i ], edge.knots [ knots - 1 - i ] );

	for ( double& knot : edge.knots )
		knot = whole - knot;

	for ( int32_t i = 0; i < spots / 2; i++ )
		for ( int32_t k = 0; k < 3; k++ )
			stock::swap ( edge.spots [ i * 3 + k ], edge.spots [ ( spots - 1 - i ) * 3 + k ] );

	stock::swap ( edge.ends [ 0 ], edge.ends [ 1 ] );

}

void models::fbx_edges_chain ( stock::list < fbx_edge >& edges, double close ) {

	for ( int32_t i = 0; i + 1 < edges.count ( ); i++ ) {

		const form_spot& from = edges [ i ].ends [ 1 ];
		bool met = false;

		for ( int32_t k = i + 1; k < edges.count ( ) && !met; k++ ) {

			for ( int32_t end = 0; end < 2 && !met; end++ ) {

				const form_spot& to = edges [ k ].ends [ end ];

				if ( stock::abs ( to.u - from.u ) > close || stock::abs ( to.v - from.v ) > close )
					continue;

				met = true;

				if ( end == 1 )
					fbx_edge_turn ( edges [ k ] );

				if ( k != i + 1 )
					stock::swap ( edges [ k ], edges [ i + 1 ] );

			}

		}

	}

}

bool models::fbx_trim_materials ( fbx_document& into, int32_t surface, int32_t trim ) {

	const char* name = "LayerElementMaterial";
	const fbx_value* held = fbx_array_of ( into, fbx_child ( into, surface, name ), "Materials" );
	stock::list < int64_t > first;

	if ( fbx_child ( into, trim, name ) >= 0 || fbx_array_count ( held ) == 0 )
		return true;

	first.push ( fbx_whole_at ( into, held, 0 ) );

	return fbx_surface_layer ( into, trim, name, "Materials", "AllSame", stock::list < double > ( ), first );

}