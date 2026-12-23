#include "models/forms/sewing/sewing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::form_sew ( form_mesh& mesh ) {

	form_seams in;
	form_mesh made;
	stock::list < form_point > points;

	for ( const form_corner& one : mesh.corners )
		points.push ( one.point );

	if ( !form_seams_open ( in, points, mesh.triangles ) || in.loose.empty ( ) || static_cast < int64_t > ( in.loose.count ( ) ) * in.loose.count ( ) > FORM_SEW_WORK )
		return false;

	for ( int32_t i = 0; i + 2 < mesh.triangles.count ( ); i += 3 ) {

		form_corner corners [ 3 ];
		int32_t spots [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			spots [ k ] = in.corners [ mesh.triangles [ i + k ] ];
			corners [ k ] = mesh.corners [ mesh.triangles [ i + k ] ];
			corners [ k ].point = in.spots [ spots [ k ] ];

		}

		if ( !form_seam_thin ( in, spots ) )
			form_seam_fill ( in, corners, spots, made );

	}

	if ( made.triangles.empty ( ) )
		return false;

	mesh = stock::move ( made );

	return true;

}

bool models::form_seams_open ( form_seams& in, const stock::list < form_point >& points, const stock::list < int32_t >& triangles ) {

	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };

	for ( const form_point& one : points ) {

		if ( !form_finite ( one ) )
			return false;

		low = { stock::min ( low.x, one.x ), stock::min ( low.y, one.y ), stock::min ( low.z, one.z ) };
		high = { stock::max ( high.x, one.x ), stock::max ( high.y, one.y ), stock::max ( high.z, one.z ) };

	}

	if ( points.empty ( ) || form_apart ( low, high ) <= 0.0 )
		return false;

	in.close = form_apart ( low, high ) * in.share;

	for ( const form_point& one : points )
		in.corners.push ( form_seam_spot ( in, form_add ( one, low, -1.0 ) ) );

	form_seam_count ( in, triangles );

	for ( form_point& one : in.spots )
		one = form_add ( one, low );

	return true;

}

int32_t models::form_seam_root ( stock::list < int32_t >& roots, int32_t spot ) {

	while ( roots [ spot ] != spot ) {

		roots [ spot ] = roots [ roots [ spot ] ];
		spot = roots [ spot ];

	}

	return spot;

}

int32_t models::form_sheets ( const form_shape& shape, int32_t first_point, int32_t first_triangle ) {

	form_seams in;
	stock::list < form_point > points;
	stock::list < int32_t > triangles;
	stock::list < int32_t > roots;
	stock::table < int32_t, bool > open;

	for ( int32_t i = first_point; i < shape.points.count ( ); i++ )
		points.push ( shape.points [ i ] );

	for ( int32_t i = first_triangle; i < shape.triangles.count ( ); i++ )
		triangles.push ( shape.triangles [ i ] - first_point );

	in.thin = true;
	in.share = FORM_SHEET_CLOSE;

	if ( !form_seams_open ( in, points, triangles ) )
		return 0;

	for ( int32_t i = 0; i < in.spots.count ( ); i++ )
		roots.push ( i );

	for ( int32_t i = 0; i < triangles.count ( ); i++ )
		roots [ form_seam_root ( roots, in.corners [ triangles [ i ] ] ) ] = form_seam_root ( roots, in.corners [ triangles [ i / 3 * 3 ] ] );

	for ( int32_t spot : in.loose )
		open.set ( form_seam_root ( roots, spot ), true );

	return open.count ( );

}

stock::text models::form_told ( int64_t sheets, int64_t missed, int64_t uncut ) {

	stock::writer out;

	if ( sheets > 0 )
		out.number ( sheets ).add ( sheets == 1 ? " open sheet, which has no volume of its own" : " open sheets, which have no volume of their own" );

	if ( missed > 0 )
		out.add ( out.empty ( ) ? "" : ", " ).number ( missed ).add ( missed == 1 ? " face left out because it could not be built" : " faces left out because they could not be built" );

	if ( uncut > 0 )
		out.add ( out.empty ( ) ? "" : ", " ).number ( uncut ).add ( uncut == 1 ? " cut left undone" : " cuts left undone" );

	return out.take ( );

}

