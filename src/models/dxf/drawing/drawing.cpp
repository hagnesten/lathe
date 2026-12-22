#include "models/dxf/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool models::dxf_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return dxf_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool models::dxf_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	dxf_drawing in;
	dxf_place place;
	stock::list < int32_t > parts;

	out = model ( );

	if ( !dxf_tags_read ( bytes, size, in.from, why ) )
		return false;

	int32_t count = in.from.tags.count ( );

	for ( int32_t round = 0; round < 2; round++ ) {

		for ( int32_t at = 0; at + 1 < count; at++ ) {

			if ( !dxf_is ( in.from, at, 0, "SECTION" ) || in.from.tags [ at + 1 ].code != 2 )
				continue;

			int32_t end = at + 2;

			while ( end < count && !dxf_is ( in.from, end, 0, "ENDSEC" ) )
				end++;

			if ( round == 0 && dxf_is ( in.from, at + 1, 2, "HEADER" ) )
				dxf_header ( in, at + 2, end );
			else if ( round == 0 && dxf_is ( in.from, at + 1, 2, "TABLES" ) )
				dxf_layers ( in, at + 2, end );
			else if ( round == 0 && dxf_is ( in.from, at + 1, 2, "BLOCKS" ) )
				dxf_blocks ( in, at + 2, end );
			else if ( round == 1 && dxf_is ( in.from, at + 1, 2, "ENTITIES" ) && !dxf_entities ( in, place, at + 2, end ) ) {

				why = stock::text ( "the drawing has more faces than Lathe takes" );

				return false;

			}

			at = end;

		}

	}

	if ( in.faces.empty ( ) ) {

		why = stock::text ( in.solids ? "the drawing holds only solids, in a form its maker keeps closed; export them as meshes" : "the drawing has no faces, only lines or words" );

		return false;

	}

	if ( dxf_build ( in, out, why ) )
		return gather_finish ( out, why );

	out = model ( );

	return false;

}

models::dxf_point models::dxf_add ( const dxf_point& a, const dxf_point& b, double by ) {

	return dxf_point { a.x + b.x * by, a.y + b.y * by, a.z + b.z * by };

}

models::dxf_point models::dxf_cross ( const dxf_point& a, const dxf_point& b ) {

	return dxf_point { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };

}

models::dxf_point models::dxf_unit ( const dxf_point& a ) {

	double length = stock::sqrt ( a.x * a.x + a.y * a.y + a.z * a.z );

	return length > 0.0 ? dxf_point { a.x / length, a.y / length, a.z / length } : dxf_point { 0.0, 0.0, 1.0 };

}

models::dxf_point models::dxf_placed ( const dxf_frame& frame, const dxf_point& point ) {

	return dxf_add ( dxf_add ( dxf_add ( frame.origin, frame.along, point.x ), frame.across, point.y ), frame.up, point.z );

}

models::dxf_frame models::dxf_inside ( const dxf_frame& outer, const dxf_frame& inner ) {

	dxf_frame made;

	made.origin = dxf_placed ( outer, inner.origin );
	made.along = dxf_add ( dxf_placed ( outer, inner.along ), outer.origin, -1.0 );
	made.across = dxf_add ( dxf_placed ( outer, inner.across ), outer.origin, -1.0 );
	made.up = dxf_add ( dxf_placed ( outer, inner.up ), outer.origin, -1.0 );

	return made;

}

models::dxf_frame models::dxf_facing ( const dxf_point& up ) {

	dxf_frame made;
	bool steep = false;

	made.up = dxf_unit ( up );
	steep = stock::abs ( made.up.x ) < 1.0 / 64.0 && stock::abs ( made.up.y ) < 1.0 / 64.0;
	made.along = dxf_unit ( dxf_cross ( steep ? dxf_point { 0.0, 1.0, 0.0 } : dxf_point { 0.0, 0.0, 1.0 }, made.up ) );
	made.across = dxf_unit ( dxf_cross ( made.up, made.along ) );

	return made;

}

