#include "tests/figure_tools/figure_tools.h"
#include "tests/models_tests/models_tests.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/scalar/scalar.h"

int32_t tests::figure_accessor ( figure_gltf& into, const void* bytes, int32_t size, int32_t component, int32_t count, const char* type ) {

	while ( into.binary.count ( ) % 4 != 0 )
		into.binary.push ( 0 );

	int32_t at = into.binary.count ( );

	into.binary.add ( static_cast < const uint8_t* > ( bytes ), size );

	if ( into.view_count > 0 )
		into.views.add ( ", " );

	if ( into.accessor_count > 0 )
		into.accessors.add ( ", " );

	into.views.add ( "{ \"buffer\": 0, \"byteOffset\": " ).number ( at ).add ( ", \"byteLength\": " ).number ( size ).add ( " }" );
	into.accessors.add ( "{ \"bufferView\": " ).number ( into.view_count ).add ( ", \"componentType\": " ).number ( component ).add ( ", \"count\": " ).number ( count ).add ( ", \"type\": \"" ).add ( type ).add ( "\" }" );
	into.view_count++;

	return into.accessor_count++;

}

void tests::figure_finish ( figure_gltf& from, const char* rest, stock::list < uint8_t >& file ) {

	stock::writer json;

	while ( from.binary.count ( ) % 4 != 0 )
		from.binary.push ( 0 );

	json.add ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": " ).number ( from.binary.count ( ) ).add ( " } ], " );
	json.add ( "\"bufferViews\": [ " ).add ( from.views.get ( ) ).add ( " ], " );
	json.add ( "\"accessors\": [ " ).add ( from.accessors.get ( ) ).add ( " ], " );
	json.add ( rest ).add ( " }" );
	models_glb ( stock::text ( json.get ( ), json.size ( ) ), from.binary, file );

}

float tests::figure_arm_ring ( int32_t ring ) {

	const float heights [ FIGURE_ARM_RINGS ] = { 0.0f, 0.5f, 0.9f, 1.0f, 1.1f, 1.5f, 2.0f };

	return heights [ ring ];

}

void tests::figure_arm_points ( stock::list < float >& positions, stock::list < float >& normals, stock::list < uint16_t >& indices ) {

	positions.clear ( );
	normals.clear ( );
	indices.clear ( );

	for ( int32_t r = 0; r < FIGURE_ARM_RINGS; r++ ) {

		for ( int32_t s = 0; s < FIGURE_ARM_SIDES; s++ ) {

			float angle = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( FIGURE_ARM_SIDES );
			float across = stock::cos ( angle );
			float deep = stock::sin ( angle );

			positions.push ( across * FIGURE_ARM_RADIUS );
			positions.push ( figure_arm_ring ( r ) );
			positions.push ( deep * FIGURE_ARM_RADIUS );
			normals.push ( across );
			normals.push ( 0.0f );
			normals.push ( deep );

		}

	}

	for ( int32_t r = 0; r + 1 < FIGURE_ARM_RINGS; r++ ) {

		for ( int32_t s = 0; s < FIGURE_ARM_SIDES; s++ ) {

			uint16_t a = static_cast < uint16_t > ( r * FIGURE_ARM_SIDES + s );
			uint16_t b = static_cast < uint16_t > ( r * FIGURE_ARM_SIDES + ( s + 1 ) % FIGURE_ARM_SIDES );
			uint16_t c = static_cast < uint16_t > ( ( r + 1 ) * FIGURE_ARM_SIDES + ( s + 1 ) % FIGURE_ARM_SIDES );
			uint16_t d = static_cast < uint16_t > ( ( r + 1 ) * FIGURE_ARM_SIDES + s );

			indices.push ( a );
			indices.push ( c );
			indices.push ( b );
			indices.push ( a );
			indices.push ( d );
			indices.push ( c );

		}

	}

}