uint64_t models::form_seam_cell ( int64_t x, int64_t y, int64_t z ) {

	return static_cast < uint64_t > ( x ) * 0x9E3779B97F4A7C15ull ^ static_cast < uint64_t > ( y ) * 0xC2B2AE3D27D4EB4Full ^ static_cast < uint64_t > ( z ) * 0x165667B19E3779F9ull;

}

int32_t models::form_seam_spot ( form_seams& in, const form_point& point ) {

	double size = in.close * 8.0;
	int64_t least [ 3 ] = { static_cast < int64_t > ( ( point.x + in.close * 7.0 ) / size ), static_cast < int64_t > ( ( point.y + in.close * 7.0 ) / size ), static_cast < int64_t > ( ( point.z + in.close * 7.0 ) / size ) };
	int64_t most [ 3 ] = { static_cast < int64_t > ( ( point.x + in.close * 9.0 ) / size ), static_cast < int64_t > ( ( point.y + in.close * 9.0 ) / size ), static_cast < int64_t > ( ( point.z + in.close * 9.0 ) / size ) };

	for ( int64_t x = least [ 0 ]; x <= most [ 0 ]; x++ )
		for ( int64_t y = least [ 1 ]; y <= most [ 1 ]; y++ )
			for ( int64_t z = least [ 2 ]; z <= most [ 2 ]; z++ ) {

				const int32_t* first = in.cells.find ( form_seam_cell ( x, y, z ) );

				for ( int32_t at = first ? *first : -1; at >= 0; at = in.next [ at ] )
					if ( form_apart ( in.spots [ at ], point ) <= in.close )
						return at;

			}

	uint64_t cell = form_seam_cell ( static_cast < int64_t > ( point.x / size ) + 1, static_cast < int64_t > ( point.y / size ) + 1, static_cast < int64_t > ( point.z / size ) + 1 );
	const int32_t* first = in.cells.find ( cell );
	int32_t made = in.spots.count ( );

	in.next.push ( first ? *first : -1 );
	in.spots.push ( point );
	in.cells.set ( cell, made );

	return made;

}

uint64_t models::form_seam_edge ( int32_t from, int32_t to ) {

	return static_cast < uint64_t > ( stock::min ( from, to ) ) << 32 | static_cast < uint64_t > ( stock::max ( from, to ) );

}

bool models::form_seam_flat ( const int32_t* spots ) {

	return spots [ 0 ] == spots [ 1 ] || spots [ 1 ] == spots [ 2 ] || spots [ 2 ] == spots [ 0 ];

}

bool models::form_seam_thin ( const form_seams& in, const int32_t* spots ) {

	form_point a = form_add ( in.spots [ spots [ 1 ] ], in.spots [ spots [ 0 ] ], -1.0 );
	form_point b = form_add ( in.spots [ spots [ 2 ] ], in.spots [ spots [ 0 ] ], -1.0 );
	double longest = stock::max ( stock::max ( form_length ( a ), form_length ( b ) ), form_apart ( in.spots [ spots [ 1 ] ], in.spots [ spots [ 2 ] ] ) );

	return form_seam_flat ( spots ) || form_length ( form_cross ( a, b ) ) <= longest * in.close;

}

void models::form_seam_count ( form_seams& in, const stock::list < int32_t >& triangles ) {

	stock::table < int32_t, bool > seen;

	for ( int32_t round = 0; round < 2; round++ )
		for ( int32_t i = 0; i + 2 < triangles.count ( ); i += 3 ) {

			int32_t spots [ 3 ] = { in.corners [ triangles [ i ] ], in.corners [ triangles [ i + 1 ] ], in.corners [ triangles [ i + 2 ] ] };

			if ( in.thin ? form_seam_flat ( spots ) : form_seam_thin ( in, spots ) )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t from = spots [ k ];
				int32_t to = spots [ ( k + 1 ) % 3 ];
				uint64_t edge = form_seam_edge ( from, to );
				const int32_t* held = in.edges.find ( edge );

				if ( round == 0 ) {

					in.edges.set ( edge, ( held ? *held : 0 ) + ( from < to ? 1 : -1 ) );

					continue;

				}

				if ( !held || !*held )
					continue;

				const int32_t ends [ 2 ] = { from, to };

				for ( int32_t one : ends )
					if ( !seen.has ( one ) ) {

						seen.set ( one, true );
						in.loose.push ( one );

					}

			}

		}

}