void models::dxf_color ( int32_t color, float* out ) {

	const uint8_t plain [ 16 ] [ 3 ] = { { 255, 255, 255 }, { 255, 0, 0 }, { 255, 255, 0 }, { 0, 255, 0 }, { 0, 255, 255 }, { 0, 0, 255 }, { 255, 0, 255 }, { 255, 255, 255 }, { 128, 128, 128 }, { 192, 192, 192 }, { 51, 51, 51 }, { 91, 91, 91 }, { 132, 132, 132 }, { 173, 173, 173 }, { 214, 214, 214 }, { 255, 255, 255 } };
	const float levels [ 5 ] = { 1.0f, 0.648f, 0.5f, 0.3f, 0.15f };

	if ( color >= DXF_TRUE_COLOR ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = static_cast < float > ( ( color >> ( 16 - k * 8 ) ) & 255 ) / 255.0f;

		return;

	}

	if ( color < 10 || color >= 250 ) {

		const uint8_t* from = plain [ color >= 250 && color < 256 ? color - 240 : color >= 0 && color < 10 ? color : 7 ];

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = static_cast < float > ( from [ k ] ) / 255.0f;

		return;

	}

	float turn = static_cast < float > ( color / 10 - 1 ) / 4.0f;
	float level = levels [ color % 10 / 2 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float away = stock::abs ( turn - static_cast < float > ( k * 2 ) );
		float part = stock::clamp ( 2.0f - stock::min ( away, 6.0f - away ), 0.0f, 1.0f );

		out [ k ] = level * ( color & 1 ? 0.5f + part * 0.5f : part );

	}

}

double models::dxf_unit_of ( int32_t code ) {

	const double units [ 21 ] = { 1.0, 0.0254, 0.3048, 1609.344, 0.001, 0.01, 1.0, 1000.0, 0.0000000254, 0.0000254, 0.9144, 1.0e-10, 1.0e-9, 1.0e-6, 0.1, 10.0, 100.0, 1.0e9, 149597870700.0, 9.4607304725808e15, 3.0856775814913673e16 };

	return code >= 0 && code <= 20 ? units [ code ] : 1.0;

}

int32_t models::dxf_next ( const dxf_drawing& in, int32_t at ) {

	at++;

	while ( at < in.from.tags.count ( ) && in.from.tags [ at ].code != 0 )
		at++;

	return at;

}

void models::dxf_header ( dxf_drawing& in, int32_t at, int32_t end ) {

	for ( ; at + 1 < end; at++ )
		if ( dxf_is ( in.from, at, 9, "$INSUNITS" ) && in.from.tags [ at + 1 ].code == 70 )
			in.unit = dxf_unit_of ( dxf_whole ( in.from, at + 1 ) );

}

void models::dxf_layers ( dxf_drawing& in, int32_t at, int32_t end ) {

	for ( ; at < end; at = dxf_next ( in, at ) ) {

		dxf_layer made;
		int32_t stop = stock::min ( dxf_next ( in, at ), end );

		if ( !dxf_is ( in.from, at, 0, "LAYER" ) )
			continue;

		for ( int32_t i = at + 1; i < stop; i++ ) {

			int32_t code = in.from.tags [ i ].code;

			if ( code == 2 ) {

				made.name = dxf_words ( in.from, i );

			} else if ( code == 62 ) {

				int32_t color = dxf_whole ( in.from, i );

				made.hidden = made.hidden || color < 0;
				made.color = color < 0 && color > -256 ? -color : color;

			} else if ( code == 70 ) {

				made.hidden = made.hidden || ( dxf_whole ( in.from, i ) & 1 ) != 0;

			} else if ( code == 420 ) {

				made.color = ( dxf_whole ( in.from, i ) & 0xFFFFFF ) | DXF_TRUE_COLOR;

			}

		}

		if ( dxf_layer_find ( in, made.name ) < 0 && in.layers.count ( ) < GATHER_LOOKS_MOST )
			in.layers.push ( made );

	}

}

