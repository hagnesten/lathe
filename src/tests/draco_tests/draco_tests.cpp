#include "tests/draco_tests/draco_tests.h"
#include "tests/models_tests/models_tests.h"
#include "models/gltf/gltf.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::draco_ink::number ( uint64_t value ) {

	while ( value > 0x7F ) {

		bytes.push ( static_cast < uint8_t > ( value | 0x80 ) );
		value >>= 7;

	}

	bytes.push ( static_cast < uint8_t > ( value ) );

}

void tests::draco_ink::word ( uint32_t value ) {

	for ( int32_t b = 0; b < 4; b++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

}

void tests::draco_ink::row ( const uint8_t* values, int32_t count ) {

	bytes.add ( values, count );

}

void tests::draco_ink::state ( uint32_t value ) {

	int32_t more = value < 1u << 6 ? 0 : value < 1u << 14 ? 1 : value < 1u << 22 ? 2 : 3;

	value |= static_cast < uint32_t > ( more ) << ( more * 8 + 6 );

	for ( int32_t b = 0; b <= more; b++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

}

void tests::draco_ink::flags ( const uint8_t* values, int32_t count ) {

	draco_ink packed;
	uint32_t zero = 100;
	uint32_t held = DRACO_FLAG_BASE;

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		uint32_t share = values [ i ] ? 256 - zero : zero;

		if ( held >= DRACO_FLAG_BASE * share ) {

			packed.bytes.push ( static_cast < uint8_t > ( held ) );
			held >>= 8;

		}

		held = held / share * 256 + held % share + ( values [ i ] ? 0 : 256 - zero );

	}

	packed.state ( held - DRACO_FLAG_BASE );
	bytes.push ( static_cast < uint8_t > ( zero ) );
	number ( static_cast < uint64_t > ( packed.bytes.count ( ) ) );
	row ( packed.bytes.data ( ), packed.bytes.count ( ) );

}

void tests::draco_ink::symbols ( const uint32_t* values, int32_t count ) {

	const uint32_t precision = DRACO_TAG_PRECISION;
	stock::list < uint32_t > chances;
	stock::list < uint32_t > firsts;
	draco_ink packed;
	uint32_t held = precision * 4;
	uint32_t total = 0;

	for ( int32_t i = 0; i < count; i++ )
		while ( chances.count ( ) <= static_cast < int32_t > ( values [ i ] ) )
			chances.push ( 0 );

	for ( int32_t i = 0; i < count; i++ )
		chances [ static_cast < int32_t > ( values [ i ] ) ] = 5;

	for ( uint32_t chance : chances )
		total += chance;

	chances.back ( ) += precision - total;
	total = 0;

	for ( uint32_t chance : chances ) {

		firsts.push ( total );
		total += chance;

	}

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		int32_t symbol = static_cast < int32_t > ( values [ i ] );

		while ( held >= 1024 * chances [ symbol ] ) {

			packed.bytes.push ( static_cast < uint8_t > ( held ) );
			held >>= 8;

		}

		held = held / chances [ symbol ] * precision + held % chances [ symbol ] + firsts [ symbol ];

	}

	packed.state ( held - precision * 4 );
	number ( static_cast < uint64_t > ( chances.count ( ) ) );

	for ( int32_t i = 0; i < chances.count ( ); i++ ) {

		int32_t run = 0;

		while ( chances [ i ] == 0 && run < 63 && chances [ i + run + 1 ] == 0 )
			run++;

		if ( chances [ i ] == 0 )
			bytes.push ( static_cast < uint8_t > ( run << 2 | 3 ) );
		else if ( chances [ i ] < 64 )
			bytes.push ( static_cast < uint8_t > ( chances [ i ] << 2 ) );
		else
			bytes.push ( static_cast < uint8_t > ( chances [ i ] << 2 | 1 ) );

		if ( chances [ i ] >= 64 )
			bytes.push ( static_cast < uint8_t > ( chances [ i ] >> 6 ) );

		i += run;

	}

	number ( static_cast < uint64_t > ( packed.bytes.count ( ) ) );
	row ( packed.bytes.data ( ), packed.bytes.count ( ) );

}

