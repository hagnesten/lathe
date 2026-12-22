#include "tests/unpacking_tests/unpacking_tests.h"
#include "tests/models_tests/models_tests.h"
#include "models/gltf/gltf.h"
#include "models/unpacking/unpacking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::unpacking_plane ( const uint8_t* plane, int32_t room, int32_t control, bool newer, stock::list < uint8_t >& out ) {

	const int32_t widths [ 3 ] [ 4 ] = { { 0, 1, 2, 4 }, { 1, 2, 4, 8 }, { 0, 2, 4, 8 } };
	const int32_t* choices = widths [ newer ? control : 2 ];
	int32_t groups = room / UNPACK_GROUP;
	int32_t heads = out.count ( );

	for ( int32_t i = 0; i < ( groups + 3 ) / 4; i++ )
		out.push ( 0 );

	for ( int32_t g = 0; g < groups; g++ ) {

		const uint8_t* from = plane + g * UNPACK_GROUP;
		int32_t best = -1;
		int32_t least = 1000;

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t cost = choices [ c ] * 2;

			for ( int32_t i = 0; i < UNPACK_GROUP; i++ )
				cost += choices [ c ] == 0 && from [ i ] ? 1000 : choices [ c ] > 0 && choices [ c ] < 8 && from [ i ] >= ( 1 << choices [ c ] ) - 1 ? 1 : 0;

			if ( cost < least ) {

				least = cost;
				best = c;

			}

		}

		int32_t width = choices [ best ];
		int32_t most = ( 1 << width ) - 1;
		int32_t packed = out.count ( );

		out [ heads + g / 4 ] = static_cast < uint8_t > ( out [ heads + g / 4 ] | best << ( g % 4 * 2 ) );

		for ( int32_t i = 0; i < width * 2; i++ )
			out.push ( 0 );

		for ( int32_t i = 0; i < UNPACK_GROUP && width > 0; i++ ) {

			int32_t shift = width == 1 ? i % 8 : 8 - width - i * width % 8;
			uint8_t& into = out [ packed + i * width / 8 ];

			into = static_cast < uint8_t > ( into | stock::min ( static_cast < int32_t > ( from [ i ] ), most ) << shift );

			if ( width < 8 && from [ i ] >= most )
				out.push ( from [ i ] );

		}

	}

}

void tests::unpacking_pack ( const stock::list < uint8_t >& raw, int32_t stride, bool newer, stock::list < uint8_t >& out ) {

	int32_t count = raw.count ( ) / stride;
	int32_t most = stock::min ( ( UNPACK_BLOCK_BYTES / stride ) & ~15, UNPACK_BLOCK_ELEMENTS );
	stock::list < uint8_t > planes;

	out.clear ( );
	out.push ( newer ? UNPACK_ATTRIBUTES_NEW : UNPACK_ATTRIBUTES_OLD );

	for ( int32_t done = 0; done < count; done += most ) {

		int32_t here = stock::min ( count - done, most );
		int32_t room = ( here + 15 ) & ~15;
		int32_t controls = out.count ( );

		planes.clear ( );
		planes.fill ( room * stride, 0 );

		for ( int32_t i = 0; i < here; i++ ) {

			const uint8_t* now = raw.data ( ) + ( done + i ) * stride;
			const uint8_t* before = done + i > 0 ? now - stride : now;

			for ( int32_t c = 0; c < stride / 4; c++ ) {

				int32_t mode = newer ? c % 3 : 0;
				uint32_t a = 0;
				uint32_t b = 0;

				stock::bytes_copy ( &a, before + c * 4, 4 );
				stock::bytes_copy ( &b, now + c * 4, 4 );

				uint32_t made = 0;

				if ( mode == 2 ) {

					made = a ^ b;
					made = made << 5 | made >> 27;

				}

				for ( int32_t k = 0; mode == 1 && k < 2; k++ ) {

					uint32_t v = ( ( b >> ( k * 16 ) ) - ( a >> ( k * 16 ) ) ) & 0xFFFF;

					made |= ( ( v & 0x8000 ? ~( v << 1 ) : v << 1 ) & 0xFFFF ) << ( k * 16 );

				}

				for ( int32_t k = 0; mode == 0 && k < 4; k++ ) {

					uint32_t v = ( ( b >> ( k * 8 ) ) - ( a >> ( k * 8 ) ) ) & 0xFF;

					made |= ( ( v & 0x80 ? ~( v << 1 ) : v << 1 ) & 0xFF ) << ( k * 8 );

				}

				for ( int32_t k = 0; k < 4; k++ )
					planes [ ( c * 4 + k ) * room + i ] = static_cast < uint8_t > ( made >> ( k * 8 ) );

			}

		}

		for ( int32_t c = 0; newer && c < stride / 4; c++ )
			out.push ( 0 );

		for ( int32_t b = 0; b < stride; b++ ) {

			const uint8_t* plane = planes.data ( ) + b * room;
			bool still = true;

			for ( int32_t i = 0; i < room; i++ )
				still = still && plane [ i ] == 0;

			int32_t control = !newer ? 0 : still ? 2 : ( b + done / most ) % 3 == 2 ? 3 : ( b + done / most ) % 3;

			if ( newer )
				out [ controls + b / 4 ] = static_cast < uint8_t > ( out [ controls + b / 4 ] | control << ( b % 4 * 2 ) );

			if ( control == 3 )
				out.add ( plane, here );
			else if ( control < 2 )
				unpacking_plane ( plane, room, control, newer, out );

		}

	}

	for ( int32_t i = stride + ( newer ? stride / 4 : 0 ); i < ( newer ? UNPACK_TAIL_NEW : UNPACK_TAIL_OLD ); i++ )
		out.push ( 0 );

	out.add ( raw.data ( ), stride );

	for ( int32_t c = 0; newer && c < stride / 4; c++ )
		out.push ( static_cast < uint8_t > ( c % 3 == 2 ? 0x52 : c % 3 ) );

}