void models::dxf_blocks ( dxf_drawing& in, int32_t at, int32_t end ) {

	while ( at < end ) {

		int32_t next = dxf_next ( in, at );

		if ( !dxf_is ( in.from, at, 0, "BLOCK" ) ) {

			at = next;

			continue;

		}

		dxf_entity head;
		dxf_block made;

		dxf_entity_read ( in, at, head );
		made.base = head.points [ 0 ];
		made.first = next;

		for ( int32_t i = at + 1; i < next && made.name.empty ( ); i++ )
			if ( in.from.tags [ i ].code == 2 )
				made.name = dxf_words ( in.from, i );

		while ( next < end && !dxf_is ( in.from, next, 0, "ENDBLK" ) )
			next = dxf_next ( in, next );

		made.end = stock::min ( next, end );
		in.blocks.push ( made );
		at = next;

	}

}

int32_t models::dxf_layer_find ( const dxf_drawing& in, const stock::text& name ) {

	for ( int32_t i = 0; i < in.layers.count ( ); i++ )
		if ( stock::equal_folded ( in.layers [ i ].name.get ( ), name.get ( ) ) )
			return i;

	return -1;

}

void models::dxf_entity_read ( const dxf_drawing& in, int32_t at, dxf_entity& out ) {

	out.first = at;
	out.end = dxf_next ( in, at );

	for ( int32_t i = at + 1; i < out.end; i++ ) {

		int32_t code = in.from.tags [ i ].code;

		if ( code == 8 )
			out.layer = dxf_words ( in.from, i );
		else if ( code == 62 && out.color < DXF_TRUE_COLOR )
			out.color = stock::clamp ( dxf_whole ( in.from, i ), 0, DXF_BY_LAYER );
		else if ( code == 420 )
			out.color = ( dxf_whole ( in.from, i ) & 0xFFFFFF ) | DXF_TRUE_COLOR;
		else if ( code == 39 )
			out.thick = dxf_real ( in.from, i );
		else if ( code == 50 )
			out.turn = dxf_real ( in.from, i );
		else if ( code == 51 )
			out.turn_end = dxf_real ( in.from, i );
		else if ( code >= 40 && code <= 45 )
			out.sizes [ code - 40 ] = dxf_real ( in.from, i );
		else if ( code >= 70 && code <= 74 )
			out.numbers [ code - 70 ] = dxf_whole ( in.from, i );
		else if ( code >= 10 && code <= 13 )
			out.points [ code - 10 ].x = dxf_real ( in.from, i );
		else if ( code >= 20 && code <= 23 )
			out.points [ code - 20 ].y = dxf_real ( in.from, i );
		else if ( code >= 30 && code <= 33 )
			out.points [ code - 30 ].z = dxf_real ( in.from, i );
		else if ( code == 210 )
			out.facing.x = dxf_real ( in.from, i );
		else if ( code == 220 )
			out.facing.y = dxf_real ( in.from, i );
		else if ( code == 230 )
			out.facing.z = dxf_real ( in.from, i );

	}

}

bool models::dxf_look ( dxf_drawing& in, const dxf_place& place, dxf_entity& one ) {

	if ( place.depth > 0 && ( one.layer.empty ( ) || one.layer == "0" ) )
		one.layer = place.layer;

	if ( in.last_color != one.color || in.last_block_color != place.color || !( in.last_layer == one.layer ) ) {

		in.last_look = dxf_look_make ( in, place, one, in.last_shown );
		in.last_layer = one.layer;
		in.last_color = one.color;
		in.last_block_color = place.color;

	}

	one.look = in.last_look;
	one.shade = in.last_shade;

	return in.last_shown;

}

