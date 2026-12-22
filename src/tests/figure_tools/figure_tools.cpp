#include "tests/figure_tools/figure_tools.h"
#include "tests/models_tests/models_tests.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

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

void tests::figure_joints ( figure_body& out ) {

	const char* fingers [ 5 ] = { "Thumb", "Index", "Middle", "Ring", "Little" };
	const char* names [ 4 ] = { "Shoulder", "Arm", "Forearm", "Hand" };
	const char* legs [ 4 ] = { "Thigh", "Shin", "Foot", "Toe" };
	const float leg_offsets [ 4 ] [ 3 ] = { { 0.1f, -0.05f, 0.0f }, { 0.0f, -0.42f, 0.0f }, { 0.0f, -0.42f, 0.0f }, { 0.0f, -0.06f, 0.12f } };
	const float arm_offsets [ 4 ] [ 3 ] = { { 0.05f, 0.1f, 0.0f }, { 0.12f, 0.0f, 0.0f }, { 0.28f, 0.0f, 0.0f }, { 0.25f, 0.0f, 0.0f } };
	const char* trunk [ 7 ] = { "Root", "Hips", "Spine", "Chest", "Upper Chest", "Neck", "Head" };
	const float trunk_offsets [ 7 ] [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, FIGURE_HIP_HEIGHT, 0.0f }, { 0.0f, 0.1f, 0.0f }, { 0.0f, 0.15f, 0.0f }, { 0.0f, 0.15f, 0.0f }, { 0.0f, 0.15f, 0.0f }, { 0.0f, 0.1f, 0.0f } };
	int32_t at = 0;

	auto place = [ & ] ( const char* name, int32_t parent, float x, float y, float z ) {

		out.names [ at ] = stock::text ( name );
		out.parents [ at ] = parent;
		out.offsets [ at ] [ 0 ] = x;
		out.offsets [ at ] [ 1 ] = y;
		out.offsets [ at ] [ 2 ] = z;
		at++;

	};

	for ( int32_t t = 0; t < 7; t++ )
		place ( trunk [ t ], t - 1, trunk_offsets [ t ] [ 0 ], trunk_offsets [ t ] [ 1 ], trunk_offsets [ t ] [ 2 ] );

	for ( int32_t side = 0; side < 2; side++ ) {

		float mirror = side == 0 ? 1.0f : -1.0f;
		const char* letter = side == 0 ? " L" : " R";
		int32_t first = at;

		for ( int32_t a = 0; a < 4; a++ )
			place ( stock::writer ( ).add ( names [ a ] ).add ( letter ).get ( ), a == 0 ? 4 : first + a - 1, arm_offsets [ a ] [ 0 ] * mirror, arm_offsets [ a ] [ 1 ], arm_offsets [ a ] [ 2 ] );

		for ( int32_t f = 0; f < 5; f++ )
			for ( int32_t s = 0; s < 3; s++ )
				place ( stock::writer ( ).add ( fingers [ f ] ).letter ( ' ' ).number ( s + 1 ).add ( letter ).get ( ), s == 0 ? first + 3 : at - 1, ( s == 0 ? 0.06f : 0.03f ) * mirror, 0.0f, s == 0 ? -0.04f + static_cast < float > ( f ) * 0.02f : 0.0f );

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		float mirror = side == 0 ? 1.0f : -1.0f;
		int32_t first = at;

		for ( int32_t l = 0; l < 4; l++ )
			place ( stock::writer ( ).add ( legs [ l ] ).add ( side == 0 ? " L" : " R" ).get ( ), l == 0 ? FIGURE_HIPS : first + l - 1, leg_offsets [ l ] [ 0 ] * mirror, leg_offsets [ l ] [ 1 ], leg_offsets [ l ] [ 2 ] );

	}

	place ( "Jaw", FIGURE_HEAD, 0.0f, 0.03f, 0.06f );
	place ( "Eye L", FIGURE_HEAD, 0.03f, 0.08f, 0.08f );
	place ( "Eye R", FIGURE_HEAD, -0.03f, 0.08f, 0.08f );
	place ( "Arm Twist L", FIGURE_ARM_L, 0.14f, 0.0f, 0.0f );
	place ( "Arm Twist R", FIGURE_ARM_R, -0.14f, 0.0f, 0.0f );
	place ( "Thigh Twist L", FIGURE_THIGH_L, 0.0f, -0.21f, 0.0f );
	place ( "Thigh Twist R", FIGURE_THIGH_R, 0.0f, -0.21f, 0.0f );

	for ( int32_t j = 0; j < FIGURE_JOINTS; j++ )
		for ( int32_t a = 0; a < 3; a++ )
			out.worlds [ j ] [ a ] = out.offsets [ j ] [ a ] + ( out.parents [ j ] >= 0 ? out.worlds [ out.parents [ j ] ] [ a ] : 0.0f );

}

