#include "fonts/builtin/icons/icons.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/essentials/basics/basics.h"

constinit const float fonts::icons_program [ ] = {
	ICONS_GLYPH, 59240, ICONS_LOOP, 3, 4.5f, 2.5f, 13.5f, 8.0f, 4.5f, 13.5f,
	ICONS_GLYPH, 59241, ICONS_FRAME, 3.5f, 2.5f, 3.0f, 11.0f, 0.5f, ICONS_FRAME, 8.5f, 2.5f, 3.0f, 11.0f, 0.5f,
	ICONS_GLYPH, 59162, ICONS_FRAME, 2.5f, 2.5f, 10.0f, 10.0f, 1.5f,
	ICONS_GLYPH, 59539, ICONS_LOOP, 3, 2.5f, 2.5f, 10.5f, 8.0f, 2.5f, 13.5f, ICONS_LINE, 13.5f, 2.5f, 13.5f, 13.5f,
	ICONS_GLYPH, 59320, ICONS_FRAME, 1.5f, 2.5f, 12.0f, 3.0f, 0.5f, ICONS_PATH, 4, 2.5f, 5.5f, 2.5f, 13.5f, 12.5f, 13.5f, 12.5f, 5.5f, ICONS_LINE, 6.0f, 8.5f, 9.0f, 8.5f,
	ICONS_GLYPH, 59152, ICONS_LINE, 7.5f, 1.5f, 7.5f, 13.5f, ICONS_LINE, 1.5f, 7.5f, 13.5f, 7.5f,
	ICONS_GLYPH, 59303, ICONS_PATH, 3, 4.5f, 1.5f, 1.5f, 4.5f, 4.5f, 7.5f, ICONS_LINE, 1.5f, 4.5f, 9.5f, 4.5f, ICONS_BEND, 9.5f, 9.0f, 4.5f, -90.0f, 90.0f, ICONS_LINE, 9.5f, 13.5f, 5.5f, 13.5f,
	ICONS_GLYPH, 59302, ICONS_PATH, 3, 11.0f, 1.5f, 14.0f, 4.5f, 11.0f, 7.5f, ICONS_LINE, 14.0f, 4.5f, 6.0f, 4.5f, ICONS_BEND, 6.0f, 9.0f, 4.5f, 270.0f, 90.0f, ICONS_LINE, 6.0f, 13.5f, 10.0f, 13.5f,
	ICONS_GLYPH, 59213, ICONS_LINE, 1.5f, 3.5f, 13.5f, 3.5f, ICONS_PATH, 4, 5.5f, 3.5f, 5.5f, 1.5f, 9.5f, 1.5f, 9.5f, 3.5f, ICONS_PATH, 4, 3.0f, 3.5f, 4.0f, 14.5f, 11.0f, 14.5f, 12.0f, 3.5f, ICONS_LINE, 6.5f, 6.0f, 6.5f, 12.0f, ICONS_LINE, 8.5f, 6.0f, 8.5f, 12.0f,
	ICONS_GLYPH, 59169, ICONS_RING, 9.5f, 6.5f, 5.0f, ICONS_LINE, 6.0f, 10.0f, 1.5f, 14.5f,
	ICONS_GLYPH, 59645, ICONS_DISC, 2.0f, 3.5f, 1.0f, ICONS_DISC, 2.0f, 7.5f, 1.0f, ICONS_DISC, 2.0f, 11.5f, 1.0f, ICONS_LINE, 5.0f, 3.5f, 14.5f, 3.5f, ICONS_LINE, 5.0f, 7.5f, 14.5f, 7.5f, ICONS_LINE, 5.0f, 11.5f, 14.5f, 11.5f,
	ICONS_GLYPH, 59881, ICONS_LINE, 1.5f, 4.5f, 3.0f, 4.5f, ICONS_RING, 5.0f, 4.5f, 1.5f, ICONS_LINE, 7.0f, 4.5f, 13.5f, 4.5f, ICONS_LINE, 1.5f, 10.5f, 8.0f, 10.5f, ICONS_RING, 10.0f, 10.5f, 1.5f, ICONS_LINE, 12.0f, 10.5f, 13.5f, 10.5f,
	ICONS_GLYPH, 59222, ICONS_FRAME, 1.5f, 2.5f, 12.0f, 11.0f, 1.0f, ICONS_PATH, 3, 4.5f, 6.0f, 6.5f, 8.0f, 4.5f, 10.0f, ICONS_LINE, 8.0f, 10.5f, 10.5f, 10.5f,
	ICONS_GLYPH, 59448, ICONS_LOOP, 6, 1.5f, 2.5f, 5.5f, 2.5f, 7.0f, 4.0f, 13.5f, 4.0f, 13.5f, 12.5f, 1.5f, 12.5f,
	ICONS_GLYPH, 59237, ICONS_FRAME, 0.5f, 3.5f, 14.0f, 9.0f, 1.0f, ICONS_DISC, 3.0f, 6.5f, 0.6f, ICONS_DISC, 5.5f, 6.5f, 0.6f, ICONS_DISC, 7.5f, 6.5f, 0.6f, ICONS_DISC, 9.5f, 6.5f, 0.6f, ICONS_DISC, 12.0f, 6.5f, 0.6f, ICONS_DISC, 3.0f, 9.5f, 0.6f, ICONS_DISC, 12.0f, 9.5f, 0.6f, ICONS_LINE, 5.5f, 9.5f, 9.5f, 9.5f,
	ICONS_GLYPH, 59170, ICONS_FRAME, 1.5f, 4.5f, 12.0f, 9.0f, 1.5f, ICONS_PATH, 4, 4.5f, 4.5f, 5.5f, 2.5f, 9.5f, 2.5f, 10.5f, 4.5f, ICONS_RING, 7.5f, 9.0f, 2.5f,
	ICONS_GLYPH, 59149, ICONS_PATH, 3, 2.5f, 5.0f, 7.5f, 10.0f, 12.5f, 5.0f,
	ICONS_GLYPH, 59244, ICONS_PATH, 3, 5.0f, 2.5f, 10.0f, 7.5f, 5.0f, 12.5f,
	ICONS_GLYPH, 59153, ICONS_LINE, 2.0f, 2.0f, 13.0f, 13.0f, ICONS_LINE, 13.0f, 2.0f, 2.0f, 13.0f,
	ICONS_GLYPH, 59581, ICONS_LOOP, 7, 1.5f, 2.5f, 14.5f, 2.5f, 14.5f, 11.0f, 7.5f, 11.0f, 4.5f, 14.0f, 4.5f, 11.0f, 1.5f, 11.0f,
	ICONS_GLYPH, 59752, ICONS_FRAME, 5.0f, 1.5f, 5.0f, 4.0f, 0.5f, ICONS_FRAME, 1.0f, 9.5f, 5.0f, 4.0f, 0.5f, ICONS_FRAME, 9.0f, 9.5f, 5.0f, 4.0f, 0.5f, ICONS_LINE, 7.5f, 5.5f, 7.5f, 7.5f, ICONS_PATH, 4, 3.5f, 9.5f, 3.5f, 7.5f, 11.5f, 7.5f, 11.5f, 9.5f,
	ICONS_GLYPH, 59336, ICONS_RING, 7.5f, 7.5f, 6.0f, ICONS_DISC, 7.5f, 7.5f, 3.0f,
	ICONS_GLYPH, 59155, ICONS_GEAR, 7.5f, 7.5f, 5.0f, 6.75f, 8, 0.15f, 0.24f, ICONS_RING, 7.5f, 7.5f, 2.25f,
	ICONS_GLYPH, 59696, ICONS_RING, 7.5f, 7.5f, 6.5f, ICONS_PATH, 3, 4.5f, 7.7f, 6.7f, 9.9f, 10.7f, 5.5f,
	ICONS_GLYPH, 59322, ICONS_LOOP, 3, 7.5f, 1.5f, 14.0f, 13.5f, 1.0f, 13.5f, ICONS_LINE, 7.5f, 5.5f, 7.5f, 9.5f, ICONS_DISC, 7.5f, 11.5f, 0.75f,
	ICONS_GLYPH, 59214, ICONS_LOOP, 5, 2.5f, 2.5f, 10.5f, 2.5f, 12.5f, 4.5f, 12.5f, 12.5f, 2.5f, 12.5f, ICONS_PATH, 4, 5.0f, 2.5f, 5.0f, 5.5f, 9.5f, 5.5f, 9.5f, 2.5f, ICONS_PATH, 4, 4.5f, 12.5f, 4.5f, 8.5f, 10.5f, 8.5f, 10.5f, 12.5f,
	ICONS_GLYPH, 59166, ICONS_RING, 9.5f, 6.5f, 5.0f, ICONS_LINE, 6.0f, 10.0f, 1.5f, 14.5f, ICONS_LINE, 9.5f, 4.5f, 9.5f, 8.5f, ICONS_LINE, 7.5f, 6.5f, 11.5f, 6.5f,
	ICONS_GLYPH, 59167, ICONS_RING, 9.5f, 6.5f, 5.0f, ICONS_LINE, 6.0f, 10.0f, 1.5f, 14.5f, ICONS_LINE, 7.5f, 6.5f, 11.5f, 6.5f,
	ICONS_GLYPH, 59142, ICONS_RING, 7.5f, 7.5f, 3.0f, ICONS_RAYS, 7.5f, 7.5f, 5.0f, 6.5f, 8,
	ICONS_GLYPH, 59330, ICONS_LINE, 7.5f, 1.5f, 7.5f, 13.5f, ICONS_LINE, 1.5f, 7.5f, 13.5f, 7.5f, ICONS_PATH, 3, 5.5f, 3.5f, 7.5f, 1.5f, 9.5f, 3.5f, ICONS_PATH, 3, 5.5f, 11.5f, 7.5f, 13.5f, 9.5f, 11.5f, ICONS_PATH, 3, 3.5f, 5.5f, 1.5f, 7.5f, 3.5f, 9.5f, ICONS_PATH, 3, 11.5f, 5.5f, 13.5f, 7.5f, 11.5f, 9.5f,
	ICONS_GLYPH, 59309, ICONS_BEND, 7.5f, 7.5f, 5.5f, -45.0f, 225.0f, ICONS_PATH, 3, 1.5f, 2.9f, 4.3f, 2.9f, 4.3f, 5.7f,
	ICONS_GLYPH, 59200, ICONS_PATH, 3, 1.5f, 5.5f, 1.5f, 1.5f, 5.5f, 1.5f, ICONS_PATH, 3, 9.5f, 1.5f, 13.5f, 1.5f, 13.5f, 5.5f, ICONS_PATH, 3, 13.5f, 9.5f, 13.5f, 13.5f, 9.5f, 13.5f, ICONS_PATH, 3, 5.5f, 13.5f, 1.5f, 13.5f, 1.5f, 9.5f,
	ICONS_GLYPH, 59564, ICONS_FRAME, 1.5f, 4.5f, 9.0f, 6.0f, 1.0f, ICONS_LINE, 12.5f, 2.5f, 12.5f, 12.5f, ICONS_LINE, 11.0f, 2.5f, 14.0f, 2.5f, ICONS_LINE, 11.0f, 12.5f, 14.0f, 12.5f,
	ICONS_GLYPH, 59144, ICONS_BEND, 7.5f, 8.0f, 6.0f, 8.3f, 261.7f, ICONS_BEND, 11.0f, 4.5f, 5.0f, 60.8f, 209.2f,
	ICONS_END
};