int32_t models::dxf_look_make ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, bool& shown ) {

	int32_t layer = dxf_layer_find ( in, one.layer );
	bool own = one.color != DXF_BY_LAYER;
	int32_t color = one.color == DXF_BY_BLOCK ? place.color : own ? one.color : layer >= 0 ? in.layers [ layer ].color : 7;

	in.last_shade = color;
	shown = layer < 0 || !in.layers [ layer ].hidden;

	if ( !shown )
		return 0;

	stock::text name = one.layer.empty ( ) ? stock::text ( "0" ) : one.layer;

	if ( own && color >= DXF_TRUE_COLOR )
		name = stock::writer ( ).add ( "Color " ).hex ( static_cast < uint64_t > ( color - DXF_TRUE_COLOR ), 6 ).take ( );
	else if ( own )
		name = stock::writer ( ).add ( "Color " ).number ( color ).take ( );

	int32_t look = gather_look ( in.shape, name );

	dxf_color ( color, in.shape.looks [ look ].color );

	return look;

}

bool models::dxf_face_add ( dxf_drawing& in, const dxf_place& place, int32_t look, const dxf_point* points, int32_t count ) {

	dxf_face made;

	made.first = in.corners.count ( );
	made.look = look;

	for ( int32_t i = 0; i < count; i++ ) {

		const dxf_point& before = points [ i > 0 ? i - 1 : count - 1 ];

		if ( points [ i ].x == before.x && points [ i ].y == before.y && points [ i ].z == before.z )
			continue;

		in.corners.push ( dxf_placed ( place.frame, points [ i ] ) );
		made.count++;

	}

	if ( made.count >= 3 )
		in.faces.push ( made );
	else
		in.corners.cut ( made.first );

	return in.corners.count ( ) <= DXF_CORNERS_MOST;

}

bool models::dxf_entities ( dxf_drawing& in, const dxf_place& place, int32_t at, int32_t end ) {

	while ( at < end ) {

		int32_t next = dxf_next ( in, at );
		dxf_entity one;

		in.work += next - at;

		if ( in.work > DXF_WORK_MOST )
			return false;

		if ( in.from.tags [ at ].code != 0 ) {

			at = next;

			continue;

		}

		dxf_entity_read ( in, at, one );

		bool line = dxf_is ( in.from, at, 0, "POLYLINE" );

		in.solids = in.solids || dxf_is ( in.from, at, 0, "3DSOLID" ) || dxf_is ( in.from, at, 0, "BODY" ) || dxf_is ( in.from, at, 0, "REGION" ) || dxf_is ( in.from, at, 0, "SURFACE" );

		if ( !dxf_look ( in, place, one ) && !line ) {

			at = next;

			continue;

		}

		bool fine = true;

		if ( dxf_is ( in.from, at, 0, "3DFACE" ) )
			fine = dxf_face_add ( in, place, one.look, one.points, 4 );
		else if ( dxf_is ( in.from, at, 0, "SOLID" ) || dxf_is ( in.from, at, 0, "TRACE" ) )
			fine = dxf_solid ( in, place, one );
		else if ( dxf_is ( in.from, at, 0, "INSERT" ) )
			fine = dxf_insert ( in, place, one );
		else if ( dxf_is ( in.from, at, 0, "MESH" ) )
			fine = dxf_mesh ( in, place, one );
		else if ( dxf_is ( in.from, at, 0, "LWPOLYLINE" ) )
			fine = dxf_light_line ( in, place, one );
		else if ( dxf_is ( in.from, at, 0, "CIRCLE" ) || dxf_is ( in.from, at, 0, "ARC" ) )
			fine = dxf_round ( in, place, one, dxf_is ( in.from, at, 0, "CIRCLE" ) );
		else if ( line )
			fine = dxf_polyline ( in, place, one, next, end );
		else if ( dxf_is ( in.from, at, 0, "LINE" ) && one.thick != 0.0 ) {

			dxf_point rise = dxf_unit ( one.facing );
			dxf_point sides [ 4 ] = { one.points [ 0 ], one.points [ 1 ], dxf_add ( one.points [ 1 ], rise, one.thick ), dxf_add ( one.points [ 0 ], rise, one.thick ) };

			fine = dxf_face_add ( in, place, one.look, sides, 4 );

		}

		if ( !fine )
			return false;

		at = next;

	}

	return true;

}