void tests::draco_ink::tagged ( const uint32_t* values, int32_t count, int32_t parts ) {

	stock::list < uint32_t > widths;
	uint64_t held = 0;
	int32_t room = 0;

	for ( int32_t i = 0; i < count; i += parts ) {

		uint32_t width = 0;

		for ( int32_t k = 0; k < parts; k++ )
			while ( width < 32 && values [ i + k ] >> width != 0 )
				width++;

		widths.push ( width );

	}

	bytes.push ( DRACO_TAGGED );
	symbols ( widths.data ( ), widths.count ( ) );

	for ( int32_t i = 0; i < count; i++ ) {

		held |= static_cast < uint64_t > ( values [ i ] ) << room;
		room += static_cast < int32_t > ( widths [ i / parts ] );

		for ( ; room >= 8; room -= 8 ) {

			bytes.push ( static_cast < uint8_t > ( held ) );
			held >>= 8;

		}

	}

	if ( room > 0 )
		bytes.push ( static_cast < uint8_t > ( held ) );

}

void tests::draco_ink::whole ( const int32_t* values, int32_t count ) {

	stock::list < uint32_t > made;

	for ( int32_t i = 0; i < count; i++ )
		made.push ( values [ i ] < 0 ? static_cast < uint32_t > ( -values [ i ] ) * 2 - 1 : static_cast < uint32_t > ( values [ i ] ) * 2 );

	bytes.push ( 1 );
	bytes.push ( DRACO_RAW );
	bytes.push ( 6 );
	symbols ( made.data ( ), count );

}

void tests::draco_ink::head ( bool woven, int32_t notes ) {

	const uint8_t start [ ] = { 'D', 'R', 'A', 'C', 'O', DRACO_MAJOR, DRACO_MINOR, 1, static_cast < uint8_t > ( woven ), 0, static_cast < uint8_t > ( notes ? 0x80 : 0 ) };
	const uint8_t said [ ] = { 1, 7, 1, 2, 'b', 'y', 3, 'a', 'b', 'c', 0, 0, 1, 1, 'n', 0, 0 };

	row ( start, sizeof ( start ) );

	if ( notes )
		row ( said, sizeof ( said ) );

}

void tests::draco_ink::weave ( const uint8_t* steps, int32_t count, int32_t vertices, bool closed, const uint8_t* seams ) {

	draco_ink packed;
	uint32_t held = 0;
	int32_t room = 0;
	int32_t splits = 0;
	uint8_t closing = closed ? 1 : 0;

	for ( int32_t i = 0; i < count; i++ ) {

		held |= static_cast < uint32_t > ( steps [ i ] ) << room;
		room += steps [ i ] ? 3 : 1;
		splits += steps [ i ] == DRACO_SPLIT;

	}

	for ( int32_t b = 0; b < room; b += 8 )
		packed.bytes.push ( static_cast < uint8_t > ( held >> b ) );

	head ( true, 0 );
	bytes.push ( DRACO_STANDARD );
	number ( static_cast < uint64_t > ( vertices ) );
	number ( static_cast < uint64_t > ( count + closing ) );
	bytes.push ( seams ? 1 : 0 );
	number ( static_cast < uint64_t > ( count ) );
	number ( static_cast < uint64_t > ( splits ) );
	number ( 0 );
	number ( static_cast < uint64_t > ( packed.bytes.count ( ) ) );
	row ( packed.bytes.data ( ), packed.bytes.count ( ) );
	flags ( &closing, 1 );

	if ( seams )
		flags ( seams, 6 );

}

void tests::draco_ink::weave_by_valence ( ) {

	const uint32_t right = 3;
	const uint32_t cut = 0;
	const uint8_t closing = 1;

	head ( true, 0 );
	bytes.push ( DRACO_VALENCE );
	number ( 4 );
	number ( 4 );
	bytes.push ( 0 );
	number ( 3 );
	number ( 0 );
	number ( 0 );
	flags ( &closing, 1 );
	number ( 1 );
	tagged ( &right, 1, 1 );
	number ( 1 );
	tagged ( &cut, 1, 1 );

	for ( int32_t c = 2; c < DRACO_CONTEXTS; c++ )
		number ( 0 );

}