bool fonts::icons_font_bytes ( stock::list < uint8_t >& out ) {

	font_builder made;
	icons_pen pen;
	int32_t at = 0;

	made.family = stock::text ( "Lathe Icons" );
	made.style = stock::text ( "Regular" );
	made.units_per_em = ICONS_UNITS;
	made.ascender = ICONS_UNITS;
	made.descender = 0;
	made.line_gap = 0;
	pen.font = &made;
	pen.glyph = builder_add_glyph ( made, ICONS_UNITS );

	while ( icons_program [ at ] != ICONS_END ) {

		int32_t op = static_cast < int32_t > ( icons_program [ at ] );
		int32_t used = icons_size ( op, icons_program + at + 1 );

		if ( used < 0 )
			return false;

		if ( op == ICONS_GLYPH ) {

			pen.glyph = builder_add_glyph ( made, ICONS_UNITS );
			builder_map ( made, static_cast < uint32_t > ( icons_program [ at + 1 ] ), static_cast < uint32_t > ( pen.glyph ) );

		} else {

			icons_step ( pen, op, icons_program + at + 1 );

		}

		at += 1 + used;

	}

	return builder_write ( made, out );

}

bool fonts::icons_font_open ( stock::list < uint8_t >& bytes, face& out ) {

	bytes.clear ( );

	return icons_font_bytes ( bytes ) && face_open ( view { bytes.data ( ), bytes.count ( ) }, 0, out );

}

