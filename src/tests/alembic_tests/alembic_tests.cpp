#include "tests/alembic_tests/alembic_tests.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::abc_natural ( stock::list < uint8_t >& to, uint64_t value, int32_t width ) {

	for ( int32_t i = 0; i < width; i++ )
		to.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::abc_letters ( stock::list < uint8_t >& to, const char* letters, int32_t width ) {

	int32_t size = stock::length ( letters );

	abc_natural ( to, static_cast < uint64_t > ( size ), width );
	to.add ( reinterpret_cast < const uint8_t* > ( letters ), size );

}

uint64_t tests::abc_data ( abc_out& to, const void* from, int32_t size, bool keyed ) {

	uint64_t at = static_cast < uint64_t > ( to.bytes.count ( ) );

	abc_natural ( to.bytes, static_cast < uint64_t > ( size + ( keyed ? ARCHIVE_KEY : 0 ) ), 8 );

	for ( int32_t i = 0; keyed && i < ARCHIVE_KEY; i++ )
		to.bytes.push ( 0xEE );

	to.bytes.add ( static_cast < const uint8_t* > ( from ), size );

	return at | ARCHIVE_DATA;

}

uint64_t tests::abc_group ( abc_out& to, const uint64_t* parts, int32_t count ) {

	uint64_t at = static_cast < uint64_t > ( to.bytes.count ( ) );

	abc_natural ( to.bytes, static_cast < uint64_t > ( count ), 8 );

	for ( int32_t i = 0; i < count; i++ )
		abc_natural ( to.bytes, parts [ i ], 8 );

	return at;

}

uint64_t tests::abc_values ( abc_out& to, const abc_value* values, int32_t count ) {

	stock::list < uint8_t > heads;
	stock::list < uint64_t > parts;

	for ( int32_t i = 0; i < count; i++ ) {

		const abc_value& one = values [ i ];
		int32_t width = one.samples > 255 ? 2 : 1;
		uint32_t info = static_cast < uint32_t > ( one.kind ) | ( width == 2 ? 4u : 0u ) | static_cast < uint32_t > ( one.pod ) << 4 | static_cast < uint32_t > ( one.extent ) << 12 | 0xFF00000u;

		if ( one.kind != 0 )
			info |= 0x300u;

		abc_natural ( heads, info, 4 );

		if ( one.kind != 0 ) {

			abc_natural ( heads, static_cast < uint64_t > ( one.samples ), width );
			abc_natural ( heads, static_cast < uint64_t > ( one.first ), width );
			abc_natural ( heads, static_cast < uint64_t > ( one.last ), width );
			abc_natural ( heads, 1, width );

		}

		abc_letters ( heads, one.name, width );
		abc_letters ( heads, one.notes, width );
		parts.push ( one.group );

	}

	parts.push ( abc_data ( to, heads.data ( ), heads.count ( ), false ) );

	return abc_group ( to, parts.data ( ), parts.count ( ) );

}

uint64_t tests::abc_object ( abc_out& to, uint64_t values, const abc_child* children, int32_t count ) {

	stock::list < uint8_t > heads;
	stock::list < uint64_t > parts;

	parts.push ( values );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::text notes = stock::writer ( ).add ( "schema=" ).add ( children [ i ].schema ).add ( ";schemaObjTitle=x" ).take ( );

		abc_letters ( heads, children [ i ].name, 4 );
		heads.push ( 0xFF );
		abc_letters ( heads, notes.get ( ), 4 );
		parts.push ( children [ i ].group );

	}

	for ( int32_t i = 0; i < ARCHIVE_HASHES; i++ )
		heads.push ( 0 );

	parts.push ( abc_data ( to, heads.data ( ), heads.count ( ), false ) );

	return abc_group ( to, parts.data ( ), parts.count ( ) );

}

uint64_t tests::abc_array ( abc_out& to, const void* from, int32_t size, int32_t samples ) {

	stock::list < uint64_t > parts;

	for ( int32_t i = 0; i < samples; i++ ) {

		parts.push ( abc_data ( to, static_cast < const uint8_t* > ( from ) + i * size, size, true ) );
		parts.push ( ARCHIVE_DATA );

	}

	return abc_group ( to, parts.data ( ), parts.count ( ) );

}