void tests::draco_sheet ( draco_ink& ink, int32_t order, int32_t way ) {

	const uint8_t steps [ ] = { DRACO_END, DRACO_RIGHT };
	const uint8_t attributes [ ] = { 1, 0xFF, 0, static_cast < uint8_t > ( order ), 3, 0, 9, 3, 0, 5, 1, 9, 3, 0, 6, 3, 9, 2, 0, 7, DRACO_QUANTIZED, DRACO_NORMALS, DRACO_QUANTIZED };
	const int32_t places [ ] = { 8, 0, 0, -8, 8, 0, 0, -8, 0, 0, 0, 0 };
	const int32_t still [ 8 ] = { };
	const int32_t spread [ ] = { 8, 0, -8, 8, 0, 0, 0, 0 };
	const uint8_t none [ 4 ] = { };
	const uint8_t sides [ ] = { 0, 1 };

	ink.weave ( steps, 2, 4, false, nullptr );
	ink.row ( attributes, sizeof ( attributes ) );
	ink.bytes.push ( static_cast < uint8_t > ( way ) );
	ink.bytes.push ( DRACO_WRAP );
	ink.whole ( places, 12 );

	if ( way == DRACO_PARALLELOGRAMS ) {

		ink.number ( 1 );
		ink.flags ( none, 1 );
		ink.row ( none, 3 );

	}

	ink.word ( 0 );
	ink.word ( 8 );
	ink.bytes.push ( DRACO_FACING );
	ink.bytes.push ( DRACO_OCTAHEDRON );
	ink.whole ( still, 8 );
	ink.word ( 255 );
	ink.word ( 127 );
	ink.flags ( none, 4 );
	ink.bytes.push ( DRACO_UNWRAPPED );
	ink.bytes.push ( DRACO_WRAP );
	ink.whole ( spread, 8 );
	ink.word ( 2 );
	ink.flags ( sides, 2 );
	ink.word ( 0 );
	ink.word ( 8 );

	for ( int32_t k = 0; k < 3; k++ )
		ink.word ( stock::float_bits ( k == 0 ? -1.0f : 0.0f ) );

	ink.word ( stock::float_bits ( 15.0f ) );
	ink.bytes.push ( 4 );
	ink.bytes.push ( 8 );
	ink.word ( 0 );
	ink.word ( 0 );
	ink.word ( stock::float_bits ( 1.875f ) );
	ink.bytes.push ( 4 );

}

bool tests::draco_open ( const draco_ink& ink, int32_t faces, int32_t points, models::draco_mesh& made ) {

	stock::text why;

	return models::draco_read ( ink.bytes.data ( ), ink.bytes.count ( ), faces, points, made, why );

}

void tests::draco_reads_flags_and_symbols ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 5 );
	stock::list < uint8_t > flags;
	stock::list < uint32_t > numbers;
	stock::list < uint32_t > got;
	draco_ink ink;
	models::draco_bytes in;
	models::draco_flags reader;
	bool same = true;

	for ( int32_t i = 0; i < 999; i++ ) {

		flags.push ( stock::random_range ( dice, 0, 3 ) == 0 );
		numbers.push ( static_cast < uint32_t > ( stock::random_range ( dice, 0, i % 9 ? 60 : 3 ) ) );

	}

	ink.flags ( flags.data ( ), 999 );
	ink.bytes.push ( DRACO_RAW );
	ink.bytes.push ( 6 );
	ink.symbols ( numbers.data ( ), 999 );
	ink.tagged ( numbers.data ( ), 999, 3 );
	in.data = ink.bytes.data ( );
	in.end = ink.bytes.count ( );

	if ( !report.expect ( models::draco_flags_open ( in, reader ), "a block of flags opens" ) )
		return;

	for ( uint8_t flag : flags )
		same = reader.take ( ) == ( flag != 0 ) && same;

	report.expect ( same, "and gives every flag back" );
	report.expect ( models::draco_symbols ( in, 999, 1, got ) && stock::bytes_equal ( got.data ( ), numbers.data ( ), 999 * 4 ), "numbers coded by their share come back" );
	report.expect ( models::draco_symbols ( in, 999, 3, got ) && stock::bytes_equal ( got.data ( ), numbers.data ( ), 999 * 4 ), "and so do numbers coded by their width" );
	report.expect ( in.left ( ) == 0 && !in.broken, "with nothing left over" );
	report.expect ( models::draco_signed ( 0 ) == 0 && models::draco_signed ( 1 ) == -1 && models::draco_signed ( 6 ) == 3 && models::draco_signed ( 0xFFFFFFFFu ) == -2147483647 - 1, "the lowest bit is the sign" );

}