void fonts::icons_codes ( stock::list < uint32_t >& out ) {

	int32_t at = 0;

	out.clear ( );

	while ( icons_program [ at ] != ICONS_END ) {

		int32_t op = static_cast < int32_t > ( icons_program [ at ] );
		int32_t used = icons_size ( op, icons_program + at + 1 );

		if ( used < 0 )
			return;

		if ( op == ICONS_GLYPH )
			out.push ( static_cast < uint32_t > ( icons_program [ at + 1 ] ) );

		at += 1 + used;

	}

}

int32_t fonts::icons_size ( int32_t op, const float* given ) {

	if ( op == ICONS_GLYPH )
		return 1;

	if ( op == ICONS_LINE )
		return 4;

	if ( op == ICONS_PATH || op == ICONS_LOOP )
		return 1 + static_cast < int32_t > ( given [ 0 ] ) * 2;

	if ( op == ICONS_RING || op == ICONS_DISC )
		return 3;

	if ( op == ICONS_FRAME || op == ICONS_BEND || op == ICONS_RAYS )
		return 5;

	if ( op == ICONS_GEAR )
		return 7;

	return -1;

}

void fonts::icons_step ( icons_pen& pen, int32_t op, const float* given ) {

	if ( op == ICONS_LINE ) {

		icons_capsule ( pen, given [ 0 ], given [ 1 ], given [ 2 ], given [ 3 ] );

		return;

	}

	if ( op == ICONS_PATH || op == ICONS_LOOP ) {

		int32_t count = static_cast < int32_t > ( given [ 0 ] );

		for ( int32_t i = 0; i + 1 < count; i++ )
			icons_capsule ( pen, given [ 1 + i * 2 ], given [ 2 + i * 2 ], given [ 3 + i * 2 ], given [ 4 + i * 2 ] );

		if ( op == ICONS_LOOP && count > 2 )
			icons_capsule ( pen, given [ count * 2 - 1 ], given [ count * 2 ], given [ 1 ], given [ 2 ] );

		return;

	}

	if ( op == ICONS_RING ) {

		icons_circle ( pen, given [ 0 ], given [ 1 ], given [ 2 ] + ICONS_HALF, false );
		icons_circle ( pen, given [ 0 ], given [ 1 ], given [ 2 ] - ICONS_HALF, true );

		return;

	}

	if ( op == ICONS_DISC ) {

		icons_circle ( pen, given [ 0 ], given [ 1 ], given [ 2 ], false );

		return;

	}

	if ( op == ICONS_FRAME ) {

		double radius = given [ 4 ];

		icons_rounded ( pen, given [ 0 ] - ICONS_HALF, given [ 1 ] - ICONS_HALF, given [ 2 ] + ICONS_HALF * 2.0, given [ 3 ] + ICONS_HALF * 2.0, radius + ICONS_HALF, false );
		icons_rounded ( pen, given [ 0 ] + ICONS_HALF, given [ 1 ] + ICONS_HALF, given [ 2 ] - ICONS_HALF * 2.0, given [ 3 ] - ICONS_HALF * 2.0, stock::max ( radius - ICONS_HALF, 0.0 ), true );

		return;

	}

	if ( op == ICONS_BEND ) {

		icons_bend ( pen, given [ 0 ], given [ 1 ], given [ 2 ], given [ 3 ] * stock::pi / 180.0, given [ 4 ] * stock::pi / 180.0 );

		return;

	}

	if ( op == ICONS_RAYS ) {

		int32_t count = static_cast < int32_t > ( given [ 4 ] );

		for ( int32_t i = 0; i < count; i++ ) {

			double angle = stock::pi * 2.0 * static_cast < double > ( i ) / static_cast < double > ( count );
			double across = stock::cos ( angle );
			double down = stock::sin ( angle );

			icons_capsule ( pen, given [ 0 ] + across * given [ 2 ], given [ 1 ] + down * given [ 2 ], given [ 0 ] + across * given [ 3 ], given [ 1 ] + down * given [ 3 ] );

		}

		return;

	}

	if ( op == ICONS_GEAR ) {

		int32_t teeth = static_cast < int32_t > ( given [ 4 ] );
		stock::list < double > corners;

		for ( int32_t k = 0; k < teeth; k++ ) {

			double middle = stock::pi * 2.0 * static_cast < double > ( k ) / static_cast < double > ( teeth );
			const double offsets [ 4 ] = { -given [ 6 ], -given [ 5 ], given [ 5 ], given [ 6 ] };
			const double radii [ 4 ] = { given [ 2 ], given [ 3 ], given [ 3 ], given [ 2 ] };

			for ( int32_t i = 0; i < 4; i++ ) {

				corners.push ( given [ 0 ] + stock::cos ( middle + offsets [ i ] ) * radii [ i ] );
				corners.push ( given [ 1 ] + stock::sin ( middle + offsets [ i ] ) * radii [ i ] );

			}

		}

		int32_t count = corners.count ( ) / 2;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t next = ( i + 1 ) % count;

			icons_capsule ( pen, corners [ i * 2 ], corners [ i * 2 + 1 ], corners [ next * 2 ], corners [ next * 2 + 1 ] );

		}

	}

}

