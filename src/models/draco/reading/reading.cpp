#include "models/draco/reading/reading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool models::draco_read ( const uint8_t* data, int64_t size, int32_t faces_most, int32_t points_most, draco_mesh& out, stock::text& why ) {

	draco_bytes in;
	int32_t way = 0;

	in.data = data;
	in.end = size;

	if ( !draco_head ( in, way, why ) )
		return false;

	why = stock::text ( "the packed faces are damaged, or more than the file says" );

	if ( way == 0 ? !draco_listed ( in, faces_most, points_most, out.faces ) : !draco_woven ( in, faces_most, out.faces ) )
		return false;

	if ( out.faces.points > points_most )
		return false;

	why = stock::text ( "the packed vertices are damaged" );

	if ( !draco_groups ( in, way == 1, out ) )
		return false;

	for ( draco_group& group : out.groups ) {

		draco_sort ( out, group, way == 1 );

		if ( group.value_at.count ( ) != out.faces.points )
			return false;

	}

	for ( draco_group& group : out.groups )
		if ( !draco_values ( in, out, group ) )
			return false;

	why = stock::text ( );

	return true;

}

bool models::draco_head ( draco_bytes& in, int32_t& way, stock::text& why ) {

	if ( in.left ( ) < DRACO_HEAD || !stock::bytes_equal ( in.data, "DRACO", 5 ) ) {

		why = stock::text ( "it does not start as Draco data does" );

		return false;

	}

	bool version = in.data [ 5 ] == DRACO_MAJOR && in.data [ 6 ] == DRACO_MINOR;
	bool mesh = in.data [ 7 ] == 1;
	uint32_t flags = stock::read_le16 ( in.data + 9 );

	way = in.data [ 8 ];
	in.at = DRACO_HEAD;

	if ( !version ) {

		why = stock::writer ( ).add ( "it is Draco version " ).number ( in.data [ 5 ] ).letter ( '.' ).number ( in.data [ 6 ] ).add ( "; Lathe reads version 2.2, the one glTF takes" ).take ( );

		return false;

	}

	if ( !mesh || way > 1 ) {

		why = stock::text ( "it holds no triangles" );

		return false;

	}

	if ( ( flags & DRACO_METADATA ) == 0 )
		return true;

	int32_t notes = in.count ( in.left ( ) );

	for ( int32_t i = 0; i < notes && !in.broken; i++ ) {

		in.number ( );

		if ( !draco_notes ( in, 0 ) )
			break;

	}

	if ( in.broken || !draco_notes ( in, 0 ) ) {

		why = stock::text ( "its notes are damaged" );

		return false;

	}

	return true;

}

bool models::draco_notes ( draco_bytes& in, int32_t depth ) {

	int32_t count = in.count ( in.left ( ) );

	if ( depth > DRACO_NESTED_MOST )
		in.broken = true;

	for ( int32_t i = 0; i < count && !in.broken; i++ ) {

		in.part ( in.byte ( ) );
		in.part ( in.number ( ) );

	}

	int32_t nested = in.count ( in.left ( ) );

	for ( int32_t i = 0; i < nested && !in.broken; i++ ) {

		in.part ( in.byte ( ) );
		draco_notes ( in, depth + 1 );

	}

	return !in.broken;

}

int32_t models::draco_type_size ( draco_type type ) {

	const int32_t sizes [ 12 ] = { 0, 1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 1 };

	return sizes [ static_cast < int32_t > ( type ) ];

}