bool models::dxf_insert ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one ) {

	stock::text name;
	int32_t block = -1;
	int32_t columns = stock::clamp ( one.numbers [ 0 ], 1, 32767 );
	int32_t rows = stock::clamp ( one.numbers [ 1 ], 1, 32767 );
	double sine = 0.0;
	double cosine = 1.0;

	for ( int32_t i = one.first + 1; i < one.end; i++ )
		if ( in.from.tags [ i ].code == 2 )
			name = dxf_words ( in.from, i );

	for ( int32_t i = 0; i < in.blocks.count ( ) && block < 0; i++ )
		if ( stock::equal_folded ( in.blocks [ i ].name.get ( ), name.get ( ) ) )
			block = i;

	if ( block < 0 || place.depth >= DXF_DEPTH_MOST )
		return true;

	stock::sin_cos ( one.turn * stock::radians_per_degree, sine, cosine );

	dxf_frame facing = dxf_facing ( one.facing );
	dxf_frame turned;

	turned.along = { cosine, sine, 0.0 };
	turned.across = { -sine, cosine, 0.0 };
	turned.origin = one.points [ 0 ];
	turned = dxf_inside ( facing, turned );

	for ( int32_t i = 0; i < columns * static_cast < int64_t > ( rows ); i++ ) {

		dxf_place inner;
		dxf_frame sized;
		dxf_point base = in.blocks [ block ].base;

		if ( ++in.copies > DXF_COPIES_MOST )
			return false;

		sized.along = { one.sizes [ 1 ], 0.0, 0.0 };
		sized.across = { 0.0, one.sizes [ 2 ], 0.0 };
		sized.up = { 0.0, 0.0, one.sizes [ 3 ] };
		sized.origin = { i % columns * one.sizes [ 4 ] - base.x * one.sizes [ 1 ], i / columns * one.sizes [ 5 ] - base.y * one.sizes [ 2 ], -base.z * one.sizes [ 3 ] };
		inner.frame = dxf_inside ( place.frame, dxf_inside ( turned, sized ) );
		inner.layer = one.layer;
		inner.color = one.shade;
		inner.depth = place.depth + 1;

		if ( !dxf_entities ( in, inner, in.blocks [ block ].first, in.blocks [ block ].end ) )
			return false;

	}

	return true;

}

bool models::dxf_solid ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one ) {

	dxf_place turned = place;
	dxf_point low [ 4 ] = { one.points [ 0 ], one.points [ 1 ], one.points [ 3 ], one.points [ 2 ] };
	dxf_point high [ 4 ];

	turned.frame = dxf_inside ( place.frame, dxf_facing ( one.facing ) );

	if ( one.thick == 0.0 )
		return dxf_face_add ( in, turned, one.look, low, 4 );

	for ( int32_t i = 0; i < 4; i++ )
		high [ i ] = dxf_add ( low [ i ], { 0.0, 0.0, 1.0 }, one.thick );

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t next = ( i + 1 ) % 4;
		dxf_point side [ 4 ] = { low [ i ], low [ next ], high [ next ], high [ i ] };

		if ( !dxf_face_add ( in, turned, one.look, side, 4 ) )
			return false;

	}

	dxf_point under [ 4 ] = { low [ 3 ], low [ 2 ], low [ 1 ], low [ 0 ] };

	return dxf_face_add ( in, turned, one.look, under, 4 ) && dxf_face_add ( in, turned, one.look, high, 4 );

}

bool models::dxf_wall ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, const stock::list < dxf_point >& line, bool closed ) {

	dxf_place turned = place;

	turned.frame = dxf_inside ( place.frame, dxf_facing ( one.facing ) );

	for ( int32_t i = 0; i < line.count ( ) - ( closed ? 0 : 1 ) && one.thick != 0.0; i++ ) {

		const dxf_point& here = line [ i ];
		const dxf_point& next = line [ ( i + 1 ) % line.count ( ) ];
		dxf_point side [ 4 ] = { here, next, dxf_add ( next, { 0.0, 0.0, 1.0 }, one.thick ), dxf_add ( here, { 0.0, 0.0, 1.0 }, one.thick ) };

		if ( !dxf_face_add ( in, turned, one.look, side, 4 ) )
			return false;

	}

	return true;

}

