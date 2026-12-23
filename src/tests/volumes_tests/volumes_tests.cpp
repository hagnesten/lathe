#include "tests/volumes_tests/volumes_tests.h"
#include "models/volumes/chunks/chunks.h"
#include "models/volumes/grids/grids.h"
#include "models/volumes/surfacing/surfacing.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/lz4/lz4.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::volumes_put ( volumes_packer& into, uint64_t value, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		into.bytes.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::volumes_words ( volumes_packer& into, const char* words ) {

	int32_t length = stock::length ( words );

	volumes_put ( into, static_cast < uint64_t > ( length ), 4 );
	into.bytes.add ( reinterpret_cast < const uint8_t* > ( words ), length );

}

void tests::volumes_real ( stock::list < uint8_t >& into, double value ) {

	into.add ( reinterpret_cast < const uint8_t* > ( &value ), 8 );

}

void tests::volumes_number ( const volumes_recipe& how, bool stored, double value, stock::list < uint8_t >& into ) {

	float narrow = static_cast < float > ( value );
	uint16_t half = stock::half_from_float ( narrow );

	if ( stored && how.halved )
		into.add ( reinterpret_cast < const uint8_t* > ( &half ), 2 );
	else if ( how.wide )
		volumes_real ( into, value );
	else
		into.add ( reinterpret_cast < const uint8_t* > ( &narrow ), 4 );

}

void tests::volumes_packed ( volumes_packer& into, const stock::list < uint8_t >& plain ) {

	stock::list < uint8_t > made;
	int32_t size = plain.count ( );

	if ( into.how.packing & GRIDS_CHUNKED && size >= 48 ) {

		int32_t width = into.how.halved ? 2 : into.how.wide ? 8 : 4;
		int32_t count = size / width;
		bool split = count >= CHUNK_STREAM_LEAST;
		stock::list < uint8_t > parted;
		volumes_packer chunk;
		const int32_t head [ 4 ] = { 2, 1, CHUNK_SHUFFLED | CHUNK_CODEC_LZ4 << 5, width };

		parted.resize ( size );

		for ( int32_t i = 0; i < size; i++ )
			parted [ ( i % width ) * count + i / width ] = plain [ i ];

		for ( int32_t part : head )
			volumes_put ( chunk, static_cast < uint64_t > ( part ), 1 );

		volumes_put ( chunk, static_cast < uint64_t > ( size ), 4 );
		volumes_put ( chunk, static_cast < uint64_t > ( size ), 4 );
		volumes_put ( chunk, 0, 4 );
		volumes_put ( chunk, CHUNK_HEAD + 4, 4 );

		for ( int32_t i = 0; i < ( split ? width : 1 ); i++ ) {

			stock::list < uint8_t > stream;
			int32_t each = split ? count : size;

			stock::lz4_pack ( parted.data ( ) + i * each, each, stream );

			if ( stream.count ( ) >= each ) {

				stream.clear ( );
				stream.add ( parted.data ( ) + i * each, each );

			}

			volumes_put ( chunk, static_cast < uint64_t > ( stream.count ( ) ), 4 );
			chunk.bytes.add ( stream.data ( ), stream.count ( ) );

		}

		made = stock::move ( chunk.bytes );

	} else if ( into.how.packing & GRIDS_ZIPPED ) {

		stock::deflate_zlib ( plain.data ( ), size, made );

	}

	bool packed = !made.empty ( ) && made.count ( ) < size;

	if ( into.how.packing & ( GRIDS_ZIPPED | GRIDS_CHUNKED ) )
		volumes_put ( into, static_cast < uint64_t > ( packed ? static_cast < int64_t > ( made.count ( ) ) : -static_cast < int64_t > ( size ) ), 8 );

	const stock::list < uint8_t >& written = packed ? made : plain;

	into.bytes.add ( written.data ( ), written.count ( ) );

}

double tests::volumes_away ( int32_t x, int32_t y, int32_t z ) {

	double far = stock::sqrt ( static_cast < double > ( x * x + y * y + z * z ) ) - VOLUMES_TESTS_RADIUS;

	return stock::clamp ( far, -VOLUMES_TESTS_BAND, VOLUMES_TESTS_BAND );

}