void tests::unpacking_reads_attributes ( check& report ) {

	const int32_t strides [ ] = { 4, 12, 16, 64, 256 };
	const int32_t counts [ ] = { 1, 16, 45, 700 };
	stock::random_state dice = stock::random_seeded ( 71 );

	for ( int32_t newer = 0; newer < 2; newer++ ) {

		bool same = true;
		bool cut = true;

		for ( int32_t stride : strides ) {

			for ( int32_t count : counts ) {

				stock::list < uint8_t > raw;
				stock::list < uint8_t > packed;
				stock::list < uint8_t > got;

				for ( int32_t i = 0; i < count * stride; i++ ) {

					int32_t rough = i / stride / 40 % 4;
					int32_t step = rough == 0 ? 0 : rough == 1 ? stock::random_range ( dice, 0, 2 ) - 1 : rough == 2 ? stock::random_range ( dice, 0, 11 ) - 6 : stock::random_range ( dice, 0, 255 );

					raw.push ( static_cast < uint8_t > ( ( i < stride ? stock::random_range ( dice, 0, 255 ) : raw [ i - stride ] ) + step ) );

				}

				unpacking_pack ( raw, stride, newer == 1, packed );
				got.fill ( raw.count ( ), 7 );
				same = same && models::unpack_attributes ( packed.data ( ), packed.count ( ), count, stride, got.data ( ) ) && stock::bytes_equal ( raw.data ( ), got.data ( ), raw.count ( ) );
				cut = cut && !models::unpack_attributes ( packed.data ( ), packed.count ( ) - 1, count, stride, got.data ( ) );

			}

		}

		report.expect ( same, newer ? "attributes in the newer form come back byte for byte, whatever their stride and count" : "attributes in the first form come back byte for byte, whatever their stride and count" );
		report.expect ( cut, "and a stream a byte short is refused" );

	}

}