void models::form_seam_stitches ( const form_seams& in, int32_t from, int32_t to, stock::list < form_stitch >& out ) {

	const int32_t* held = in.edges.find ( form_seam_edge ( from, to ) );
	form_point way = form_add ( in.spots [ to ], in.spots [ from ], -1.0 );
	double length = form_length ( way );

	if ( !held || !*held || length <= in.close * 2.0 )
		return;

	for ( int32_t spot : in.loose ) {

		form_point step = form_add ( in.spots [ spot ], in.spots [ from ], -1.0 );
		form_stitch made = { spot, form_dot ( step, way ) / length };

		if ( spot == from || spot == to || made.along <= in.close || made.along >= length - in.close || form_length ( form_add ( step, way, -made.along / length ) ) > in.close )
			continue;

		made.along /= length;
		out.push ( made );

		for ( int32_t i = out.count ( ) - 1; i > 0 && out [ i ].along < out [ i - 1 ].along; i-- )
			stock::swap ( out [ i ], out [ i - 1 ] );

	}

}

models::form_corner models::form_seam_between ( const form_corner& from, const form_corner& to, const form_point& point, double along ) {

	form_corner made = from;

	made.point = point;
	made.normal = form_unit ( form_add ( form_scaled ( from.normal, 1.0 - along ), to.normal, along ) );

	return form_length ( made.normal ) > 0.0 ? made : from;

}

void models::form_seam_fill ( const form_seams& in, const form_corner* corners, const int32_t* spots, form_mesh& out ) {

	stock::list < form_corner > ring;
	int32_t base = out.corners.count ( );
	int32_t split = 0;
	int32_t tip = 0;

	for ( int32_t k = 0; k < 3; k++ ) {

		stock::list < form_stitch > stitches;
		const form_corner& to = corners [ ( k + 1 ) % 3 ];

		form_seam_stitches ( in, spots [ k ], spots [ ( k + 1 ) % 3 ], stitches );
		ring.push ( corners [ k ] );

		for ( const form_stitch& one : stitches )
			ring.push ( form_seam_between ( corners [ k ], to, in.spots [ one.spot ], one.along ) );

		if ( stitches.empty ( ) )
			continue;

		split++;
		tip = ( k + 2 ) % 3;

	}

	if ( split > 1 ) {

		form_corner middle = corners [ 0 ];

		middle.point = form_scaled ( form_add ( form_add ( corners [ 0 ].point, corners [ 1 ].point ), corners [ 2 ].point ), 1.0 / 3.0 );
		middle.normal = form_unit ( form_add ( form_add ( corners [ 0 ].normal, corners [ 1 ].normal ), corners [ 2 ].normal ) );

		if ( form_length ( middle.normal ) == 0.0 )
			middle.normal = corners [ 0 ].normal;

		out.corners.push ( middle );

	}

	int32_t lead = split > 1 ? 1 : 0;
	int32_t start = 0;

	for ( int32_t i = 0; i < ring.count ( ); i++ ) {

		if ( split == 1 && ring [ i ].point.x == corners [ tip ].point.x && ring [ i ].point.y == corners [ tip ].point.y && ring [ i ].point.z == corners [ tip ].point.z )
			start = i;

		out.corners.push ( ring [ i ] );

	}

	for ( int32_t i = lead ? 0 : 1; i < ring.count ( ) - ( lead ? 0 : 1 ); i++ ) {

		out.triangles.push ( lead ? base : base + start );
		out.triangles.push ( base + lead + ( start + i ) % ring.count ( ) );
		out.triangles.push ( base + lead + ( start + i + 1 ) % ring.count ( ) );

	}

}