void tests::volumes_leaf ( volumes_packer& into, int32_t x, int32_t y, int32_t z, bool values ) {

	const volumes_recipe& how = into.how;
	uint8_t active [ GRIDS_BLOCK / 8 ] = { };
	uint8_t outside [ GRIDS_BLOCK / 8 ] = { };
	stock::list < uint8_t > plain;
	bool masked = ( how.packing & GRIDS_MASKED ) != 0;

	for ( int32_t i = 0; i < GRIDS_BLOCK; i++ ) {

		double away = volumes_away ( x + ( i >> 6 ), y + ( i >> 3 & 7 ), z + ( i & 7 ) );
		bool on = stock::abs ( away ) < VOLUMES_TESTS_BAND;

		active [ i >> 3 ] |= static_cast < uint8_t > ( ( on ? 1 : 0 ) << ( i & 7 ) );
		outside [ i >> 3 ] |= static_cast < uint8_t > ( ( !on && away > 0.0 ? 1 : 0 ) << ( i & 7 ) );

		if ( on || !masked )
			volumes_number ( how, true, away * how.size, plain );

	}

	into.bytes.add ( active, GRIDS_BLOCK / 8 );

	if ( !values )
		return;

	volumes_put ( into, static_cast < uint64_t > ( masked ? models::grid_filling::CHOSEN : models::grid_filling::ALL ), 1 );

	if ( masked )
		into.bytes.add ( outside, GRIDS_BLOCK / 8 );

	if ( !plain.empty ( ) || !how.halved )
		volumes_packed ( into, plain );

}

void tests::volumes_tree ( volumes_packer& into ) {

	const volumes_recipe& how = into.how;
	double beyond = VOLUMES_TESTS_BAND * how.size;

	volumes_put ( into, 1, 4 );
	volumes_number ( how, false, beyond, into.bytes );
	volumes_put ( into, 0, 4 );
	volumes_put ( into, 8, 4 );

	for ( int32_t root = 0; root < 8; root++ ) {

		const bool below [ 3 ] = { ( root & 4 ) != 0, ( root & 2 ) != 0, ( root & 1 ) != 0 };

		for ( bool one : below )
			volumes_put ( into, static_cast < uint32_t > ( one ? -4096 : 0 ), 4 );

		for ( int32_t bits = 5; bits >= 4; bits-- ) {

			int32_t count = 1 << ( bits * 3 );
			stock::list < uint8_t > children;
			stock::list < uint8_t > plain;
			int32_t last = ( 1 << bits ) - 1;

			children.fill ( count / 8, 0 );

			for ( int32_t i = 0; i < ( bits == 5 ? 1 : 8 ); i++ ) {

				int32_t at = 0;

				for ( int32_t k = 0; k < 3; k++ )
					at = at << bits | ( below [ k ] ? last - ( bits == 4 ? 1 - ( i >> ( 2 - k ) & 1 ) : 0 ) : bits == 4 ? i >> ( 2 - k ) & 1 : 0 );

				children [ at >> 3 ] |= static_cast < uint8_t > ( 1 << ( at & 7 ) );

			}

			into.bytes.add ( children.data ( ), children.count ( ) );
			children.fill ( 0, 0 );
			children.fill ( count / 8, 0 );
			into.bytes.add ( children.data ( ), children.count ( ) );

			bool masked = ( how.packing & GRIDS_MASKED ) != 0;

			for ( int32_t i = 0; !masked && i < count; i++ )
				volumes_number ( how, true, beyond, plain );

			volumes_put ( into, static_cast < uint64_t > ( masked ? models::grid_filling::BEYOND : models::grid_filling::ALL ), 1 );

			if ( !plain.empty ( ) || !how.halved )
				volumes_packed ( into, plain );

		}

		for ( int32_t i = 0; i < 8; i++ )
			volumes_leaf ( into, ( below [ 0 ] ? -16 : 0 ) + ( i >> 2 & 1 ) * 8, ( below [ 1 ] ? -16 : 0 ) + ( i >> 1 & 1 ) * 8, ( below [ 2 ] ? -16 : 0 ) + ( i & 1 ) * 8, false );

	}

}