void tests::unpacking_reads_triangles_and_sequences ( check& report ) {

	const uint8_t triangles [ ] = { 0xE1, 0xF0, 0x10, 0x00, 0x03, 0x0E, 0x0D, 0x0F, 0xFE, 0xFF, 0xFE, 0x0A, 0x1F, 0x03, 0x21, 0x0E, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	const uint16_t corners [ ] = { 0, 1, 2, 2, 1, 3, 2, 3, 4, 2, 4, 1, 2, 1, 1, 2, 1, 0, 2, 0, 5, 5, 5, 3, 10, 5, 3, 0, 1, 2 };
	const uint8_t sequence [ ] = { 0xD1, 20, 0x91, 0x03, 4, 3, 0, 0, 0, 0 };
	const uint32_t values [ ] = { 5, 100, 6, 99 };
	uint16_t got [ 30 ] = { };
	uint32_t numbers [ 4 ] = { };

	report.expect ( models::unpack_triangles ( triangles, sizeof ( triangles ), 30, 2, reinterpret_cast < uint8_t* > ( got ) ) && stock::bytes_equal ( got, corners, sizeof ( corners ) ), "triangles come back through every way of naming a corner" );
	report.expect ( !models::unpack_triangles ( triangles, sizeof ( triangles ) - 1, 30, 2, reinterpret_cast < uint8_t* > ( got ) ) && !models::unpack_triangles ( triangles, sizeof ( triangles ), 29, 2, reinterpret_cast < uint8_t* > ( got ) ), "a short stream and a count that is not whole triangles are refused" );
	report.expect ( models::unpack_sequence ( sequence, sizeof ( sequence ), 4, 4, reinterpret_cast < uint8_t* > ( numbers ) ) && stock::bytes_equal ( numbers, values, sizeof ( values ) ), "a sequence follows two running values" );
	report.expect ( !models::unpack_sequence ( sequence, sizeof ( sequence ), 5, 4, reinterpret_cast < uint8_t* > ( numbers ) ) && !models::unpack_sequence ( sequence, sizeof ( sequence ), 3, 4, reinterpret_cast < uint8_t* > ( numbers ) ), "and must hold as many as it says" );

}

void tests::unpacking_turns_filters_back ( check& report ) {

	uint8_t ways [ 12 ] = { 63, 0, 63, 9, 0, 0, 63, 1, static_cast < uint8_t > ( -63 ), static_cast < uint8_t > ( -63 ), 63, 2 };
	int16_t turn [ 4 ] = { 0, 0, 0, 0x7FFD };
	int32_t grown [ 2 ] = { static_cast < int32_t > ( 0xFE000003u ), static_cast < int32_t > ( 0x01FFFFFDu ) };
	uint8_t color [ 4 ] = { 100, 10, 5, 255 };
	float numbers [ 2 ] = { };

	models::unpack_filtered ( models::unpack_filter::OCTAHEDRAL, 3, 4, ways );
	report.expect ( ways [ 0 ] == 127 && ways [ 1 ] == 0 && ways [ 2 ] == 0 && ways [ 3 ] == 9 && ways [ 6 ] == 127 && ways [ 8 ] == 0 && ways [ 9 ] == 0 && static_cast < int8_t > ( ways [ 10 ] ) == -127, "directions folded onto a square are unfolded" );
	models::unpack_filtered ( models::unpack_filter::QUATERNION, 1, 8, reinterpret_cast < uint8_t* > ( turn ) );
	report.expect ( turn [ 0 ] == 0 && turn [ 1 ] == 32767 && turn [ 2 ] == 0 && turn [ 3 ] == 0, "a turn gets its largest part back, in its place" );
	models::unpack_filtered ( models::unpack_filter::EXPONENTIAL, 2, 4, reinterpret_cast < uint8_t* > ( grown ) );
	stock::bytes_copy ( numbers, grown, 8 );
	report.expect ( numbers [ 0 ] == 0.75f && numbers [ 1 ] == -6.0f, "numbers with a power are multiplied out" );
	models::unpack_filtered ( models::unpack_filter::COLOR, 1, 4, color );
	report.expect ( color [ 0 ] == 105 && color [ 1 ] == 105 && color [ 2 ] == 85 && color [ 3 ] == 255, "and colors leave their lightness and tints" );

}

void tests::unpacking_gltf ( stock::list < uint8_t >& file ) {

	const int16_t corners [ ] = { 0, 0, 0, 0, 32767, 0, 0, 0, 0, -32767, 0, 0 };
	const float places [ ] = { 0.25f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f };
	const uint8_t triangle [ ] = { UNPACK_TRIANGLES, 0xF0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	const int16_t moved [ ] = { 0, 32767, 0, 0 };
	stock::list < uint8_t > raw;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > binary;
	int32_t starts [ 4 ] = { };

	raw.add ( reinterpret_cast < const uint8_t* > ( corners ), sizeof ( corners ) );
	unpacking_pack ( raw, 8, false, packed );
	binary.add ( packed.data ( ), packed.count ( ) );
	starts [ 0 ] = binary.count ( );
	raw.clear ( );
	raw.add ( reinterpret_cast < const uint8_t* > ( places ), sizeof ( places ) );
	unpacking_pack ( raw, 8, true, packed );
	binary.add ( packed.data ( ), packed.count ( ) );
	starts [ 1 ] = binary.count ( );
	binary.add ( triangle, 18 );
	starts [ 2 ] = binary.count ( );
	binary.push ( 2 );

	while ( binary.count ( ) % 4 )
		binary.push ( 0 );

	starts [ 3 ] = binary.count ( );
	binary.add ( reinterpret_cast < const uint8_t* > ( moved ), 8 );

	stock::writer json;

	json.add ( "{\"asset\":{\"version\":\"2.0\"},\"extensionsRequired\":[\"KHR_mesh_quantization\",\"EXT_meshopt_compression\",\"KHR_materials_unlit\",\"KHR_texture_basisu\"],\"buffers\":[{\"byteLength\":" ).number ( binary.count ( ) );
	json.add ( "},{\"byteLength\":54,\"extensions\":{\"EXT_meshopt_compression\":{\"fallback\":true}}}],\"bufferViews\":[{\"buffer\":1,\"byteLength\":24,\"byteStride\":8,\"extensions\":{\"EXT_meshopt_compression\":{\"buffer\":0,\"byteLength\":" ).number ( starts [ 0 ] );
	json.add ( ",\"byteStride\":8,\"count\":3,\"mode\":\"ATTRIBUTES\"}}},{\"buffer\":1,\"byteOffset\":24,\"byteLength\":24,\"byteStride\":8,\"extensions\":{\"KHR_meshopt_compression\":{\"buffer\":0,\"byteOffset\":" ).number ( starts [ 0 ] ).add ( ",\"byteLength\":" ).number ( starts [ 1 ] - starts [ 0 ] );
	json.add ( ",\"byteStride\":8,\"count\":3,\"mode\":\"ATTRIBUTES\"}}},{\"buffer\":1,\"byteOffset\":48,\"byteLength\":6,\"extensions\":{\"EXT_meshopt_compression\":{\"buffer\":0,\"byteOffset\":" ).number ( starts [ 1 ] );
	json.add ( ",\"byteLength\":18,\"byteStride\":2,\"count\":3,\"mode\":\"TRIANGLES\"}}},{\"buffer\":0,\"byteOffset\":" ).number ( starts [ 2 ] ).add ( ",\"byteLength\":1},{\"buffer\":0,\"byteOffset\":" ).number ( starts [ 3 ] ).add ( ",\"byteLength\":8}]," );
	json.add ( "\"accessors\":[{\"bufferView\":0,\"componentType\":5122,\"normalized\":true,\"count\":3,\"type\":\"VEC3\",\"sparse\":{\"count\":1,\"indices\":{\"bufferView\":3,\"componentType\":5121},\"values\":{\"bufferView\":4}}},{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"},{\"bufferView\":2,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}]," );
	json.add ( "\"textures\":[{\"extensions\":{\"KHR_texture_basisu\":{\"source\":0}}}],\"images\":[{\"uri\":\"data:image/png;base64,AAAA\"}],\"materials\":[{\"occlusionTexture\":{\"index\":0},\"normalTexture\":{\"index\":0,\"extensions\":{\"KHR_texture_transform\":{\"texCoord\":1,\"rotation\":1.5707963267948966,\"offset\":[0.5,0],\"scale\":[2,1]}}}}]," );
	json.add ( "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_1\":1},\"indices\":2,\"material\":0}]}],\"nodes\":[{\"mesh\":0,\"scale\":[3,3,3]}]}" );
	models_glb ( stock::text ( json.get ( ), json.size ( ) ), binary, file );

}

void tests::unpacking_reads_a_packed_gltf ( check& report ) {

	stock::list < uint8_t > file;
	models::model made;
	stock::text why;

	unpacking_gltf ( file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ) && made.vertices.count ( ) == 3 && made.indices.count ( ) == 3 && made.parts.count ( ) == 1, why.empty ( ) ? "a packed glTF is read" : why.get ( ) ) )
		return;

	report.expect ( stock::abs ( made.vertices [ 1 ].position [ 0 ] - 3.0f ) < 0.0001f && made.indices [ 2 ] == 2, "positions in shorts are unpacked and scaled by their node" );
	report.expect ( stock::abs ( made.vertices [ 2 ].position [ 1 ] - 3.0f ) < 0.0001f, "a sparse accessor changes the point it names" );
	report.expect ( stock::abs ( made.vertices [ 0 ].uv [ 0 ] - 1.0f ) < 0.0001f && stock::abs ( made.vertices [ 0 ].uv [ 1 ] + 0.5f ) < 0.0001f, "texture places come from the set the material names, scaled, turned and moved" );
	report.expect ( made.parts [ 0 ].bumps >= 0 && made.parts [ 0 ].shade_image < 0, "a texture that names only its Basis picture is found, and one laid out by another set is left out" );

	const char* needy = "{\"asset\":{\"version\":\"2.0\"},\"extensionsRequired\":[\"ACME_magic\"]}";

	report.expect ( !models::gltf_read ( reinterpret_cast < const uint8_t* > ( needy ), stock::length ( needy ), stock::text ( ), made, why ) && why.find ( "ACME_magic" ) >= 0, "a file that needs what Lathe does not read is refused by name" );

}