void tests::figure_box ( const float* center, float half, uint8_t joint, figure_body& into ) {

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		for ( int32_t side = 0; side < 2; side++ ) {

			float facing = side == 0 ? 1.0f : -1.0f;
			int32_t across = ( axis + 1 ) % 3;
			int32_t up = ( axis + 2 ) % 3;
			uint16_t base = static_cast < uint16_t > ( into.positions.count ( ) / 3 );
			const float corners [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };

			for ( int32_t c = 0; c < 4; c++ ) {

				float point [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
				float normal [ 3 ] = { 0.0f, 0.0f, 0.0f };
				const uint8_t bones [ 4 ] = { joint, 0, 0, 0 };
				const float held [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };

				point [ axis ] += facing * half;
				point [ across ] += corners [ c ] [ 0 ] * half;
				point [ up ] += corners [ c ] [ 1 ] * half;
				normal [ axis ] = facing;
				into.positions.add ( point, 3 );
				into.normals.add ( normal, 3 );
				into.joints.add ( bones, 4 );
				into.weights.add ( held, 4 );

			}

			const uint16_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

			for ( uint16_t corner : order )
				into.indices.push ( static_cast < uint16_t > ( base + corner ) );

		}

	}

}

void tests::figure_turn ( float x, float y, float z, float angle, float* out ) {

	float sine = stock::sin ( angle * 0.5f );

	out [ 0 ] = x * sine;
	out [ 1 ] = y * sine;
	out [ 2 ] = z * sine;
	out [ 3 ] = stock::cos ( angle * 0.5f );

}

void tests::figure_clip ( figure_gltf& made, const char* name, float length, float forward, float side, float swing, bool lively, stock::writer& animations ) {

	int32_t rate = lively ? FIGURE_LIVELY_KEYS_A_SECOND : FIGURE_KEYS_A_SECOND;
	int32_t keys = static_cast < int32_t > ( length * static_cast < float > ( rate ) + 0.5f ) + 1;
	const int32_t limbs [ 6 ] = { FIGURE_THIGH_L, FIGURE_THIGH_R, FIGURE_SHIN_L, FIGURE_SHIN_R, FIGURE_ARM_L, FIGURE_ARM_R };
	stock::list < int32_t > turning;
	stock::list < float > times;
	stock::list < float > moves;
	stock::list < stock::list < float > > turns;
	bool sideways = side != 0.0f;

	turning.add ( limbs, 6 );

	for ( int32_t j = FIGURE_HIPS; lively && j < FIGURE_JOINTS; j++ )
		if ( turning.find ( j ) < 0 )
			turning.push ( j );

	turns.resize ( turning.count ( ) );

	for ( int32_t k = 0; k < keys; k++ ) {

		float time = stock::min ( static_cast < float > ( k ) / static_cast < float > ( rate ), length );
		float phase = time / length;
		float wave = stock::sin ( stock::pi_float * 2.0f * phase );
		float bend = ( 1.0f - stock::cos ( stock::pi_float * 2.0f * phase ) ) * 0.5f;
		float angles [ 6 ] = { swing * wave, -swing * wave, -swing * bend, -swing * ( 1.0f - bend ), -0.75f * swing * wave, 0.75f * swing * wave };

		times.push ( time );
		moves.push ( side * time );
		moves.push ( FIGURE_HIP_HEIGHT + 0.02f * stock::cos ( stock::pi_float * 4.0f * phase ) );
		moves.push ( forward * time );

		for ( int32_t l = 0; l < 6; l++ ) {

			float value [ 4 ] = { };

			figure_turn ( sideways && l < 2 ? 0.0f : 1.0f, 0.0f, sideways && l < 2 ? 1.0f : 0.0f, angles [ l ], value );
			turns [ l ].add ( value, 4 );

		}

		for ( int32_t l = 6; l < turning.count ( ); l++ ) {

			float value [ 4 ] = { };

			figure_turn ( 0.0f, 0.0f, 1.0f, 0.1f * stock::sin ( stock::pi_float * 2.0f * phase + static_cast < float > ( l ) ), value );
			turns [ l ].add ( value, 4 );

		}

	}

	int32_t timed = figure_accessor ( made, times.data ( ), times.count ( ) * 4, FIGURE_FLOAT, keys, "SCALAR" );
	int32_t moved = figure_accessor ( made, moves.data ( ), moves.count ( ) * 4, FIGURE_FLOAT, keys, "VEC3" );

	animations.add ( "{ \"name\": \"" ).add ( name ).add ( "\", \"samplers\": [ { \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( moved ).add ( " }" );

	for ( const stock::list < float >& one : turns ) {

		int32_t turned = figure_accessor ( made, one.data ( ), one.count ( ) * 4, FIGURE_FLOAT, keys, "VEC4" );

		animations.add ( ", { \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( turned ).add ( " }" );

	}

	animations.add ( " ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": " ).number ( FIGURE_HIPS ).add ( ", \"path\": \"translation\" } }" );

	for ( int32_t l = 0; l < turning.count ( ); l++ )
		animations.add ( ", { \"sampler\": " ).number ( l + 1 ).add ( ", \"target\": { \"node\": " ).number ( turning [ l ] ).add ( ", \"path\": \"rotation\" } }" );

	animations.add ( " ] }" );

}

