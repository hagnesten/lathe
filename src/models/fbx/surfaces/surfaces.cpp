#include "models/fbx/surfaces/surfaces.h"
#include "models/fbx/spreading/spreading.h"
#include "models/fbx/trims/trims.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_surfaces ( fbx_file& file, model& out, stock::text& why ) {

	stock::list < int32_t > made;
	int32_t left = 0;

	for ( int32_t o = 0; o < file.objects.count ( ); o++ ) {

		bool trimmed = file.objects [ o ].kind == fbx_class::TRIM;
		bool plain = file.objects [ o ].kind == fbx_class::SURFACE && ( fbx_up ( file, o, fbx_class::MODEL ) >= 0 || fbx_up ( file, o, fbx_class::TRIM ) < 0 );
		bool cut = true;

		if ( !trimmed && !plain )
			continue;

		if ( trimmed ? !fbx_trim ( file, o, cut, why ) : !fbx_surface ( file, o, why ) ) {

			why = stock::writer ( ).add ( trimmed ? "in the trimmed surface " : "in the surface " ).add ( fbx_object_name ( file, o ) ).add ( ", " ).add ( why ).take ( );

			return false;

		}

		if ( cut )
			made.push ( o );
		else
			left++;

	}

	for ( int32_t o : made )
		file.objects [ o ].kind = fbx_class::GEOMETRY;

	if ( left > 0 )
		out.remark = stock::writer ( ).number ( left ).add ( left == 1 ? " trimmed surface left out because its edges could not be followed" : " trimmed surfaces left out because their edges could not be followed" ).take ( );

	return true;

}

bool models::fbx_surface_open ( const fbx_document& from, int32_t element, fbx_surface_side* sides, fbx_value& points, stock::text& why ) {

	if ( !fbx_surface_side_read ( from, element, 0, sides [ 0 ], why ) || !fbx_surface_side_read ( from, element, 1, sides [ 1 ], why ) )
		return false;

	const fbx_value* held = fbx_array_of ( from, element, "Points" );
	int64_t needed = static_cast < int64_t > ( sides [ 0 ].held ) * sides [ 1 ].held * 4;

	if ( fbx_array_count ( held ) == needed ) {

		points = *held;

		return true;

	}

	why = stock::writer ( ).number ( needed ).add ( " numbers place its points and the file has " ).number ( fbx_array_count ( held ) ).take ( );

	return false;

}

bool models::fbx_surface ( fbx_file& file, int32_t object, stock::text& why ) {

	fbx_document& into = file.document;
	int32_t geometry = file.objects [ object ].element;
	fbx_surface_side sides [ 2 ];
	fbx_net net;

	if ( !fbx_surface_open ( into, geometry, sides, net.points, why ) )
		return false;

	int32_t wide = sides [ 0 ].at.count ( );
	int32_t tall = sides [ 1 ].at.count ( );
	double reach = 0.0;

	if ( static_cast < int64_t > ( wide ) * tall * sides [ 0 ].order * sides [ 1 ].order > FBX_SURFACE_WORK_MOST ) {

		why = stock::text ( "it splits into more points than Lathe takes" );

		return false;

	}

	net.sides = sides;
	net.flips = fbx_whole_of ( into, fbx_child ( into, geometry, "FlipNormals" ), 0, 0 ) != 0;

	for ( int32_t y = 0; y < tall; y++ ) {

		for ( int32_t x = 0; x < wide; x++ ) {

			double normal [ 3 ] = { 0.0, 0.0, 0.0 };
			fbx_surface_spot spot;

			net.spots.push ( { sides [ 0 ].at [ x ], sides [ 1 ].at [ y ] } );
			fbx_surface_faces ( into, net.points, sides, net.spots.back ( ), spot, normal );

			for ( int32_t k = 0; k < 3; k++ ) {

				net.places.push ( spot.place [ k ] );
				net.normals.push ( net.flips ? -normal [ k ] : normal [ k ] );

			}

		}

	}

	for ( double one : net.places )
		reach = stock::max ( reach, stock::abs ( one ) );

	for ( int32_t y = 0; y + 1 < tall; y++ ) {

		for ( int32_t x = 0; x + 1 < wide; x++ ) {

			const int32_t square [ 4 ] = { y * wide + x, y * wide + x + 1, ( y + 1 ) * wide + x + 1, ( y + 1 ) * wide + x };
			int32_t kept [ 4 ] = { };
			int32_t count = 0;

			for ( int32_t c = 0; c < 4; c++ ) {

				int32_t here = square [ net.flips ? 3 - c : c ];
				bool twice = false;

				for ( int32_t k = 0; k < count; k++ )
					twice = twice || fbx_surface_meets ( net.places.data ( ) + here * 3, net.places.data ( ) + kept [ k ] * 3, reach );

				if ( !twice )
					kept [ count++ ] = here;

			}

			for ( int32_t k = 0; count >= 3 && k < count; k++ )
				net.corners.push ( k + 1 < count ? kept [ k ] : -1 - static_cast < int64_t > ( kept [ k ] ) );

		}

	}

	return fbx_spread ( file, object, net, why );

}