void tests::unpacking_survives_damage ( check& report ) {

	stock::list < uint8_t > whole;
	stock::list < uint8_t > file;
	stock::random_state dice = stock::random_seeded ( 9 );
	int32_t read = 0;

	unpacking_gltf ( whole );

	for ( int32_t i = 0; i < UNPACKING_TESTS_FUZZ; i++ ) {

		models::model made;
		stock::text why;

		file = whole;

		for ( int32_t k = 0; k <= i % 4; k++ )
			file [ 12 + stock::random_range ( dice, 0, file.count ( ) - 13 ) ] = static_cast < uint8_t > ( i % 2 ? stock::random_range ( dice, 0, 255 ) : '0' + stock::random_range ( dice, 0, 9 ) );

		read += models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ) ? 1 : 0;

	}

	report.expect ( read > 0 && read < UNPACKING_TESTS_FUZZ, "damaged files are read or refused, never more" );

	for ( int32_t i = 0; i < UNPACKING_TESTS_FUZZ; i++ ) {

		stock::list < uint8_t > noise;
		stock::list < uint8_t > out;
		int32_t kind = i % 4;
		int32_t count = 3 * ( 1 + stock::random_range ( dice, 0, 19 ) );

		noise.push ( kind == 0 ? UNPACK_ATTRIBUTES_OLD : kind == 1 ? UNPACK_ATTRIBUTES_NEW : kind == 2 ? UNPACK_TRIANGLES : UNPACK_SEQUENCE );

		for ( int32_t k = stock::random_range ( dice, 0, 399 ); k > 0; k-- )
			noise.push ( static_cast < uint8_t > ( stock::random_range ( dice, 0, i % 3 ? 255 : 3 ) ) );

		out.fill ( count * 16, 0 );

		if ( kind < 2 )
			read += models::unpack_attributes ( noise.data ( ), noise.count ( ), count, 16, out.data ( ) );
		else if ( kind == 2 )
			read += models::unpack_triangles ( noise.data ( ), noise.count ( ), count, 4, out.data ( ) );
		else
			read += models::unpack_sequence ( noise.data ( ), noise.count ( ), count, 4, out.data ( ) );

		for ( int32_t f = 0; f < 5; f++ )
			models::unpack_filtered ( static_cast < models::unpack_filter > ( f ), count, 8, out.data ( ) );

	}

	report.expect ( read > 0, "and so are streams of noise" );

}

void tests::unpacking_tests ( suite& into ) {

	into.add ( "unpacking_reads_attributes", unpacking_reads_attributes );
	into.add ( "unpacking_reads_triangles_and_sequences", unpacking_reads_triangles_and_sequences );
	into.add ( "unpacking_turns_filters_back", unpacking_turns_filters_back );
	into.add ( "unpacking_reads_a_packed_gltf", unpacking_reads_a_packed_gltf );
	into.add ( "unpacking_survives_damage", unpacking_survives_damage );

}