void tests::volumes_file ( const volumes_recipe& how, volumes_packer& into ) {

	const char* type = how.wide ? "Tree_double_5_4_3" : how.halved ? "Tree_float_5_4_3_HalfFloat" : "Tree_float_5_4_3";
	stock::list < uint8_t > places;

	into = volumes_packer ( );
	into.how = how;
	volumes_put ( into, GRIDS_MAGIC, 8 );
	volumes_put ( into, how.version, 4 );
	volumes_put ( into, 13, 4 );
	volumes_put ( into, 0, 4 );
	volumes_put ( into, 1, 1 );

	for ( int32_t i = 0; i < GRIDS_IDENTITY; i++ )
		volumes_put ( into, 'a', 1 );

	volumes_put ( into, 0, 4 );
	volumes_put ( into, 1, 4 );
	volumes_words ( into, "ball\x1e" "1" );
	volumes_words ( into, type );
	volumes_words ( into, "" );

	int32_t told = into.bytes.count ( );

	volumes_put ( into, 0, 8 );
	volumes_put ( into, 0, 8 );
	volumes_put ( into, 0, 8 );

	uint64_t places_of [ 3 ] = { static_cast < uint64_t > ( into.bytes.count ( ) ), 0, 0 };

	volumes_put ( into, how.packing, 4 );
	volumes_put ( into, 2, 4 );
	volumes_words ( into, "voxels" );
	volumes_words ( into, "int64" );
	volumes_put ( into, 8, 4 );
	volumes_put ( into, 1, 8 );
	volumes_words ( into, "class" );
	volumes_words ( into, "string" );
	volumes_words ( into, how.kind );

	if ( how.affine ) {

		volumes_words ( into, "AffineMap" );

		for ( int32_t i = 0; i < 16; i++ )
			volumes_real ( into.bytes, i == 0 || i == 10 ? how.size : i == 5 ? -how.size : i == 13 ? 2.0 : i == 15 ? 1.0 : 0.0 );

	} else {

		volumes_words ( into, "UniformScaleTranslateMap" );

		for ( int32_t i = 0; i < 18; i++ )
			volumes_real ( into.bytes, i == 1 ? 2.0 : i >= 3 && i < 6 ? how.size : 0.0 );

	}

	volumes_tree ( into );
	places_of [ 1 ] = static_cast < uint64_t > ( into.bytes.count ( ) );

	for ( int32_t root = 0; root < 8; root++ )
		for ( int32_t i = 0; i < 8; i++ )
			volumes_leaf ( into, ( ( root & 4 ) != 0 ? -16 : 0 ) + ( i >> 2 & 1 ) * 8, ( ( root & 2 ) != 0 ? -16 : 0 ) + ( i >> 1 & 1 ) * 8, ( ( root & 1 ) != 0 ? -16 : 0 ) + ( i & 1 ) * 8, true );

	places_of [ 2 ] = static_cast < uint64_t > ( into.bytes.count ( ) );
	stock::bytes_copy ( into.bytes.data ( ) + told, places_of, 24 );

}

void tests::volumes_check_ball ( check& report, const models::model& made, double size, const char* what ) {

	double radius = VOLUMES_TESTS_RADIUS * size;
	double held = 0.0;
	double worst = 0.0;
	double facing = 1.0;
	stock::table < uint64_t, int32_t > edges;
	int32_t open = 0;

	for ( const models::model_vertex& one : made.vertices ) {

		double away [ 3 ] = { one.position [ 0 ], one.position [ 1 ] - 2.0, one.position [ 2 ] };
		double length = stock::sqrt ( away [ 0 ] * away [ 0 ] + away [ 1 ] * away [ 1 ] + away [ 2 ] * away [ 2 ] );

		worst = stock::max ( worst, stock::abs ( length - radius ) );
		facing = stock::min ( facing, ( away [ 0 ] * one.normal [ 0 ] + away [ 1 ] * one.normal [ 1 ] + away [ 2 ] * one.normal [ 2 ] ) / length );

	}

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		double points [ 3 ] [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t from = made.indices [ i + k ];
			uint64_t to = made.indices [ i + ( k + 1 ) % 3 ];

			edges.at_or_add ( from << 32 | to )++;

			for ( int32_t axis = 0; axis < 3; axis++ )
				points [ k ] [ axis ] = made.vertices [ static_cast < int32_t > ( from ) ].position [ axis ] - ( axis == 1 ? 2.0 : 0.0 );

		}

		for ( int32_t k = 0; k < 3; k++ )
			held += points [ 0 ] [ k ] * ( points [ 1 ] [ ( k + 1 ) % 3 ] * points [ 2 ] [ ( k + 2 ) % 3 ] - points [ 1 ] [ ( k + 2 ) % 3 ] * points [ 2 ] [ ( k + 1 ) % 3 ] ) / 6.0;

	}

	for ( uint64_t edge : edges.keys ) {

		const int32_t* back = edges.find ( edge << 32 | edge >> 32 );

		open += back && *back == *edges.find ( edge ) ? 0 : 1;

	}

	report.expect ( made.vertices.count ( ) > 1000, what );
	report.expect ( worst / size < 0.1, what );
	report.expect ( facing > 0.995, what );
	report.same ( open, 0, what );
	report.expect ( stock::abs ( held / ( 4.18879 * radius * radius * radius ) - 1.0 ) < 0.02, what );

}