void tests::draco_reads_listed_triangles ( check& report ) {

	const uint8_t corners [ ] = { 0, 1, 2, 2, 1, 3 };
	const uint32_t apart [ ] = { 0, 2, 2, 0, 3, 4 };
	const uint8_t attributes [ ] = { 1, 2, 0, 9, 1, 0, 0, 4, 2, 2, 0, 1, DRACO_BYTES, DRACO_WHOLE };
	const int32_t joints [ ] = { 5, 1, 1, 1, 0, 0, -6, 7 };

	for ( int32_t way = 0; way < 2; way++ ) {

		draco_ink ink;
		models::draco_mesh made;
		double row [ DRACO_PARTS_MOST ] = { };

		ink.head ( false, way );
		ink.number ( 2 );
		ink.number ( 4 );
		ink.bytes.push ( static_cast < uint8_t > ( way ) );

		if ( way )
			ink.row ( corners, 6 );
		else
			ink.tagged ( apart, 6, 1 );

		ink.row ( attributes, sizeof ( attributes ) );

		for ( int32_t p = 0; p < 4; p++ )
			ink.word ( stock::float_bits ( static_cast < float > ( p ) + 0.5f ) );

		ink.bytes.push ( DRACO_DIFFERENCE );
		ink.bytes.push ( DRACO_WRAP );
		ink.whole ( joints, 8 );
		ink.word ( 0 );
		ink.word ( 9 );

		if ( !report.expect ( draco_open ( ink, 2, 4, made ), way ? "triangles listed as they are are read, past the notes" : "triangles listed by their steps are read" ) )
			return;

		bool same = made.faces.faces == 2 && made.faces.points == 4;

		for ( int32_t c = 0; c < 6; c++ )
			same = same && made.faces.point_of [ c ] == corners [ c ];

		models::draco_number ( made, made.attributes [ 0 ], 3, row );
		same = same && row [ 0 ] == 3.5;
		models::draco_number ( made, made.attributes [ 1 ], 3, row );
		same = same && row [ 0 ] == 0.0 && row [ 1 ] == 9.0;
		report.expect ( same, "with their corners and values" );
		report.expect ( !draco_open ( ink, 1, 4, made ) && !draco_open ( ink, 2, 3, made ), "but never more than the caller asks for" );

	}

}

void tests::draco_reads_woven_triangles ( check& report ) {

	const uint8_t ball [ ] = { DRACO_END, DRACO_RIGHT, DRACO_CUT };
	const uint8_t split [ ] = { DRACO_END, DRACO_END, DRACO_SPLIT };
	const uint8_t fan [ ] = { DRACO_END, DRACO_LEFT, DRACO_LEFT, DRACO_CUT };
	const int32_t corners [ ] = { 0, 1, 2, 2, 1, 3, 1, 0, 3, 2, 3, 0 };

	for ( int32_t way = 0; way < 2; way++ ) {

		draco_ink ink;
		models::draco_mesh made;

		if ( way )
			ink.weave_by_valence ( );
		else
			ink.weave ( ball, 3, 4, true, nullptr );

		ink.bytes.push ( 0 );

		if ( !report.expect ( draco_open ( ink, 4, 4, made ), way ? "the same body is read by valence" : "a closed body of four triangles is read" ) )
			return;

		bool same = made.faces.faces == 4 && made.faces.points == 4;

		for ( int32_t c = 0; c < 12; c++ )
			same = same && made.faces.base.vertex_of [ c ] == corners [ c ] && made.faces.opposites [ c ] >= 0;

		report.expect ( same, "with every edge shared" );

	}

	draco_ink ink;
	models::draco_mesh made;

	ink.weave ( split, 3, 5, false, nullptr );
	ink.bytes.push ( 0 );
	report.expect ( draco_open ( ink, 3, 5, made ) && made.faces.points == 5, "a triangle between two others joins them at one point" );

	draco_ink wheel;
	models::draco_mesh spun;

	wheel.weave ( fan, 4, 5, false, nullptr );
	wheel.bytes.push ( 0 );
	report.expect ( draco_open ( wheel, 4, 5, spun ) && spun.faces.points == 5 && spun.faces.opposites.find ( -1 ) >= 0, "a wheel closes round its middle and keeps its rim" );

	draco_ink torn;
	models::draco_mesh none;

	torn.weave ( ball + 1, 2, 4, false, nullptr );
	torn.bytes.push ( 0 );
	report.expect ( !draco_open ( torn, 4, 9, none ), "and a sheet that grows from nothing is refused" );

}