void tests::figure_pose_clip ( figure_gltf& made, const char* name, const int32_t* joints, const float* turns, int32_t count, stock::writer& animations ) {

	const float times [ 2 ] = { 0.0f, 1.0f };
	int32_t timed = figure_accessor ( made, times, 8, FIGURE_FLOAT, 2, "SCALAR" );

	animations.add ( "{ \"name\": \"" ).add ( name ).add ( "\", \"samplers\": [ " );

	for ( int32_t i = 0; i < count; i++ ) {

		float both [ 8 ] = { };

		stock::bytes_copy ( both, turns + i * 4, 16 );
		stock::bytes_copy ( both + 4, turns + i * 4, 16 );

		int32_t turned = figure_accessor ( made, both, 32, FIGURE_FLOAT, 2, "VEC4" );

		animations.add ( i > 0 ? ", " : "" ).add ( "{ \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( turned ).add ( " }" );

	}

	animations.add ( " ], \"channels\": [ " );

	for ( int32_t i = 0; i < count; i++ )
		animations.add ( i > 0 ? ", " : "" ).add ( "{ \"sampler\": " ).number ( i ).add ( ", \"target\": { \"node\": " ).number ( joints [ i ] ).add ( ", \"path\": \"rotation\" } }" );

	animations.add ( " ] }" );

}