fonts::builder_point fonts::icons_point ( double x, double y, bool on ) {

	double scale = static_cast < double > ( ICONS_UNITS ) / ICONS_GRID;
	builder_point made;

	made.x = static_cast < int32_t > ( stock::round ( x * scale ) );
	made.y = static_cast < int32_t > ( stock::round ( ( ICONS_GRID - y ) * scale ) );
	made.on = on;

	return made;

}

void fonts::icons_arc_points ( stock::list < builder_point >& out, double x, double y, double radius, double from, double to ) {

	double sweep = to - from;
	int32_t steps = stock::max ( 1, static_cast < int32_t > ( stock::ceil ( stock::abs ( sweep ) / ICONS_ROUND_STEP - 0.001 ) ) );
	double step = sweep / static_cast < double > ( steps );
	double reach = radius / stock::cos ( step * 0.5 );

	for ( int32_t i = 0; i < steps; i++ ) {

		double middle = from + step * ( static_cast < double > ( i ) + 0.5 );
		double end = from + step * static_cast < double > ( i + 1 );

		out.push ( icons_point ( x + stock::cos ( middle ) * reach, y + stock::sin ( middle ) * reach, false ) );
		out.push ( icons_point ( x + stock::cos ( end ) * radius, y + stock::sin ( end ) * radius, true ) );

	}

}