void models::dxf_bend ( stock::list < dxf_point >& line, const dxf_point& to, double bulge ) {

	if ( line.empty ( ) || bulge == 0.0 || stock::abs ( bulge ) > 1.0e6 ) {

		line.push ( to );

		return;

	}

	dxf_point from = line.back ( );
	double angle = 4.0 * stock::atan2 ( bulge, 1.0 );
	double lift = ( 1.0 - bulge * bulge ) / ( 4.0 * bulge );
	dxf_point middle = { ( from.x + to.x ) * 0.5 - ( to.y - from.y ) * lift, ( from.y + to.y ) * 0.5 + ( to.x - from.x ) * lift, from.z };
	int32_t steps = static_cast < int32_t > ( stock::ceil ( stock::abs ( angle ) / DXF_ARC_STEP ) );

	for ( int32_t i = 1; i < steps; i++ ) {

		double sine = 0.0;
		double cosine = 1.0;

		stock::sin_cos ( angle * i / steps, sine, cosine );
		line.push ( { middle.x + ( from.x - middle.x ) * cosine - ( from.y - middle.y ) * sine, middle.y + ( from.x - middle.x ) * sine + ( from.y - middle.y ) * cosine, from.z } );

	}

	line.push ( to );

}

bool models::dxf_round ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, bool whole ) {

	stock::list < dxf_point > line;
	double start = whole ? 0.0 : one.turn * stock::radians_per_degree;
	double sweep = whole ? 360.0 : one.turn_end - one.turn;

	if ( one.thick == 0.0 || !( one.sizes [ 0 ] > 0.0 ) )
		return true;

	sweep -= whole ? 0.0 : stock::floor ( sweep / 360.0 ) * 360.0;
	sweep = ( sweep > 0.0 ? sweep : 360.0 ) * stock::radians_per_degree;

	int32_t steps = stock::max ( static_cast < int32_t > ( stock::ceil ( sweep / DXF_ARC_STEP ) ), 1 );

	for ( int32_t i = 0; i < steps + ( whole ? 0 : 1 ); i++ ) {

		double sine = 0.0;
		double cosine = 1.0;

		stock::sin_cos ( start + sweep * i / steps, sine, cosine );
		line.push ( { one.points [ 0 ].x + cosine * one.sizes [ 0 ], one.points [ 0 ].y + sine * one.sizes [ 0 ], one.points [ 0 ].z } );

	}

	if ( !dxf_wall ( in, place, one, line, whole ) || !whole )
		return in.corners.count ( ) <= DXF_CORNERS_MOST;

	stock::list < dxf_point > top;
	stock::list < dxf_point > under;
	dxf_place turned = place;

	turned.frame = dxf_inside ( place.frame, dxf_facing ( one.facing ) );

	for ( int32_t i = 0; i < line.count ( ); i++ ) {

		top.push ( dxf_add ( line [ i ], { 0.0, 0.0, 1.0 }, one.thick ) );
		under.push ( line [ line.count ( ) - 1 - i ] );

	}

	return dxf_face_add ( in, turned, one.look, top.data ( ), top.count ( ) ) && dxf_face_add ( in, turned, one.look, under.data ( ), under.count ( ) );

}