void tests::figure_falling_clip ( figure_gltf& made, stock::writer& animations ) {

	const float times [ 2 ] = { 0.0f, 1.0f };
	const float moves [ 6 ] = { 0.0f, FIGURE_HIP_HEIGHT, 0.0f, 0.0f, 0.25f, -0.6f };
	float turns [ 8 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	figure_turn ( 1.0f, 0.0f, 0.0f, -1.5f, turns + 4 );

	int32_t timed = figure_accessor ( made, times, 8, FIGURE_FLOAT, 2, "SCALAR" );
	int32_t moved = figure_accessor ( made, moves, 24, FIGURE_FLOAT, 2, "VEC3" );
	int32_t turned = figure_accessor ( made, turns, 32, FIGURE_FLOAT, 2, "VEC4" );

	animations.add ( "{ \"name\": \"Die\", \"samplers\": [ { \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( moved ).add ( " }, { \"input\": " ).number ( timed ).add ( ", \"output\": " ).number ( turned ).add ( " } ], " );
	animations.add ( "\"channels\": [ { \"sampler\": 0, \"target\": { \"node\": " ).number ( FIGURE_HIPS ).add ( ", \"path\": \"translation\" } }, { \"sampler\": 1, \"target\": { \"node\": " ).number ( FIGURE_HIPS ).add ( ", \"path\": \"rotation\" } } ] }" );

}

void tests::figure_humanoid ( stock::list < uint8_t >& file, bool lively ) {

	figure_body body;
	figure_gltf made;
	stock::list < float > binds;

	figure_joints ( body );

	for ( int32_t j = 0; j < FIGURE_JOINTS; j++ ) {

		float center [ 3 ] = { body.worlds [ j ] [ 0 ], body.worlds [ j ] [ 1 ], body.worlds [ j ] [ 2 ] };
		bool small = body.names [ j ].find ( "Eye" ) >= 0 || body.names [ j ].find ( " 1 " ) >= 0 || body.names [ j ].find ( " 2 " ) >= 0 || body.names [ j ].find ( " 3 " ) >= 0;

		for ( int32_t c = 0; c < FIGURE_JOINTS; c++ ) {

			if ( body.parents [ c ] != j )
				continue;

			for ( int32_t a = 0; a < 3; a++ )
				center [ a ] += body.offsets [ c ] [ a ] * 0.5f;

			break;

		}

		if ( j > 0 )
			figure_box ( center, small ? 0.012f : 0.04f, static_cast < uint8_t > ( j ), body );

		const float inverse [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, -body.worlds [ j ] [ 0 ], -body.worlds [ j ] [ 1 ], -body.worlds [ j ] [ 2 ], 1.0f };

		binds.add ( inverse, 16 );

	}

	int32_t count = body.positions.count ( ) / 3;
	int32_t moved = figure_accessor ( made, body.positions.data ( ), body.positions.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t facing = figure_accessor ( made, body.normals.data ( ), body.normals.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t picked = figure_accessor ( made, body.joints.data ( ), body.joints.count ( ), FIGURE_UNSIGNED_BYTE, count, "VEC4" );
	int32_t held = figure_accessor ( made, body.weights.data ( ), body.weights.count ( ) * 4, FIGURE_FLOAT, count, "VEC4" );
	int32_t listed = figure_accessor ( made, body.indices.data ( ), body.indices.count ( ) * 2, FIGURE_UNSIGNED_SHORT, body.indices.count ( ), "SCALAR" );
	int32_t bound = figure_accessor ( made, binds.data ( ), binds.count ( ) * 4, FIGURE_FLOAT, FIGURE_JOINTS, "MAT4" );
	stock::writer animations;
	float aims [ 16 ] = { };
	const int32_t aimed [ 4 ] = { FIGURE_SPINE, FIGURE_CHEST, FIGURE_ARM_L, FIGURE_ARM_R };

	figure_clip ( made, "Idle", 2.0f, 0.0f, 0.0f, 0.02f, lively, animations );
	animations.add ( ", " );
	figure_clip ( made, "Walk", FIGURE_WALK_LENGTH, FIGURE_WALK_SPEED, 0.0f, 0.4f, lively, animations );
	animations.add ( ", " );
	figure_clip ( made, "Run", FIGURE_RUN_LENGTH, FIGURE_RUN_SPEED, 0.0f, 0.65f, lively, animations );
	animations.add ( ", " );
	figure_clip ( made, "Strafe Left", 1.0f, 0.0f, -1.0f, 0.3f, lively, animations );
	animations.add ( ", " );
	figure_clip ( made, "Strafe Right", 1.0f, 0.0f, 1.0f, 0.3f, lively, animations );
	animations.add ( ", " );
	figure_clip ( made, "Back", 1.0f, -FIGURE_WALK_SPEED, 0.0f, 0.4f, lively, animations );
	animations.add ( ", " );
	figure_turn ( 0.0f, 1.0f, 0.0f, 0.4f, aims );
	figure_turn ( 0.0f, 1.0f, 0.0f, 0.4f, aims + 4 );
	figure_turn ( 0.0f, 0.0f, 1.0f, 0.6f, aims + 8 );
	figure_turn ( 0.0f, 0.0f, 1.0f, -0.6f, aims + 12 );
	figure_pose_clip ( made, "Aim", aimed, aims, 4, animations );
	animations.add ( ", " );
	figure_falling_clip ( made, animations );

	stock::writer rest;

	rest.add ( "\"materials\": [ { \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.8, 0.7, 0.6, 1 ], \"metallicFactor\": 0 } } ], " );
	rest.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": " ).number ( moved ).add ( ", \"NORMAL\": " ).number ( facing ).add ( ", \"JOINTS_0\": " ).number ( picked ).add ( ", \"WEIGHTS_0\": " ).number ( held );
	rest.add ( " }, \"indices\": " ).number ( listed ).add ( ", \"material\": 0 } ] } ], \"nodes\": [ " );

	for ( int32_t j = 0; j < FIGURE_JOINTS; j++ ) {

		bool first = true;

		rest.add ( j > 0 ? ", " : "" ).add ( "{ \"name\": \"" ).add ( body.names [ j ] ).add ( "\", \"translation\": [ " );
		rest.real ( body.offsets [ j ] [ 0 ] ).add ( ", " ).real ( body.offsets [ j ] [ 1 ] ).add ( ", " ).real ( body.offsets [ j ] [ 2 ] ).add ( " ]" );

		for ( int32_t c = 0; c < FIGURE_JOINTS; c++ ) {

			if ( body.parents [ c ] != j )
				continue;

			rest.add ( first ? ", \"children\": [ " : ", " ).number ( c );
			first = false;

		}

		rest.add ( first ? " }" : " ] }" );

	}

	rest.add ( ", { \"name\": \"Body\", \"mesh\": 0, \"skin\": 0 } ], \"scenes\": [ { \"nodes\": [ 0, " ).number ( FIGURE_JOINTS ).add ( " ] } ], " );
	rest.add ( "\"skins\": [ { \"name\": \"Body\", \"joints\": [ " );

	for ( int32_t j = 0; j < FIGURE_JOINTS; j++ )
		rest.add ( j > 0 ? ", " : "" ).number ( j );

	rest.add ( " ], \"inverseBindMatrices\": " ).number ( bound ).add ( " } ], \"animations\": [ " ).add ( animations.get ( ) ).add ( " ]" );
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