void fonts::icons_close ( icons_pen& pen, bool hole ) {

	stock::list < builder_point > kept;

	for ( const builder_point& one : pen.points )
		if ( kept.empty ( ) || one.x != kept.back ( ).x || one.y != kept.back ( ).y || one.on != kept.back ( ).on )
			kept.push ( one );

	while ( kept.count ( ) > 1 && kept.back ( ).x == kept [ 0 ].x && kept.back ( ).y == kept [ 0 ].y && kept.back ( ).on == kept [ 0 ].on )
		kept.pop ( );

	pen.points.clear ( );

	int32_t count = kept.count ( );

	if ( count < 3 )
		return;

	int64_t area = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const builder_point& a = kept [ i ];
		const builder_point& b = kept [ ( i + 1 ) % count ];

		area += static_cast < int64_t > ( a.x ) * b.y - static_cast < int64_t > ( b.x ) * a.y;

	}

	if ( ( area > 0 ) != hole )
		for ( int32_t i = 0; i < count / 2; i++ )
			stock::swap ( kept [ i ], kept [ count - 1 - i ] );

	int32_t first = 0;

	while ( first < count && !kept [ first ].on )
		first++;

	if ( first == count )
		first = 0;

	for ( int32_t i = 0; i < count; i++ )
		pen.points.push ( kept [ ( first + i ) % count ] );

	builder_contour ( pen.font->glyphs [ pen.glyph ], pen.points.data ( ), pen.points.count ( ) );
	pen.points.clear ( );

}