void models::fbx_surface_faces ( const fbx_document& from, const fbx_value& points, const fbx_surface_side* sides, const form_spot& at, fbx_surface_spot& out, double* normal ) {

	double u = at.u + ( ( sides [ 0 ].first + sides [ 0 ].last ) * 0.5 - at.u ) * FBX_SURFACE_NUDGE;
	double v = at.v + ( ( sides [ 1 ].first + sides [ 1 ].last ) * 0.5 - at.v ) * FBX_SURFACE_NUDGE;
	fbx_surface_spot near;

	fbx_surface_at ( from, &points, sides, at.u, at.v, out );

	if ( fbx_surface_normal ( out, normal ) )
		return;

	fbx_surface_at ( from, &points, sides, u, v, near );
	fbx_surface_normal ( near, normal );

}

bool models::fbx_surface_side_read ( const fbx_document& from, int32_t geometry, int32_t which, fbx_surface_side& out, stock::text& why ) {

	const fbx_value* knots = fbx_array_of ( from, geometry, which == 0 ? "KnotVectorU" : "KnotVectorV" );
	const char* named = fbx_child ( from, geometry, "NurbsSurfaceOrder" ) >= 0 ? "NurbsSurfaceOrder" : "NurbOrder";
	int32_t orders = fbx_child ( from, geometry, named );
	int32_t sizes = fbx_child ( from, geometry, "Dimensions" );
	int32_t steps = fbx_child ( from, geometry, "Step" );
	const fbx_value* order_list = fbx_array_of ( from, geometry, named );
	const fbx_value* size_list = fbx_array_of ( from, geometry, "Dimensions" );
	const fbx_value* step_list = fbx_array_of ( from, geometry, "Step" );
	int64_t order = order_list ? fbx_whole_at ( from, order_list, which ) : fbx_whole_of ( from, orders, which, 0 );
	int64_t held = size_list ? fbx_whole_at ( from, size_list, which ) : fbx_whole_of ( from, sizes, which, 0 );
	int64_t step = step_list ? fbx_whole_at ( from, step_list, which ) : fbx_whole_of ( from, steps, which, 0 );
	int64_t count = fbx_array_count ( knots ) - order;

	if ( order < 2 || order > FBX_SURFACE_ORDER_MOST || held < 2 || held > FBX_SURFACE_POINTS_MOST || count < order || count < held || count > held + order ) {

		why = stock::writer ( ).number ( fbx_array_count ( knots ) ).add ( " knots do not fit " ).number ( held ).add ( " points of order " ).number ( order ).take ( );

		return false;

	}

	out.order = static_cast < int32_t > ( order );
	out.held = static_cast < int32_t > ( held );
	out.count = static_cast < int32_t > ( count );
	out.step = step > 0 ? static_cast < int32_t > ( stock::min ( step, static_cast < int64_t > ( FBX_SURFACE_STEP_MOST ) ) ) : FBX_SURFACE_STEP;

	for ( int32_t i = 0; i < knots->count; i++ ) {

		double knot = fbx_real_at ( from, knots, i );

		if ( !stock::is_finite ( knot ) || ( i > 0 && knot < out.knots [ i - 1 ] ) ) {

			why = stock::text ( "its knots do not rise" );

			return false;

		}

		out.knots.push ( knot );

	}

	out.first = out.knots [ out.order - 1 ];
	out.last = out.knots [ out.count ];

	for ( int32_t i = out.order - 1; i < out.count; i++ )
		for ( int32_t s = 0; s < out.step && out.knots [ i + 1 ] > out.knots [ i ] && out.at.count ( ) < FBX_SURFACE_POINTS_MOST; s++ )
			out.at.push ( out.knots [ i ] + ( out.knots [ i + 1 ] - out.knots [ i ] ) * s / out.step );

	out.at.push ( out.last );

	if ( out.last > out.first )
		return true;

	why = stock::text ( "its knots do not rise" );

	return false;

}

