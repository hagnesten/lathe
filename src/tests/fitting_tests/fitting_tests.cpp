#include "tests/fitting_tests/fitting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/models_tests/models_tests.h"
#include "content/cooking/serving/serving.h"
#include "models/gltf/gltf.h"
#include "models/loading/loading.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::fitting_cube ( models::model& out ) {

	const uint32_t faces [ 36 ] = { 0, 2, 3, 0, 3, 1, 4, 5, 7, 4, 7, 6, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3, 0, 4, 6, 0, 6, 2, 1, 3, 7, 1, 7, 5 };
	models::model_part part;

	for ( int32_t i = 0; i < 8; i++ ) {

		models::model_vertex one;

		one.position [ 0 ] = static_cast < float > ( i & 1 );
		one.position [ 1 ] = static_cast < float > ( i >> 1 & 1 );
		one.position [ 2 ] = static_cast < float > ( i >> 2 & 1 );
		out.vertices.push ( one );

	}

	out.indices.add ( faces, 36 );
	part.index_count = 36;
	out.parts.push ( part );

}

void tests::fitting_posed ( const models::model& made, int32_t clip, float time, stock::list < stock::vector3 >& out ) {

	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;

	out.clear ( );
	models::model_pose ( made.nodes, clip < 0 ? nullptr : &made.clips [ clip ], time, deltas );

	if ( !made.skins.empty ( ) )
		models::model_skin_matrices ( made.skins [ 0 ], made.nodes, deltas, joints );

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		models::model_vertex one = made.vertices [ v ];
		bool bound = v < made.binds.count ( ) && made.binds [ v ].skin >= 0;

		if ( bound )
			models::model_skin_vertex ( made.binds [ v ], joints, one );

		stock::vector3 at = models::fitting_read ( one.position );

		out.push ( bound ? at : stock::transform_point ( deltas [ stock::max ( made.parts [ 0 ].node, 0 ) ], at ) );

	}

}

void tests::fitting_moves_what_is_posed_the_same_way ( check& report ) {

	const float half = 0.70710678f;
	const stock::quaternion turns [ 3 ] = { stock::quaternion ( ), { -half, 0.0f, 0.0f, half }, { 0.0f, 0.0f, half, half } };
	const stock::vector3 offset = { 3.0f, -2.0f, 0.5f };

	for ( int32_t skinned = 0; skinned < 2; skinned++ ) {

		stock::list < uint8_t > file;
		models::model plain;
		stock::text why;
		float worst = 0.0f;

		if ( skinned == 1 )
			models_skin_glb ( false, file );
		else
			models_door_glb ( file );

		if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), plain, why ), "a model with clips is read" ) )
			return;

		for ( const stock::quaternion& turn : turns ) {

			models::model moved = plain;

			models::fitting_place ( moved, 0.5f, turn, offset );

			for ( int32_t clip = -1; clip < plain.clips.count ( ); clip++ )
				for ( int32_t step = 0; step < 5; step++ ) {

					stock::list < stock::vector3 > before;
					stock::list < stock::vector3 > after;

					fitting_posed ( plain, clip, static_cast < float > ( step ) * 0.25f, before );
					fitting_posed ( moved, clip, static_cast < float > ( step ) * 0.25f, after );

					for ( int32_t v = 0; v < before.count ( ); v++ )
						worst = stock::max ( worst, stock::length ( stock::rotate ( turn, before [ v ] ) * 0.5f + offset - after [ v ] ) );

				}

			for ( const models::model_node& node : moved.nodes )
				worst = stock::max ( worst, stock::abs ( node.rest.scale.x - 1.0f ) );

		}

		stock::writer said;

		said.add ( skinned == 1 ? "a bending skin" : "a moving door" ).add ( " scaled, turned and moved goes where the moved poses go, within " ).real ( worst ).add ( ", its joints keeping a scale of one" );
		report.expect ( worst < 0.00001f, said.get ( ) );

	}

}

void tests::fitting_makes_flat_and_smooth_normals ( check& report ) {

	models::model flat;
	models::model edged;
	models::model round;
	bool square = true;
	bool corners = true;

	fitting_cube ( flat );
	edged = flat;
	round = flat;
	report.expect ( models::fitting_smooth ( flat, 0.0f ) && models::fitting_smooth ( edged, 80.0f ) && models::fitting_smooth ( round, 180.0f ), "a cube of eight corners takes new normals" );
	report.expect ( flat.vertices.count ( ) == 24 && edged.vertices.count ( ) == 24 && round.vertices.count ( ) == 8, "flat, or smooth to 80 degrees, its corners are split for each side; smooth all around they are not" );

	const models::model* split [ 2 ] = { &flat, &edged };

	for ( const models::model* made : split )
		for ( int32_t i = 0; i < made->indices.count ( ); i += 3 ) {

			stock::vector3 at [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				at [ k ] = models::fitting_read ( made->vertices [ static_cast < int32_t > ( made->indices [ i + k ] ) ].position );

			stock::vector3 facing = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );

			for ( int32_t k = 0; k < 3; k++ )
				square = square && stock::length ( models::fitting_read ( made->vertices [ static_cast < int32_t > ( made->indices [ i + k ] ) ].normal ) - facing ) < 0.0001f;

		}

	for ( const models::model_vertex& one : round.vertices )
		corners = corners && stock::length ( stock::normalize ( models::fitting_read ( one.position ) - stock::vector3 { 0.5f, 0.5f, 0.5f } ) - models::fitting_read ( one.normal ) ) < 0.0001f;

	report.expect ( square, "every side faces straight out" );
	report.expect ( corners, "and a round corner points along its diagonal, whichever way the sides were cut into triangles" );

}