void tests::abc_flag ( abc_out& to, int32_t frames, bool changing ) {

	const uint8_t steps [ 3 ] = { 0x10, 0x50, 0x00 };
	const int32_t counts [ 2 ] = { 4, 3 };
	const int32_t corners [ 7 ] = { 3, 2, 1, 0, 4, 2, 3 };
	const float normals [ 6 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f };
	const int32_t normal_of [ 7 ] = { 0, 0, 0, 0, 1, 1, 1 };
	const float uvs [ 10 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.5f, 0.0f, 0.5f, 0.5f, 1.0f };
	const int32_t red [ 1 ] = { 1 };
	stock::list < float > places;
	stock::list < double > moves;
	stock::list < uint64_t > samples;

	to.bytes.resize ( ARCHIVE_HEAD );

	for ( int32_t f = 0; f < frames; f++ ) {

		const float bent = static_cast < float > ( f * f );
		const float one [ 15 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, bent, 0.0f, 1.0f, bent, 0.5f, 2.0f, bent * 2.0f };
		const double placed [ 7 ] = { 10.0, static_cast < double > ( f ), 0.0, 90.0 * ( f > 0 ? 1.0 : 0.0 ), 2.0, 2.0, 2.0 };

		places.add ( one, 15 );
		moves.add ( placed, 7 );

	}

	for ( int32_t f = 0; f < frames; f++ )
		samples.push ( abc_data ( to, moves.data ( ) + f * 7, 56, true ) );

	uint64_t steps_at = abc_data ( to, steps, 3, true );
	abc_value placing [ 2 ];

	placing [ 0 ] = { ".ops", "", abc_group ( to, &steps_at, 1 ), 1, 1, 3, frames, 0, 0 };
	placing [ 1 ] = { ".vals", "", abc_group ( to, samples.data ( ), frames ), 1, 11, 7, frames, 1, frames - 1 };

	abc_value placed = { ".xform", "schema=AbcGeom_Xform_v3", abc_values ( to, placing, 2 ) };
	abc_value facing [ 2 ];
	abc_value spread [ 2 ];

	facing [ 0 ] = { ".vals", "", abc_array ( to, normals, 24, 1 ), 2, 10, 3, frames, 0, 0 };
	facing [ 1 ] = { ".indices", "", abc_array ( to, normal_of, 28, 1 ), 2, 5, 1, frames, 0, 0 };
	spread [ 0 ] = { ".vals", "", abc_array ( to, uvs, 40, 1 ), 2, 10, 2, frames, 0, 0 };
	spread [ 1 ] = { ".indices", "", abc_array ( to, corners, 28, 1 ), 2, 5, 1, frames, 0, 0 };

	abc_value shape [ 5 ];

	shape [ 0 ] = { "P", "geoScope=vtx", abc_array ( to, places.data ( ), 60, frames ), 2, 10, 3, frames, 1, frames - 1 };
	shape [ 1 ] = { ".faceIndices", "", changing ? abc_array ( to, corners, 0, frames ) : abc_array ( to, corners, 28, 1 ), 2, 6, 1, frames, changing ? 1 : 0, changing ? frames - 1 : 0 };
	shape [ 2 ] = { ".faceCounts", "", abc_array ( to, counts, 8, 1 ), 2, 6, 1, frames, 0, 0 };
	shape [ 3 ] = { "N", "geoScope=fvr;podName=float32_t", abc_values ( to, facing, 2 ) };
	shape [ 4 ] = { "uv", "geoScope=fvr", abc_values ( to, spread, 2 ) };

	if ( changing )
		shape [ 1 ].group = abc_array ( to, corners, 28, 1 );

	abc_value geometry = { ".geom", "schema=AbcGeom_PolyMesh_v1", abc_values ( to, shape, 5 ) };
	abc_value faces = { ".faces", "", abc_array ( to, red, 4, 1 ), 2, 6, 1, 1, 0, 0 };
	abc_value group = { ".faceset", "schema=AbcGeom_FaceSet_v1", abc_values ( to, &faces, 1 ) };
	abc_child look = { "Red", "AbcGeom_FaceSet_v1", abc_object ( to, abc_values ( to, &group, 1 ), nullptr, 0 ) };
	abc_child flag = { "Cloth", "AbcGeom_PolyMesh_v1", abc_object ( to, abc_values ( to, &geometry, 1 ), &look, 1 ) };
	abc_child pole = { "Pole", "AbcGeom_Xform_v3", abc_object ( to, abc_values ( to, &placed, 1 ), &flag, 1 ) };

	abc_finish ( to, abc_object ( to, abc_values ( to, nullptr, 0 ), &pole, 1 ), frames );

}