bool models::draco_groups ( draco_bytes& in, bool woven, draco_mesh& out ) {

	int32_t count = in.byte ( );

	for ( int32_t g = 0; g < count; g++ ) {

		draco_group made;

		if ( woven ) {

			int32_t part = static_cast < int8_t > ( in.byte ( ) );
			int32_t kind = in.byte ( );

			made.part = kind == 1 ? part : -1;
			made.way = in.byte ( );

			if ( made.part >= out.faces.parts.count ( ) || made.way > DRACO_BY_DEGREE )
				return false;

		}

		out.groups.push ( stock::move ( made ) );

	}

	for ( int32_t g = 0; g < count && !in.broken; g++ ) {

		draco_group& group = out.groups [ g ];

		group.first = out.attributes.count ( );
		group.count = in.count ( DRACO_ATTRIBUTES_MOST );

		for ( int32_t a = 0; a < group.count && !in.broken; a++ ) {

			draco_attribute made;
			int32_t type = 0;

			made.use = in.byte ( );
			type = in.byte ( );
			made.parts = in.byte ( );
			made.normalized = in.byte ( ) != 0;
			made.id = in.count ( 0x7FFFFFFF );
			made.group = g;

			if ( type < 1 || type > static_cast < int32_t > ( draco_type::TRUTH ) || made.parts < 1 || made.parts > DRACO_PARTS_MOST )
				return false;

			made.type = static_cast < draco_type > ( type );
			out.attributes.push ( stock::move ( made ) );

		}

		for ( int32_t a = 0; a < group.count && !in.broken; a++ ) {

			draco_attribute& one = out.attributes [ group.first + a ];

			one.coding = in.byte ( );

			if ( one.coding > DRACO_NORMALS || ( one.coding == DRACO_NORMALS && one.parts != 3 ) )
				return false;

		}

	}

	return !in.broken;

}

void models::draco_sort ( draco_mesh& out, draco_group& group, bool woven ) {

	const draco_faces& faces = out.faces;
	const draco_table& table = group.part >= 0 ? faces.parts [ group.part ] : faces.base;

	if ( !woven ) {

		for ( int32_t p = 0; p < faces.points; p++ )
			group.value_at.push ( p );

		return;

	}

	draco_order_make ( faces, table, group.way, group.order );
	group.value_at.fill ( faces.points, 0 );

	for ( int32_t c = 0; c < faces.faces * 3; c++ )
		group.value_at [ faces.point_of [ c ] ] = group.order.value_of [ table.vertex_of [ c ] ];

}

bool models::draco_values ( draco_bytes& in, draco_mesh& out, draco_group& group ) {

	bool woven = group.order.made != nullptr;
	int32_t count = woven ? group.order.corners.count ( ) : out.faces.points;

	for ( int32_t a = group.first; a < group.first + group.count; a++ ) {

		draco_attribute& one = out.attributes [ a ];

		if ( one.coding != DRACO_BYTES ) {

			if ( !draco_whole ( in, out, group, one ) )
				return false;

			continue;

		}

		draco_bytes from = in.part ( static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( one.parts ) * static_cast < uint64_t > ( draco_type_size ( one.type ) ) );

		if ( from.broken )
			return false;

		one.bytes.add ( from.data, static_cast < int32_t > ( from.end ) );

	}

	for ( int32_t a = group.first; a < group.first + group.count; a++ ) {

		draco_attribute& one = out.attributes [ a ];

		if ( one.coding == DRACO_QUANTIZED ) {

			for ( int32_t k = 0; k < one.parts; k++ )
				one.least [ k ] = in.real ( );

			one.range = in.real ( );

		}

		if ( one.coding != DRACO_QUANTIZED && one.coding != DRACO_NORMALS )
			continue;

		one.bits = in.byte ( );

		if ( in.broken || one.bits < ( one.coding == DRACO_NORMALS ? 2 : 1 ) || one.bits > DRACO_BITS_MOST )
			return false;

	}

	return !in.broken;

}