void models::fbx_surface_blend_at ( const fbx_surface_side& side, double at, fbx_surface_blend& out ) {

	int32_t degree = side.order - 1;
	int32_t low = degree;
	int32_t high = side.count;
	double left [ FBX_SURFACE_ORDER_MOST ] = { };
	double right [ FBX_SURFACE_ORDER_MOST ] = { };
	double below [ FBX_SURFACE_ORDER_MOST ] = { };

	while ( high - low > 1 ) {

		int32_t half = low + ( high - low ) / 2;

		if ( side.knots [ half ] <= at )
			low = half;
		else
			high = half;

	}

	while ( low > degree && side.knots [ low + 1 ] <= side.knots [ low ] )
		low--;

	out.first = low - degree;
	out.value [ 0 ] = 1.0;

	for ( int32_t d = 1; d <= degree; d++ ) {

		double carried = 0.0;

		left [ d ] = at - side.knots [ low + 1 - d ];
		right [ d ] = side.knots [ low + d ] - at;

		if ( d == degree )
			for ( int32_t k = 0; k < d; k++ )
				below [ k ] = out.value [ k ];

		for ( int32_t k = 0; k < d; k++ ) {

			double span = right [ k + 1 ] + left [ d - k ];
			double share = span > 0.0 ? out.value [ k ] / span : 0.0;

			out.value [ k ] = carried + right [ k + 1 ] * share;
			carried = left [ d - k ] * share;

		}

		out.value [ d ] = carried;

	}

	for ( int32_t k = 0; k <= degree; k++ ) {

		double before = k > 0 ? side.knots [ low + k ] - side.knots [ low + k - degree ] : 0.0;
		double after = k < degree ? side.knots [ low + k + 1 ] - side.knots [ low + k + 1 - degree ] : 0.0;

		out.slope [ k ] = degree * ( ( before > 0.0 ? below [ k - 1 ] / before : 0.0 ) - ( after > 0.0 ? below [ k ] / after : 0.0 ) );

	}

}

void models::fbx_surface_at ( const fbx_document& from, const fbx_value* points, const fbx_surface_side* sides, double u, double v, fbx_surface_spot& out ) {

	fbx_surface_blend across;
	fbx_surface_blend along;
	double sum [ 3 ] [ 4 ] = { };

	fbx_surface_blend_at ( sides [ 0 ], u, across );
	fbx_surface_blend_at ( sides [ 1 ], v, along );

	for ( int32_t y = 0; y < sides [ 1 ].order; y++ ) {

		int32_t row = ( along.first + y ) % sides [ 1 ].held;

		for ( int32_t x = 0; x < sides [ 0 ].order; x++ ) {

			int32_t at = ( row * sides [ 0 ].held + ( across.first + x ) % sides [ 0 ].held ) * 4;
			double weight = fbx_real_at ( from, points, at + 3 );
			const double shares [ 3 ] = { across.value [ x ] * along.value [ y ], across.slope [ x ] * along.value [ y ], across.value [ x ] * along.slope [ y ] };

			for ( int32_t s = 0; s < 3; s++ ) {

				for ( int32_t k = 0; k < 3; k++ )
					sum [ s ] [ k ] += shares [ s ] * weight * fbx_real_at ( from, points, at + k );

				sum [ s ] [ 3 ] += shares [ s ] * weight;

			}

		}

	}

	double whole = sum [ 0 ] [ 3 ] != 0.0 ? sum [ 0 ] [ 3 ] : 1.0;

	for ( int32_t k = 0; k < 3; k++ ) {

		out.place [ k ] = sum [ 0 ] [ k ] / whole;
		out.across [ k ] = ( sum [ 1 ] [ k ] - out.place [ k ] * sum [ 1 ] [ 3 ] ) / whole;
		out.along [ k ] = ( sum [ 2 ] [ k ] - out.place [ k ] * sum [ 2 ] [ 3 ] ) / whole;

	}

}