void tests::volumes_become_models ( check& report ) {

	volumes_packer file;
	volumes_recipe how;
	models::model made;
	stock::text why;

	volumes_file ( how, file );
	report.expect ( models::volume_read ( file.bytes.data ( ), file.bytes.count ( ), made, why ), why.get ( ) );
	volumes_check_ball ( report, made, how.size, "a ball of level values" );
	report.expect ( made.nodes.count ( ) == 1 && made.nodes [ 0 ].name == "ball" && made.remark.empty ( ), "it keeps the name of its grid" );
	how.affine = true;
	volumes_file ( how, file );
	report.expect ( models::volume_read ( file.bytes.data ( ), file.bytes.count ( ), made, why ), why.get ( ) );
	volumes_check_ball ( report, made, how.size, "a mirrored grid still faces outward" );

}

void tests::volumes_are_read_in_every_packing ( check& report ) {

	for ( uint32_t packing = 0; packing < 8; packing++ ) {

		for ( int32_t form = 0; form < 3; form++ ) {

			volumes_packer file;
			volumes_recipe how;
			models::model made;
			stock::text why;
			stock::text what = stock::writer ( ).add ( "packing " ).natural ( packing ).add ( ", form " ).number ( form ).take ( );

			how.packing = packing;
			how.version = 222 + packing % 4;
			how.halved = form == 1;
			how.wide = form == 2;
			volumes_file ( how, file );

			if ( report.expect ( models::volume_read ( file.bytes.data ( ), file.bytes.count ( ), made, why ), stock::writer ( ).add ( what ).add ( ": " ).add ( why ).get ( ) ) )
				volumes_check_ball ( report, made, how.size, what.get ( ) );

		}

	}

}

void tests::volumes_say_what_they_hold ( check& report ) {

	volumes_packer file;
	volumes_recipe how;
	models::model made;
	stock::text why;

	how.kind = "fog volume";
	volumes_file ( how, file );
	report.expect ( !models::volume_read ( file.bytes.data ( ), file.bytes.count ( ), made, why ) && why.find ( "such as smoke" ) > 0 && why.find ( "(ball)" ) > 0, why.get ( ) );
	how = volumes_recipe ( );
	how.version = 220;
	volumes_file ( how, file );
	report.expect ( !models::volume_read ( file.bytes.data ( ), file.bytes.count ( ), made, why ) && why.find ( "version 220" ) > 0, why.get ( ) );
	report.expect ( !models::volume_read ( file.bytes.data ( ), 5, made, why ) && !why.empty ( ), why.get ( ) );
	report.expect ( !models::volume_read ( reinterpret_cast < const uint8_t* > ( "not a volume at all" ), 19, made, why ) && why == "it is not an OpenVDB file", why.get ( ) );

}

void tests::volumes_survive_damage ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 331 );
	volumes_packer files [ 4 ];
	int32_t opened = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		volumes_recipe how;

		how.packing = i == 0 ? GRIDS_MASKED : i == 1 ? GRIDS_MASKED | GRIDS_ZIPPED : GRIDS_MASKED | GRIDS_CHUNKED;
		how.halved = i == 3;
		volumes_file ( how, files [ i ] );

	}

	for ( int32_t round = 0; round < VOLUMES_TESTS_ROUNDS; round++ ) {

		stock::list < uint8_t > bytes = files [ round % 4 ].bytes;
		models::model made;
		stock::text why;
		int32_t size = bytes.count ( );
		bool early = stock::random_below ( dice, 2 ) == 0;

		for ( uint32_t i = 0; i <= stock::random_below ( dice, 6 ); i++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( early ? 1200 : size ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( dice, 256 ) );

		if ( stock::random_below ( dice, 4 ) == 0 )
			size = static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( size ) ) );

		bool fine = models::volume_read ( bytes.data ( ), size, made, why );

		opened += fine ? 1 : 0;

		if ( !report.expect ( fine ? models::model_valid ( made, why ) : !why.empty ( ) && made.vertices.empty ( ), why.get ( ) ) )
			return;

	}

	report.expect ( opened > 0 && opened < VOLUMES_TESTS_ROUNDS, "some still open and some do not" );

}

void tests::volumes_tests ( suite& into ) {

	into.add ( "volumes_become_models", volumes_become_models );
	into.add ( "volumes_are_read_in_every_packing", volumes_are_read_in_every_packing );
	into.add ( "volumes_say_what_they_hold", volumes_say_what_they_hold );
	into.add ( "volumes_survive_damage", volumes_survive_damage );

}