bool models::draco_whole ( draco_bytes& in, const draco_mesh& mesh, const draco_group& group, draco_attribute& out ) {

	bool woven = group.order.made != nullptr;
	int32_t count = woven ? group.order.corners.count ( ) : mesh.faces.points;
	int32_t parts = out.coding == DRACO_NORMALS ? 2 : out.parts;
	int64_t total = static_cast < int64_t > ( count ) * parts;
	draco_forecast forecast;
	draco_place places;
	stock::list < uint32_t > symbols;

	forecast.way = static_cast < int8_t > ( in.byte ( ) );

	if ( forecast.way != DRACO_ALONE )
		forecast.change = static_cast < int8_t > ( in.byte ( ) );

	bool packed = in.byte ( ) != 0;

	if ( in.broken || total > 0x7FFFFFFF || forecast.way < DRACO_ALONE || forecast.way == -1 || forecast.way == 2 || forecast.way == 3 || forecast.way > DRACO_FACING || ( !woven && forecast.way > DRACO_DIFFERENCE ) )
		return false;

	if ( packed ) {

		if ( total > 0 && !draco_symbols ( in, static_cast < int32_t > ( total ), parts, symbols ) )
			return false;

	} else {

		int32_t width = in.byte ( );

		if ( width < 1 || width > 4 || in.left ( ) < total * width )
			return false;

		for ( int64_t i = 0; i < total; i++ ) {

			uint32_t symbol = 0;

			for ( int32_t b = 0; b < width; b++ )
				symbol |= static_cast < uint32_t > ( in.byte ( ) ) << ( b * 8 );

			symbols.push ( symbol );

		}

	}

	out.values.reserve ( symbols.count ( ) );

	for ( uint32_t symbol : symbols )
		out.values.push ( forecast.way != DRACO_ALONE && forecast.change == DRACO_OCTAHEDRON ? static_cast < int32_t > ( symbol ) : draco_signed ( symbol ) );

	if ( forecast.way == DRACO_ALONE )
		return true;

	for ( const draco_attribute& one : mesh.attributes )
		if ( one.use == DRACO_POSITION && one.coding != DRACO_NORMALS && one.parts == 3 && !one.values.empty ( ) && &one != &out ) {

			places.values = &one.values;
			places.value_at = &mesh.groups [ one.group ].value_at;
			forecast.places = &places;

			break;

		}

	forecast.order = woven ? &group.order : nullptr;
	forecast.parts = parts;
	forecast.count = count;
	forecast.values = &out.values;

	return forecast.read ( in ) && forecast.run ( );

}

void models::draco_number ( const draco_mesh& mesh, const draco_attribute& from, int32_t point, double* out ) {

	int32_t at = mesh.groups [ from.group ].value_at [ point ];

	if ( from.coding == DRACO_NORMALS ) {

		float facing [ 3 ] = { };

		draco_facing_of ( from.values [ at * 2 ], from.values [ at * 2 + 1 ], from.bits, facing );

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = facing [ k ];

		return;

	}

	for ( int32_t k = 0; k < from.parts; k++ ) {

		int32_t place = at * from.parts + k;

		if ( from.coding == DRACO_QUANTIZED ) {

			out [ k ] = static_cast < float > ( from.values [ place ] ) * ( from.range / static_cast < float > ( ( int64_t { 1 } << from.bits ) - 1 ) ) + from.least [ k ];

			continue;

		}

		uint8_t row [ 8 ] = { };

		if ( from.coding == DRACO_WHOLE )
			stock::write_le32 ( row, static_cast < uint32_t > ( from.values [ place ] ) );
		else
			stock::bytes_copy ( row, from.bytes.data ( ) + static_cast < int64_t > ( place ) * draco_type_size ( from.type ), draco_type_size ( from.type ) );

		uint32_t word = stock::read_le32 ( row );
		uint64_t wide = stock::read_le64 ( row );

		switch ( from.type ) {

			case draco_type::INT8:
				out [ k ] = static_cast < int8_t > ( row [ 0 ] );
				break;

			case draco_type::UINT8:
			case draco_type::TRUTH:
				out [ k ] = row [ 0 ];
				break;

			case draco_type::INT16:
				out [ k ] = static_cast < int16_t > ( stock::read_le16 ( row ) );
				break;

			case draco_type::UINT16:
				out [ k ] = stock::read_le16 ( row );
				break;

			case draco_type::INT32:
				out [ k ] = static_cast < int32_t > ( word );
				break;

			case draco_type::UINT32:
				out [ k ] = word;
				break;

			case draco_type::INT64:
				out [ k ] = static_cast < double > ( static_cast < int64_t > ( wide ) );
				break;

			case draco_type::UINT64:
				out [ k ] = static_cast < double > ( wide );
				break;

			case draco_type::FLOAT32:
				out [ k ] = stock::float_from_bits ( word );
				break;

			case draco_type::FLOAT64:
				out [ k ] = stock::double_from_bits ( wide );
				break;

			default:
				out [ k ] = 0.0;
				break;

		}

	}

}