bool models::fbx_surface_normal ( const fbx_surface_spot& spot, double* out ) {

	double made [ 3 ] = { };
	double sizes [ 2 ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t next = ( k + 1 ) % 3;
		int32_t last = ( k + 2 ) % 3;

		made [ k ] = spot.across [ next ] * spot.along [ last ] - spot.across [ last ] * spot.along [ next ];
		sizes [ 0 ] += spot.across [ k ] * spot.across [ k ];
		sizes [ 1 ] += spot.along [ k ] * spot.along [ k ];

	}

	double size = stock::sqrt ( made [ 0 ] * made [ 0 ] + made [ 1 ] * made [ 1 ] + made [ 2 ] * made [ 2 ] );

	double wide = stock::sqrt ( stock::max ( sizes [ 0 ], sizes [ 1 ] ) );
	double narrow = stock::sqrt ( stock::min ( sizes [ 0 ], sizes [ 1 ] ) );

	if ( !( narrow > wide * FBX_SURFACE_CLOSED ) || !( size > wide * narrow * 1.0e-6 ) || !stock::is_finite ( size ) )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = made [ k ] / size;

	return true;

}

bool models::fbx_surface_meets ( const double* a, const double* b, double reach ) {

	double nearest = reach * FBX_SURFACE_CLOSED;

	return stock::abs ( a [ 0 ] - b [ 0 ] ) <= nearest && stock::abs ( a [ 1 ] - b [ 1 ] ) <= nearest && stock::abs ( a [ 2 ] - b [ 2 ] ) <= nearest;

}

bool models::fbx_surface_list ( fbx_document& into, int32_t parent, const char* name, const stock::list < double >& reals, const stock::list < int64_t >& wholes ) {

	fbx_value one;
	int32_t element = 0;
	bool whole = reals.empty ( );

	one.kind = whole ? fbx_kind::WHOLES : fbx_kind::REALS;
	one.count = whole ? wholes.count ( ) : reals.count ( );
	one.from = whole ? into.wholes.count ( ) : into.reals.count ( );

	if ( static_cast < int64_t > ( one.from ) + one.count > FBX_POOL_MOST || !fbx_element_add ( into, parent, name, stock::length ( name ), element ) )
		return false;

	if ( whole )
		into.wholes.add ( wholes.data ( ), wholes.count ( ) );
	else
		into.reals.add ( reals.data ( ), reals.count ( ) );

	fbx_value_add ( into, element, one );

	return true;

}

bool models::fbx_surface_layer ( fbx_document& into, int32_t geometry, const char* name, const char* data, const char* mapping, const stock::list < double >& reals, const stock::list < int64_t >& wholes ) {

	int32_t layer = 0;
	fbx_value first;

	first.kind = fbx_kind::WHOLE;

	if ( !fbx_element_add ( into, geometry, name, stock::length ( name ), layer ) )
		return false;

	fbx_value_add ( into, layer, first );

	return fbx_surface_word ( into, layer, "MappingInformationType", mapping ) && fbx_surface_word ( into, layer, "ReferenceInformationType", "Direct" ) && fbx_surface_list ( into, layer, data, reals, wholes );

}

bool models::fbx_surface_word ( fbx_document& into, int32_t parent, const char* name, const char* value ) {

	int32_t element = 0;
	fbx_value one;

	one.kind = fbx_kind::TEXT;
	one.count = stock::length ( value );

	if ( !fbx_element_add ( into, parent, name, stock::length ( name ), element ) || !fbx_letters_add ( into, value, one.count, one.from ) )
		return false;

	fbx_value_add ( into, element, one );

	return true;

}