void tests::abc_finish ( abc_out& to, uint64_t top, int32_t frames ) {

	const uint8_t version [ 4 ] = { };
	stock::list < uint8_t > times;

	abc_natural ( times, 1, 4 );
	abc_natural ( times, stock::double_bits ( 1.0 ), 8 );
	abc_natural ( times, 1, 4 );
	abc_natural ( times, stock::double_bits ( 0.0 ), 8 );
	abc_natural ( times, static_cast < uint64_t > ( frames ), 4 );
	abc_natural ( times, stock::double_bits ( 0.5 ), 8 );
	abc_natural ( times, 1, 4 );
	abc_natural ( times, stock::double_bits ( 4.0 ), 8 );

	const uint64_t parts [ 6 ] = { abc_data ( to, version, 4, false ), abc_data ( to, version, 4, false ), top, ARCHIVE_DATA, abc_data ( to, times.data ( ), times.count ( ), false ), ARCHIVE_DATA };
	uint64_t root = abc_group ( to, parts, 6 );
	const uint8_t head [ 8 ] = { 'O', 'g', 'a', 'w', 'a', 0xFF, 0, 1 };

	for ( int32_t i = 0; i < 8; i++ ) {

		to.bytes [ i ] = head [ i ];
		to.bytes [ 8 + i ] = static_cast < uint8_t > ( root >> ( i * 8 ) );

	}

}

void tests::alembic_moves_as_it_was_baked ( check& report ) {

	abc_out file;
	models::model shape;
	stock::text why;
	stock::list < stock::matrix4 > deltas;
	stock::list < float > weights;
	float worst = 0.0f;

	abc_flag ( file, 4, false );

	if ( !report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why ), why.empty ( ) ? "it is read" : why.get ( ) ) )
		return;

	if ( !report.expect ( shape.nodes.count ( ) == 2 && shape.nodes [ 0 ].name == "Pole" && shape.nodes [ 1 ].name == "Cloth" && shape.clips.count ( ) == 1 && stock::abs ( shape.clips [ 0 ].length - 1.5f ) < 0.0001f && shape.morphs.count ( ) == 3, "objects, one clip from zero, and a shape for each frame after the first" ) )
		return;

	for ( int32_t f = 0; f < 4; f++ ) {

		float time = static_cast < float > ( f ) * 0.5f;
		float bent = static_cast < float > ( f * f );
		const float places [ 5 ] [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, bent }, { 0.0f, 1.0f, bent }, { 0.5f, 2.0f, bent * 2.0f } };

		models::model_pose ( shape.nodes, &shape.clips [ 0 ], time, deltas );
		models::model_weights ( shape.nodes, &shape.clips [ 0 ], time, weights );

		for ( int32_t v = 0; v < shape.vertices.count ( ); v++ ) {

			stock::vector3 at = { shape.vertices [ v ].position [ 0 ], shape.vertices [ v ].position [ 1 ], shape.vertices [ v ].position [ 2 ] };
			float nearest = 1.0e9f;

			for ( const models::model_morph& one : shape.morphs )
				at = at + stock::vector3 { one.positions [ v * 3 ], one.positions [ v * 3 + 1 ], one.positions [ v * 3 + 2 ] } * weights [ one.target ];

			at = stock::transform_point ( deltas [ 1 ], at );

			for ( const float* place : places ) {

				stock::vector3 wanted = f == 0 ? stock::vector3 { place [ 0 ] * 2.0f, place [ 1 ] * 2.0f, place [ 2 ] * 2.0f } : stock::vector3 { place [ 2 ] * 2.0f, place [ 1 ] * 2.0f, place [ 0 ] * -2.0f };

				nearest = stock::min ( nearest, stock::length ( at - wanted - stock::vector3 { 10.0f, static_cast < float > ( f ), 0.0f } ) );

			}

			worst = stock::max ( worst, nearest );

		}

	}

	report.expect ( worst < 0.00002f, stock::writer ( ).add ( "in every frame each point is where it was baked, off by " ).fixed ( worst, 7 ).take ( ).get ( ) );

}

void tests::alembic_keeps_faces_places_and_looks ( check& report ) {

	abc_out file;
	models::model shape;
	stock::text why;

	abc_flag ( file, 1, false );

	if ( !report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why ), why.empty ( ) ? "it is read" : why.get ( ) ) )
		return;

	report.expect ( shape.clips.empty ( ) && shape.morphs.empty ( ) && shape.indices.count ( ) == 9 && shape.parts.count ( ) == 2, "a still file has no clip" );
	report.expect ( shape.parts.count ( ) == 2 && shape.parts [ 0 ].material.empty ( ) && shape.parts [ 0 ].index_count == 6 && shape.parts [ 1 ].material == "Red" && shape.parts [ 1 ].index_count == 3, "a group of faces is a material" );

	bool out = true;
	bool placed = true;

	for ( int32_t i = 0; i + 2 < shape.indices.count ( ); i += 3 ) {

		const models::model_vertex& a = shape.vertices [ static_cast < int32_t > ( shape.indices [ i ] ) ];
		const models::model_vertex& b = shape.vertices [ static_cast < int32_t > ( shape.indices [ i + 1 ] ) ];
		const models::model_vertex& c = shape.vertices [ static_cast < int32_t > ( shape.indices [ i + 2 ] ) ];
		float across = ( b.position [ 0 ] - a.position [ 0 ] ) * ( c.position [ 1 ] - a.position [ 1 ] ) - ( b.position [ 1 ] - a.position [ 1 ] ) * ( c.position [ 0 ] - a.position [ 0 ] );

		out = out && across > 0.0f && a.normal [ i < 6 ? 2 : 1 ] > 0.99f;

	}

	for ( const models::model_vertex& one : shape.vertices )
		placed = placed && stock::abs ( one.uv [ 0 ] - ( one.position [ 0 ] - 10.0f ) * 0.5f ) < 0.0001f && stock::abs ( one.uv [ 1 ] - ( 1.0f - one.position [ 1 ] * 0.25f ) ) < 0.0001f;

	report.expect ( out, "faces look the way they did, with the normals of their corners" );
	report.expect ( placed, "texture places stay on their corners" );

}