void tests::draco_cuts_points_at_seams ( check& report ) {

	const uint8_t ball [ ] = { DRACO_END, DRACO_RIGHT, DRACO_CUT };
	const uint8_t seams [ 4 ] [ 6 ] = { { 0, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 0, 0 }, { 1, 1, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1, 1 } };
	const int32_t points [ ] = { 4, 4, 5, 12 };

	for ( int32_t i = 0; i < 4; i++ ) {

		draco_ink ink;
		models::draco_mesh made;

		ink.weave ( ball, 3, 4, true, seams [ i ] );
		ink.bytes.push ( 0 );
		report.expect ( draco_open ( ink, 4, 12, made ), "a body with seams is read" );
		report.same ( made.faces.points, points [ i ], "and a corner is cut in two only where two seams meet" );

	}

}

void tests::draco_guesses_values ( check& report ) {

	const double places [ 4 ] [ 3 ] = { { -1.0, 0.0, 0.0 }, { 7.0, 0.0, 0.0 }, { -1.0, 8.0, 0.0 }, { 7.0, 8.0, 0.0 } };

	for ( int32_t i = 0; i < 4; i++ ) {

		draco_ink ink;
		models::draco_mesh made;
		double row [ DRACO_PARTS_MOST ] = { };
		bool placed = true;
		bool facing = true;
		bool spread = true;

		draco_sheet ( ink, i & 1, i & 2 ? DRACO_PARALLELOGRAMS : DRACO_PARALLELOGRAM );

		if ( !report.expect ( draco_open ( ink, 2, 4, made ) && made.attributes.count ( ) == 3, "a sheet with three kinds of values is read" ) )
			return;

		for ( int32_t c = 0; c < 6; c++ ) {

			int32_t point = made.faces.point_of [ c ];
			int32_t vertex = made.faces.base.vertex_of [ c ];

			models::draco_number ( made, made.attributes [ 0 ], point, row );
			placed = placed && row [ 0 ] == places [ vertex ] [ 0 ] && row [ 1 ] == places [ vertex ] [ 1 ] && row [ 2 ] == 0.0;
			models::draco_number ( made, made.attributes [ 1 ], point, row );
			facing = facing && row [ 2 ] == 1.0;
			models::draco_number ( made, made.attributes [ 2 ], point, row );
			spread = spread && row [ 0 ] * 8.0 == places [ vertex ] [ 0 ] + 1.0 && row [ 1 ] * 8.0 == places [ vertex ] [ 1 ];

		}

		report.expect ( placed, "the fourth corner is guessed from the other three" );
		report.expect ( facing, "directions are guessed from the triangles around a point" );
		report.expect ( spread, "and texture places from the shape of the triangle" );

	}

}

void tests::draco_unfolds_directions ( check& report ) {

	const int32_t from [ 5 ] [ 2 ] = { { 127, 127 }, { 254, 127 }, { 127, 0 }, { 254, 254 }, { 0, 127 } };
	const float want [ 5 ] [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } };
	bool same = true;

	for ( int32_t i = 0; i < 5; i++ ) {

		float got [ 3 ] = { };

		models::draco_facing_of ( from [ i ] [ 0 ], from [ i ] [ 1 ], 8, got );

		for ( int32_t k = 0; k < 3; k++ )
			same = same && got [ k ] == want [ i ] [ k ];

	}

	report.expect ( same, "a square folds out to the whole sphere" );
	report.expect ( models::draco_root ( 0 ) == 0 && models::draco_root ( 4095 ) == 63 && models::draco_root ( 4096 ) == 64 && models::draco_root ( 0xFFFFFFFFFFFFFFFFull ) == 0xFFFFFFFFu, "roots are rounded down" );

}