void fonts::icons_capsule ( icons_pen& pen, double ax, double ay, double bx, double by ) {

	double dx = bx - ax;
	double dy = by - ay;

	if ( dx * dx + dy * dy < 0.000001 ) {

		icons_circle ( pen, ax, ay, ICONS_HALF, false );

		return;

	}

	double side = stock::atan2 ( dy, dx ) + stock::half_pi;
	double nx = stock::cos ( side ) * ICONS_HALF;
	double ny = stock::sin ( side ) * ICONS_HALF;

	pen.points.clear ( );
	pen.points.push ( icons_point ( ax + nx, ay + ny, true ) );
	pen.points.push ( icons_point ( bx + nx, by + ny, true ) );
	icons_arc_points ( pen.points, bx, by, ICONS_HALF, side, side - stock::pi );
	pen.points.push ( icons_point ( ax - nx, ay - ny, true ) );
	icons_arc_points ( pen.points, ax, ay, ICONS_HALF, side - stock::pi, side - stock::pi * 2.0 );
	icons_close ( pen, false );

}

void fonts::icons_circle ( icons_pen& pen, double x, double y, double radius, bool hole ) {

	if ( radius <= 0.0 )
		return;

	pen.points.clear ( );
	pen.points.push ( icons_point ( x + radius, y, true ) );
	icons_arc_points ( pen.points, x, y, radius, 0.0, stock::pi * 2.0 );
	icons_close ( pen, hole );

}

void fonts::icons_rounded ( icons_pen& pen, double x, double y, double width, double height, double radius, bool hole ) {

	if ( width <= 0.0 || height <= 0.0 )
		return;

	double corner = stock::min ( radius, stock::min ( width, height ) * 0.5 );

	pen.points.clear ( );

	if ( corner <= 0.0 ) {

		pen.points.push ( icons_point ( x, y, true ) );
		pen.points.push ( icons_point ( x + width, y, true ) );
		pen.points.push ( icons_point ( x + width, y + height, true ) );
		pen.points.push ( icons_point ( x, y + height, true ) );
		icons_close ( pen, hole );

		return;

	}

	pen.points.push ( icons_point ( x + corner, y, true ) );
	pen.points.push ( icons_point ( x + width - corner, y, true ) );
	icons_arc_points ( pen.points, x + width - corner, y + corner, corner, -stock::half_pi, 0.0 );
	pen.points.push ( icons_point ( x + width, y + height - corner, true ) );
	icons_arc_points ( pen.points, x + width - corner, y + height - corner, corner, 0.0, stock::half_pi );
	pen.points.push ( icons_point ( x + corner, y + height, true ) );
	icons_arc_points ( pen.points, x + corner, y + height - corner, corner, stock::half_pi, stock::pi );
	pen.points.push ( icons_point ( x, y + corner, true ) );
	icons_arc_points ( pen.points, x + corner, y + corner, corner, stock::pi, stock::pi + stock::half_pi );
	icons_close ( pen, hole );

}

void fonts::icons_bend ( icons_pen& pen, double x, double y, double radius, double from, double to ) {

	double turn = to >= from ? stock::pi : -stock::pi;
	double outer = radius + ICONS_HALF;
	double inner = radius - ICONS_HALF;

	pen.points.clear ( );
	pen.points.push ( icons_point ( x + stock::cos ( from ) * outer, y + stock::sin ( from ) * outer, true ) );
	icons_arc_points ( pen.points, x, y, outer, from, to );
	icons_arc_points ( pen.points, x + stock::cos ( to ) * radius, y + stock::sin ( to ) * radius, ICONS_HALF, to, to + turn );
	icons_arc_points ( pen.points, x, y, inner, to, from );
	icons_arc_points ( pen.points, x + stock::cos ( from ) * radius, y + stock::sin ( from ) * radius, ICONS_HALF, from + turn, from + turn * 2.0 );
	icons_close ( pen, false );

}