void tests::alembic_thins_long_takes ( check& report ) {

	abc_out file;
	models::model shape;
	stock::text why;
	int32_t widest = 0;

	abc_flag ( file, 600, false );

	if ( !report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why ), why.empty ( ) ? "600 frames are read" : why.get ( ) ) )
		return;

	for ( const models::model_channel& one : shape.clips [ 0 ].channels )
		if ( one.path == MODEL_WEIGHTS )
			for ( int32_t i = 1; i < one.times.count ( ); i++ )
				widest = stock::max ( widest, stock::round_to_int32 ( ( one.times [ i ] - one.times [ i - 1 ] ) * 2.0f ) );

	report.expect ( shape.morphs.count ( ) == ALEMBIC_FRAMES_MOST - 1 && widest == 3 && stock::abs ( shape.clips [ 0 ].length - 299.5f ) < 0.001f, "a long take keeps its length and 256 frames spread over it" );

	abc_out other;

	abc_flag ( other, 3, true );
	report.expect ( models::alembic_read ( other.bytes.data ( ), other.bytes.count ( ), shape, why ) && shape.morphs.empty ( ) && shape.clips.count ( ) == 1, "a mesh whose faces change stands still, and its object still moves" );

}

void tests::alembic_says_why_not ( check& report ) {

	abc_out file;
	models::model shape;
	stock::text why;
	const char* older = "\x89HDF\r\n\x1A\n        ";

	bool read = models::alembic_read ( reinterpret_cast < const uint8_t* > ( older ), 16, shape, why );

	report.expect ( !read && why == "it is of a newer HDF5 version than Lathe reads", why.get ( ) );
	read = models::alembic_read ( reinterpret_cast < const uint8_t* > ( older ), 0, shape, why );
	report.expect ( !read && why == "it is no Alembic file", why.get ( ) );
	abc_flag ( file, 2, false );
	file.bytes [ 5 ] = 0;
	read = models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why );
	report.expect ( !read && why.find ( "never finished" ) > 0, why.get ( ) );

}

void tests::alembic_survives_damage ( check& report ) {

	abc_out file;
	stock::random_state dice = stock::random_seeded ( 0xABCull );
	int32_t refused = 0;
	bool fine = true;

	abc_flag ( file, 5, false );

	for ( int32_t round = 0; round < ALEMBIC_TESTS_DAMAGED; round++ ) {

		stock::list < uint8_t > bytes = file.bytes;
		models::model shape;
		stock::text why;
		uint32_t size = static_cast < uint32_t > ( bytes.count ( ) );

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 6 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, size ) ) ] = round % 2 == 0 ? static_cast < uint8_t > ( stock::random_below ( dice, 32 ) ) : static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 9 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

		bool read = models::alembic_read ( bytes.data ( ), bytes.count ( ), shape, why );

		refused += read ? 0 : 1;
		fine = fine && ( read ? models::model_valid ( shape, why ) : !why.empty ( ) );

	}

	report.expect ( fine && refused > ALEMBIC_TESTS_DAMAGED / 5 && refused < ALEMBIC_TESTS_DAMAGED, stock::writer ( ).add ( "damaged files are refused with a reason or read whole, " ).number ( refused ).add ( " refused" ).take ( ).get ( ) );

}

void tests::alembic_tests ( suite& into ) {

	into.add ( "alembic_moves_as_it_was_baked", alembic_moves_as_it_was_baked );
	into.add ( "alembic_keeps_faces_places_and_looks", alembic_keeps_faces_places_and_looks );
	into.add ( "alembic_thins_long_takes", alembic_thins_long_takes );
	into.add ( "alembic_says_why_not", alembic_says_why_not );
	into.add ( "alembic_survives_damage", alembic_survives_damage );

}