void tests::fitting_keeps_morphs_with_their_corners ( check& report ) {

	models::model made;
	models::model_morph morph;
	stock::text why;
	bool same = true;

	fitting_cube ( made );
	morph.first_vertex = 2;
	morph.count = 5;

	for ( int32_t v = 2; v < 7; v++ )
		for ( int32_t a = 0; a < 3; a++ )
			morph.positions.push ( made.vertices [ v ].position [ a ] * 2.0f );

	made.morphs.push ( morph );
	models::fitting_smooth ( made, 0.0f );

	const models::model_morph& after = made.morphs [ 0 ];

	report.expect ( after.count == 15 && after.positions.count ( ) == 45 && after.first_vertex + after.count <= made.vertices.count ( ) && models::model_valid ( made, why ), "a morph over five corners now covers their fifteen" );

	for ( int32_t i = 0; i < after.count * 3; i++ )
		same = same && after.positions [ i ] == made.vertices [ after.first_vertex + i / 3 ].position [ i % 3 ] * 2.0f;

	report.expect ( same, "and still moves each the way it did" );

}

void tests::fitting_puts_the_origin_and_turns_faces ( check& report ) {

	models::model made;
	models::model turned;
	models::fitting wanted;

	fitting_cube ( made );
	turned = made;
	wanted.scale = 10.0f;
	wanted.origin = models::fitting_origin::BASE;
	models::fitting_apply ( made, wanted );
	report.expect ( made.low [ 0 ] == -5.0f && made.high [ 0 ] == 5.0f && made.low [ 1 ] == 0.0f && made.high [ 1 ] == 10.0f && made.high [ 2 ] == 5.0f, "a cube ten times the size stands on its origin" );
	wanted = models::fitting ( );
	wanted.origin = models::fitting_origin::CENTER;
	wanted.smooth = 0.0f;
	wanted.over = true;
	models::fitting_apply ( turned, wanted );

	bool inward = turned.low [ 1 ] == -0.5f && turned.high [ 1 ] == 0.5f;

	for ( int32_t i = 0; i < turned.indices.count ( ); i += 3 ) {

		stock::vector3 at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = models::fitting_read ( turned.vertices [ static_cast < int32_t > ( turned.indices [ i + k ] ) ].position );

		stock::vector3 facing = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );

		inward = inward && stock::dot ( facing, at [ 0 ] ) < 0.0f && stock::dot ( facing, models::fitting_read ( turned.vertices [ static_cast < int32_t > ( turned.indices [ i ] ) ].normal ) ) > 0.99f;

	}

	report.expect ( inward, "or around it, and turned over every side and its normal face in" );

}

void tests::fitting_reads_the_settings_of_a_file ( check& report ) {

	stock::text root;
	stock::text why;
	models::model plain;
	models::model fitted;
	content::serving_hold served;

	if ( !report.expect ( os::folder_temp_make ( "lathe-fitting", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "wall.obj" );

	build_write ( root, "wall.obj", "v 0 0 0\nv 2 0 0\nv 0 0 4\nf 1 2 3\n" );
	report.expect ( models::model_load ( path, plain, why ) && plain.high [ 2 ] == 4.0f, "a model with no settings is as its file has it" );
	build_write ( root, "import.defaults", "lathe defaults 1\nmodel scale \"10\"\nmodel up \"z\"\n" );
	served.open ( root );
	report.expect ( models::model_load ( path, fitted, why ) && stock::abs ( fitted.high [ 1 ] - 40.0f ) < 0.001f && stock::abs ( fitted.high [ 0 ] - 20.0f ) < 0.001f, "its folder's settings scale it and turn it up" );
	served.close ( );
	os::folder_remove_tree ( root );

}

void tests::fitting_tests ( suite& into ) {

	into.add ( "fitting_moves_what_is_posed_the_same_way", fitting_moves_what_is_posed_the_same_way );
	into.add ( "fitting_makes_flat_and_smooth_normals", fitting_makes_flat_and_smooth_normals );
	into.add ( "fitting_keeps_morphs_with_their_corners", fitting_keeps_morphs_with_their_corners );
	into.add ( "fitting_puts_the_origin_and_turns_faces", fitting_puts_the_origin_and_turns_faces );
	into.add ( "fitting_reads_the_settings_of_a_file", fitting_reads_the_settings_of_a_file );

}