void tests::figure_arm ( const char* material, stock::list < uint8_t >& file ) {

	stock::list < float > positions;
	stock::list < float > normals;
	stock::list < uint16_t > indices;
	stock::list < uint8_t > joints;
	stock::list < float > weights;
	stock::list < uint8_t > more_joints;
	stock::list < float > more_weights;
	stock::list < float > bulge;
	const float binds [ 48 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -2.0f, 0.0f, 1.0f };
	const float times [ 2 ] = { 0.0f, 1.0f };
	const float turns [ 8 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.7071068f, 0.7071068f };
	const float flexes [ 2 ] = { 0.0f, 1.0f };

	figure_arm_points ( positions, normals, indices );

	int32_t count = positions.count ( ) / 3;

	for ( int32_t v = 0; v < count; v++ ) {

		float height = positions [ v * 3 + 1 ];
		uint8_t first [ 4 ] = { 0, 0, 0, 0 };
		float held [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };
		uint8_t second [ 4 ] = { 0, 0, 0, 0 };
		float extra [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		if ( height > 1.05f ) {

			first [ 0 ] = 1;

		} else if ( height > 0.95f ) {

			first [ 1 ] = 1;
			first [ 2 ] = 2;
			held [ 0 ] = 0.4f;
			held [ 1 ] = 0.4f;
			held [ 2 ] = 0.05f;
			second [ 0 ] = 2;
			second [ 1 ] = 1;
			extra [ 0 ] = 0.05f;
			extra [ 1 ] = 0.1f;

		}

		joints.add ( first, 4 );
		weights.add ( held, 4 );
		more_joints.add ( second, 4 );
		more_weights.add ( extra, 4 );

		bool ringed = height > 0.45f && height < 0.55f;

		bulge.push ( ringed ? normals [ v * 3 ] * FIGURE_ARM_BULGE : 0.0f );
		bulge.push ( 0.0f );
		bulge.push ( ringed ? normals [ v * 3 + 2 ] * FIGURE_ARM_BULGE : 0.0f );

	}

	figure_gltf made;
	int32_t moved = figure_accessor ( made, positions.data ( ), positions.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t facing = figure_accessor ( made, normals.data ( ), normals.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t picked = figure_accessor ( made, joints.data ( ), joints.count ( ), FIGURE_UNSIGNED_BYTE, count, "VEC4" );
	int32_t held = figure_accessor ( made, weights.data ( ), weights.count ( ) * 4, FIGURE_FLOAT, count, "VEC4" );
	int32_t picked_more = figure_accessor ( made, more_joints.data ( ), more_joints.count ( ), FIGURE_UNSIGNED_BYTE, count, "VEC4" );
	int32_t held_more = figure_accessor ( made, more_weights.data ( ), more_weights.count ( ) * 4, FIGURE_FLOAT, count, "VEC4" );
	int32_t listed = figure_accessor ( made, indices.data ( ), indices.count ( ) * 2, FIGURE_UNSIGNED_SHORT, indices.count ( ), "SCALAR" );
	int32_t bound = figure_accessor ( made, binds, 192, FIGURE_FLOAT, 3, "MAT4" );
	int32_t timed = figure_accessor ( made, times, 8, FIGURE_FLOAT, 2, "SCALAR" );
	int32_t turned = figure_accessor ( made, turns, 32, FIGURE_FLOAT, 2, "VEC4" );
	int32_t bulged = figure_accessor ( made, bulge.data ( ), bulge.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t flexed = figure_accessor ( made, flexes, 8, FIGURE_FLOAT, 2, "SCALAR" );
	stock::writer rest;

	rest.add ( "\"materials\": [ " ).add ( material ).add ( " ], " );
	rest.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": " ).number ( moved ).add ( ", \"NORMAL\": " ).number ( facing );
	rest.add ( ", \"JOINTS_0\": " ).number ( picked ).add ( ", \"WEIGHTS_0\": " ).number ( held ).add ( ", \"JOINTS_1\": " ).number ( picked_more ).add ( ", \"WEIGHTS_1\": " ).number ( held_more );
	rest.add ( " }, \"indices\": " ).number ( listed ).add ( ", \"material\": 0, \"targets\": [ { \"POSITION\": " ).number ( bulged ).add ( " } ] } ], \"weights\": [ 0 ], \"extras\": { \"targetNames\": [ \"Bulge\" ] } } ], " );
	rest.add ( "\"nodes\": [ { \"name\": \"Arm\", \"mesh\": 0, \"skin\": 0 }, { \"name\": \"Shoulder\", \"children\": [ 2 ] }, { \"name\": \"Elbow\", \"translation\": [ 0, 1, 0 ], \"children\": [ 3 ] }, { \"name\": \"Hand\", \"translation\": [ 0, 1, 0 ] } ], " );
	rest.add ( "\"scenes\": [ { \"nodes\": [ 0, 1 ] } ], \"skins\": [ { \"name\": \"Rig\", \"joints\": [ 1, 2, 3 ], \"inverseBindMatrices\": " ).number ( bound ).add ( " } ], " );
	rest.add ( "\"animations\": [ { \"name\": \"Bend\", \"samplers\": [ { \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( turned ).add ( " } ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": 2, \"path\": \"rotation\" } } ] }, " );
	rest.add ( "{ \"name\": \"Flex\", \"samplers\": [ { \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( flexed ).add ( " } ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": 0, \"path\": \"weights\" } } ] } ]" );
	figure_finish ( made, rest.get ( ), file );

}

void tests::figure_static ( const stock::list < float >& positions, const stock::list < uint16_t >& indices, const char* material, stock::list < uint8_t >& file ) {

	figure_gltf made;
	int32_t count = positions.count ( ) / 3;
	int32_t moved = figure_accessor ( made, positions.data ( ), positions.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t listed = figure_accessor ( made, indices.data ( ), indices.count ( ) * 2, FIGURE_UNSIGNED_SHORT, indices.count ( ), "SCALAR" );
	stock::writer rest;

	rest.add ( "\"materials\": [ " ).add ( material ).add ( " ], " );
	rest.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": " ).number ( moved ).add ( " }, \"indices\": " ).number ( listed ).add ( ", \"material\": 0 } ] } ]" );
	figure_finish ( made, rest.get ( ), file );

}