bool models::dxf_light_line ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one ) {

	stock::list < dxf_point > points;
	stock::list < double > bulges;
	stock::list < dxf_point > line;
	bool closed = ( one.numbers [ 0 ] & 1 ) != 0;
	double height = 0.0;

	for ( int32_t i = one.first + 1; i < one.end; i++ ) {

		int32_t code = in.from.tags [ i ].code;

		if ( code == 38 )
			height = dxf_real ( in.from, i );

		if ( code == 10 ) {

			points.push ( { dxf_real ( in.from, i ), 0.0, 0.0 } );
			bulges.push ( 0.0 );

		}

		if ( code == 20 && !points.empty ( ) )
			points.back ( ).y = dxf_real ( in.from, i );

		if ( code == 42 && !points.empty ( ) )
			bulges.back ( ) = dxf_real ( in.from, i );

	}

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		points [ i ].z = height;
		dxf_bend ( line, points [ i ], i > 0 ? bulges [ i - 1 ] : 0.0 );

	}

	if ( closed && !points.empty ( ) && bulges.back ( ) != 0.0 ) {

		dxf_bend ( line, points [ 0 ], bulges.back ( ) );
		closed = false;

	}

	return dxf_wall ( in, place, one, line, closed );

}

bool models::dxf_polyline ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, int32_t& next, int32_t end ) {

	stock::list < dxf_point > points;
	stock::list < double > bulges;
	stock::list < dxf_entity > faces;
	int32_t flags = one.numbers [ 0 ];
	int32_t layer = dxf_layer_find ( in, one.layer );
	bool fitted = ( flags & DXF_MESH_FITTED ) != 0;

	while ( next < end && dxf_is ( in.from, next, 0, "VERTEX" ) ) {

		dxf_entity corner;

		corner.sizes [ 2 ] = 0.0;
		dxf_entity_read ( in, next, corner );
		in.work += corner.end - corner.first;
		next = corner.end;

		if ( ( flags & DXF_MESH_FACES ) && ( corner.numbers [ 0 ] & 192 ) == 128 ) {

			faces.push ( corner );

			continue;

		}

		if ( fitted && ( corner.numbers [ 0 ] & 16 ) )
			continue;

		points.push ( corner.points [ 0 ] );
		bulges.push ( corner.sizes [ 2 ] );

	}

	if ( next < end && dxf_is ( in.from, next, 0, "SEQEND" ) )
		next = dxf_next ( in, next );

	if ( layer >= 0 && in.layers [ layer ].hidden )
		return true;

	if ( flags & DXF_MESH_GRID )
		return dxf_grid ( in, place, one, points );

	for ( dxf_entity& face : faces ) {

		dxf_point corners [ 4 ];
		int32_t count = 0;

		for ( int32_t k = 1; k < 5; k++ ) {

			int32_t named = face.numbers [ k ] < 0 ? -face.numbers [ k ] : face.numbers [ k ];

			if ( named > 0 && named <= points.count ( ) )
				corners [ count++ ] = points [ named - 1 ];

		}

		if ( face.color == DXF_BY_LAYER && ( face.layer.empty ( ) || face.layer == one.layer ) )
			face.look = one.look;
		else if ( !dxf_look ( in, place, face ) )
			continue;

		if ( !dxf_face_add ( in, place, face.look, corners, count ) )
			return false;

	}

	if ( flags & ( DXF_MESH_FACES | 8 ) )
		return true;

	stock::list < dxf_point > line;
	bool closed = ( flags & 1 ) != 0;

	for ( int32_t i = 0; i < points.count ( ); i++ )
		dxf_bend ( line, points [ i ], i > 0 ? bulges [ i - 1 ] : 0.0 );

	if ( closed && !points.empty ( ) && bulges.back ( ) != 0.0 ) {

		dxf_bend ( line, points [ 0 ], bulges.back ( ) );
		closed = false;

	}

	return dxf_wall ( in, place, one, line, closed );

}