void tests::draco_file ( stock::list < uint8_t >& file ) {

	draco_ink ink;
	stock::writer json;

	draco_sheet ( ink, 0, DRACO_PARALLELOGRAM );
	json.add ( "{\"asset\":{\"version\":\"2.0\"},\"extensionsRequired\":[\"KHR_draco_mesh_compression\"],\"buffers\":[{\"byteLength\":" ).number ( ink.bytes.count ( ) );
	json.add ( "}],\"bufferViews\":[{\"buffer\":0,\"byteLength\":" ).number ( ink.bytes.count ( ) );
	json.add ( "}],\"accessors\":[{\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},{\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},{\"componentType\":5126,\"count\":4,\"type\":\"VEC2\"},{\"componentType\":5123,\"count\":6,\"type\":\"SCALAR\"}]," );
	json.add ( "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2},\"indices\":3,\"extensions\":{\"KHR_draco_mesh_compression\":{\"bufferView\":0,\"attributes\":{\"POSITION\":5,\"NORMAL\":6,\"TEXCOORD_0\":7}}}}]}],\"nodes\":[{\"mesh\":0}]}" );

	while ( ink.bytes.count ( ) % 4 )
		ink.bytes.push ( 0 );

	models_glb ( stock::text ( json.get ( ), json.size ( ) ), ink.bytes, file );

}

void tests::draco_reads_from_a_gltf ( check& report ) {

	stock::list < uint8_t > file;
	models::model made;
	stock::text why;
	bool right = true;

	draco_file ( file );

	bool read = models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why );

	if ( !report.expect ( read && made.vertices.count ( ) == 4 && made.indices.count ( ) == 6, read ? "a glTF holding Draco data is read" : why.get ( ) ) )
		return;

	for ( const models::model_vertex& vertex : made.vertices )
		right = right && vertex.normal [ 2 ] == 1.0f && vertex.uv [ 0 ] * 8.0f == vertex.position [ 0 ] + 1.0f && vertex.uv [ 1 ] * 8.0f == vertex.position [ 1 ];

	report.expect ( right, "with its positions, normals and texture places" );

	for ( int32_t i = 0; i + 1 < file.count ( ); i++ )
		if ( file [ i ] == ':' && file [ i + 1 ] == '6' && file [ i - 1 ] == '"' && file [ i - 2 ] == 't' )
			file [ i + 1 ] = '9';

	report.expect ( !models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ) && why.find ( "triangles" ) >= 0, "a file whose accessors say otherwise is refused with the reason" );

}

void tests::draco_survives_damage ( check& report ) {

	const uint8_t ball [ ] = { DRACO_END, DRACO_RIGHT, DRACO_CUT };
	const uint8_t seams [ 6 ] = { 1, 1, 0, 1, 0, 0 };
	stock::random_state dice = stock::random_seeded ( 77 );
	int32_t read = 0;

	for ( int32_t i = 0; i < DRACO_TESTS_FUZZ; i++ ) {

		draco_ink ink;

		if ( i % 4 == 0 )
			ink.weave ( ball, 3, 4, true, seams );
		else if ( i % 4 == 1 )
			ink.weave_by_valence ( );
		else
			draco_sheet ( ink, i & 1, i & 4 ? DRACO_PARALLELOGRAMS : DRACO_PARALLELOGRAM );

		ink.bytes.push ( 0 );

		for ( int32_t k = 0; k <= i % 3; k++ )
			ink.bytes [ stock::random_range ( dice, DRACO_HEAD, ink.bytes.count ( ) - 1 ) ] = static_cast < uint8_t > ( stock::random_range ( dice, 0, i % 5 ? 255 : 9 ) );

		if ( i % 7 == 0 )
			ink.bytes.resize ( stock::random_range ( dice, 0, ink.bytes.count ( ) ) );

		models::draco_mesh made;

		if ( !draco_open ( ink, 64, 192, made ) )
			continue;

		read++;

		for ( const models::draco_attribute& one : made.attributes )
			for ( int32_t p = 0; p < made.faces.points; p++ ) {

				double row [ DRACO_PARTS_MOST ] = { };

				models::draco_number ( made, one, p, row );

			}

	}

	report.expect ( read > 0 && read < DRACO_TESTS_FUZZ, "damaged Draco data is read or refused, never more" );

}

void tests::draco_tests ( suite& into ) {

	into.add ( "draco_reads_flags_and_symbols", draco_reads_flags_and_symbols );
	into.add ( "draco_reads_listed_triangles", draco_reads_listed_triangles );
	into.add ( "draco_reads_woven_triangles", draco_reads_woven_triangles );
	into.add ( "draco_cuts_points_at_seams", draco_cuts_points_at_seams );
	into.add ( "draco_guesses_values", draco_guesses_values );
	into.add ( "draco_unfolds_directions", draco_unfolds_directions );
	into.add ( "draco_reads_from_a_gltf", draco_reads_from_a_gltf );
	into.add ( "draco_survives_damage", draco_survives_damage );

}