bool models::dxf_grid ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, const stock::list < dxf_point >& points ) {

	bool fitted = ( one.numbers [ 0 ] & DXF_MESH_FITTED ) != 0;
	int32_t along = fitted ? one.numbers [ 3 ] : one.numbers [ 1 ];
	int32_t across = fitted ? one.numbers [ 4 ] : one.numbers [ 2 ];

	if ( along < 2 || across < 2 || static_cast < int64_t > ( along ) * across > points.count ( ) )
		return true;

	int32_t rows = along - ( one.numbers [ 0 ] & DXF_MESH_CLOSED_ALONG ? 0 : 1 );
	int32_t columns = across - ( one.numbers [ 0 ] & DXF_MESH_CLOSED_ACROSS ? 0 : 1 );

	for ( int32_t r = 0; r < rows; r++ ) {

		for ( int32_t c = 0; c < columns; c++ ) {

			int32_t down = ( r + 1 ) % along * across;
			int32_t right = ( c + 1 ) % across;
			dxf_point corners [ 4 ] = { points [ r * across + c ], points [ down + c ], points [ down + right ], points [ r * across + right ] };

			if ( !dxf_face_add ( in, place, one.look, corners, 4 ) )
				return false;

		}

	}

	return true;

}

bool models::dxf_mesh ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one ) {

	stock::list < dxf_point > points;
	stock::list < dxf_point > corners;
	int32_t at = one.first + 1;

	while ( at < one.end && in.from.tags [ at ].code != 92 )
		at++;

	for ( at++; at < one.end && in.from.tags [ at ].code != 93; at++ ) {

		int32_t code = in.from.tags [ at ].code;

		if ( code == 10 )
			points.push ( { dxf_real ( in.from, at ), 0.0, 0.0 } );
		else if ( code == 20 && !points.empty ( ) )
			points.back ( ).y = dxf_real ( in.from, at );
		else if ( code == 30 && !points.empty ( ) )
			points.back ( ).z = dxf_real ( in.from, at );

	}

	at++;

	while ( at < one.end && in.from.tags [ at ].code == 90 ) {

		int32_t count = dxf_whole ( in.from, at++ );

		if ( count < 0 || count > one.end - at )
			return true;

		corners.clear ( );

		for ( int32_t k = 0; k < count; k++, at++ ) {

			int32_t named = in.from.tags [ at ].code == 90 ? dxf_whole ( in.from, at ) : -1;

			if ( named >= 0 && named < points.count ( ) )
				corners.push ( points [ named ] );

		}

		if ( corners.count ( ) == count && count >= 3 && !dxf_face_add ( in, place, one.look, corners.data ( ), count ) )
			return false;

	}

	return true;

}

bool models::dxf_build ( dxf_drawing& in, model& out, stock::text& why ) {

	dxf_point low = in.corners [ 0 ];
	dxf_point high = in.corners [ 0 ];
	dxf_point middle;

	for ( const dxf_point& one : in.corners ) {

		low = { stock::min ( low.x, one.x ), stock::min ( low.y, one.y ), stock::min ( low.z, one.z ) };
		high = { stock::max ( high.x, one.x ), stock::max ( high.y, one.y ), stock::max ( high.z, one.z ) };

	}

	if ( stock::max ( stock::abs ( low.x + high.x ), stock::abs ( low.y + high.y ) ) * 0.5 * in.unit > DXF_FAR_AWAY )
		middle = { stock::floor ( ( low.x + high.x ) * 0.5 ), stock::floor ( ( low.y + high.y ) * 0.5 ), 0.0 };

	for ( const dxf_point& one : in.corners ) {

		in.shape.positions.push ( static_cast < float > ( ( one.x - middle.x ) * in.unit ) );
		in.shape.positions.push ( static_cast < float > ( ( one.z - middle.z ) * in.unit ) );
		in.shape.positions.push ( static_cast < float > ( ( middle.y - one.y ) * in.unit ) );

	}

	for ( const dxf_face& one : in.faces ) {

		in.shape.look = one.look;
		in.shape.face.clear ( );

		for ( int32_t i = 0; i < one.count; i++ ) {

			gathered_corner corner;

			corner.position = one.first + i;
			in.shape.face.push ( corner );

		}

		gather_face ( in.shape );

	}

	return gather_build ( in.shape, stock::text ( ), -1, -1, out, why );

}