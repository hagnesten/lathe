#include "tests/rounding_tests/rounding_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/fitting_tests/fitting_tests.h"
#include "tests/models_tests/models_tests.h"
#include "tests/trees_tests/trees_tests.h"
#include "content/cooking/serving/serving.h"
#include "content/settings/known/known.h"
#include "models/facets/facets.h"
#include "models/fbx/reading/reading.h"
#include "models/fbx/writing/writing.h"
#include "models/gltf/gltf.h"
#include "models/loading/loading.h"
#include "models/rounding/rounding.h"
#include "models/stored/stored.h"
#include "models/usd/reading/reading.h"
#include "models/usd/writing/writing.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::rounding_cube ( models::model& out ) {

	fitting_cube ( out );
	out.parts [ 0 ].faces.fill ( 6, 2 );

	for ( models::model_vertex& one : out.vertices )
		for ( float& at : one.position )
			at = at * 2.0f - 1.0f;

}

void tests::rounding_sheet ( int32_t across, models::model& out ) {

	models::model_part part;

	for ( int32_t y = 0; y <= across; y++ ) {

		for ( int32_t x = 0; x <= across; x++ ) {

			models::model_vertex one;

			one.position [ 0 ] = static_cast < float > ( x );
			one.position [ 2 ] = static_cast < float > ( y );
			one.uv [ 0 ] = static_cast < float > ( x );
			one.uv [ 1 ] = static_cast < float > ( y );
			out.vertices.push ( one );

		}

	}

	for ( int32_t y = 0; y < across; y++ ) {

		for ( int32_t x = 0; x < across; x++ ) {

			uint32_t a = static_cast < uint32_t > ( y * ( across + 1 ) + x );
			uint32_t b = a + static_cast < uint32_t > ( across + 1 );
			const uint32_t corners [ 6 ] = { a, b, b + 1, a, b + 1, a + 1 };

			out.indices.add ( corners, 6 );
			part.faces.push ( 2 );

		}

	}

	part.index_count = out.indices.count ( );
	out.parts.push ( stock::move ( part ) );

}

int32_t tests::rounding_open_edges ( const models::model& made ) {

	stock::list < int32_t > groups;
	stock::list < int32_t > firsts;
	stock::list < int32_t > corners;
	int32_t open = 0;

	models::fitting_groups ( made, groups, firsts, corners );

	for ( int32_t i = 0; i < made.indices.count ( ); i++ ) {

		int32_t from = groups [ static_cast < int32_t > ( made.indices [ i ] ) ];
		int32_t to = groups [ static_cast < int32_t > ( made.indices [ i % 3 == 2 ? i - 2 : i + 1 ] ) ];
		bool met = false;

		for ( int32_t k = firsts [ to ]; k < firsts [ to + 1 ] && !met; k++ )
			met = groups [ static_cast < int32_t > ( made.indices [ corners [ k ] % 3 == 2 ? corners [ k ] - 2 : corners [ k ] + 1 ] ) ] == from;

		open += met ? 0 : 1;

	}

	return open;

}

void tests::faces_come_whole_from_a_file ( check& report ) {

	stock::text root;
	stock::text why;
	models::model plain;
	models::model kept;
	models::model rounded;
	models::model stored;
	content::serving_hold served;
	stock::list < uint8_t > bytes;

	report.expect ( content::known_truth ( *content::known_find ( content::asset_kind::MODEL, "keep_faces" ) ) && !content::known_truth ( *content::known_find ( content::asset_kind::MODEL, "round" ) ), "keeping faces is a check box, and how often a shape is rounded a list" );

	if ( !report.expect ( os::folder_temp_make ( "lathe-faces", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "house.obj" );

	build_write ( root, "house.obj", "v 0 0 0\nv 2 0 0\nv 2 2 0\nv 1 3 0\nv 0 2 0\nv 2 0 -2\nv 2 2 -2\nf 1 2 3 4 5\nf 2 6 7 3\nf 3 7 4\n" );
	report.expect ( models::model_load ( path, plain, why ) && plain.indices.count ( ) == 18 && plain.parts [ 0 ].faces.empty ( ), "a model is triangles when nothing asks for its faces" );
	build_write ( root, "import.defaults", "lathe defaults 1\nmodel keep_faces \"yes\"\n" );
	served.open ( root );

	bool read = models::model_load ( path, kept, why );

	report.expect ( read && kept.parts [ 0 ].faces.count ( ) == 3 && kept.parts [ 0 ].faces [ 0 ] == 3 && kept.parts [ 0 ].faces [ 1 ] == 2 && kept.parts [ 0 ].faces [ 2 ] == 1, "keep_faces keeps the five-sided, the four-sided and the three-sided face" );
	report.expect ( models::stored_write ( kept, bytes ) && models::stored_read ( bytes.data ( ), bytes.count ( ), stored, why ) && stored.parts [ 0 ].faces.count ( ) == 3 && models::facets_whole ( stored.parts [ 0 ] ), "and a shipped model still has them" );
	served.close ( );
	build_write ( root, "import.defaults", "lathe defaults 1\nmodel round \"1\"\n" );
	served.open ( root );
	report.expect ( models::model_load ( path, rounded, why ) && rounded.indices.count ( ) == ( 5 + 4 + 3 ) * 6 && rounded.parts [ 0 ].faces.empty ( ), "round makes one four-sided face for each corner of the faces in the file" );
	served.close ( );
	os::folder_remove_tree ( root );

}

void tests::faces_give_back_their_outline ( check& report ) {

	const uint32_t five [ 9 ] = { 7, 1, 2, 7, 2, 3, 7, 3, 4 };
	const uint32_t apart [ 6 ] = { 0, 1, 2, 3, 4, 5 };
	const uint32_t folded [ 6 ] = { 0, 1, 2, 0, 1, 3 };
	const uint32_t thin [ 3 ] = { 4, 4, 5 };
	const uint32_t order [ 5 ] = { 7, 1, 2, 3, 4 };
	stock::list < uint32_t > ring;
	bool same = models::facets_outline ( five, 3, ring ) && ring.count ( ) == 5;

	for ( int32_t i = 0; same && i < 5; i++ )
		same = ring [ i ] == order [ i ];

	report.expect ( same, "three triangles give back the five corners they were cut from, in order" );
	report.expect ( !models::facets_outline ( apart, 2, ring ) && ring.empty ( ), "two triangles that do not touch are no face" );
	report.expect ( !models::facets_outline ( folded, 2, ring ), "nor are two over the same edge in the same direction" );
	report.expect ( !models::facets_outline ( thin, 1, ring ), "nor is one with a corner twice" );
	report.expect ( !models::facets_outline ( five, 0, ring ) && !models::facets_outline ( five, FACETS_TRIANGLES_MOST + 1, ring ), "nor nothing, nor more than fits" );

}

void tests::faces_are_written_whole ( check& report ) {

	stock::text root;

	report.expect ( content::known_truth ( *content::known_find ( content::asset_kind::MODEL, "keep_faces" ) ) && !content::known_truth ( *content::known_find ( content::asset_kind::MODEL, "round" ) ), "keeping faces is a check box, and how often a shape is rounded a list" );

	if ( !report.expect ( os::folder_temp_make ( "lathe-faces", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text paths [ 2 ] = { stock::path_join ( root, "cube.fbx" ), stock::path_join ( root, "cube.usda" ) };

	for ( int32_t mirrored = 0; mirrored < 2; mirrored++ )
		faces_written_round ( mirrored == 1, paths, report );

	os::folder_remove_tree ( root );

}

void tests::faces_written_round ( bool mirrored, const stock::text ( &paths ) [ 2 ], check& report ) {

	models::model cube;
	models::model read [ 2 ];
	models::model_node node;
	stock::text why;

	rounding_cube ( cube );

	for ( models::model_vertex& one : cube.vertices )
		models::fitting_write ( one.normal, stock::normalize ( models::fitting_read ( one.position ) ) );

	node.name = stock::text ( "Cube" );
	node.matrix = stock::scaling ( { mirrored ? -1.0f : 1.0f, 1.0f, 1.0f } );
	stock::transform_from_matrix ( node.matrix, node.rest );
	node.rest_world = node.matrix;
	stock::invert ( node.rest_world, node.rest_inverse );
	cube.nodes.push ( node );
	cube.parts [ 0 ].node = 0;
	report.expect ( models::fbx_save ( cube, paths [ 0 ], why ) && models::fbx_load ( paths [ 0 ], read [ 0 ], why ), "a cube of whole faces goes out to FBX and back" );
	report.expect ( models::usd_save ( cube, paths [ 1 ], stock::text ( ), why ) && models::usd_load ( paths [ 1 ], read [ 1 ], why ), "and to USD" );

	for ( const models::model& one : read ) {

		if ( !report.expect ( one.parts.count ( ) == 1 && one.parts [ 0 ].faces.count ( ) == 6 && one.indices.count ( ) == 36, "its six faces are still six" ) )
			continue;

		stock::list < uint32_t > ring;
		bool flat = true;

		for ( int32_t f = 0; f < 6; f++ ) {

			flat = flat && models::facets_outline ( one.indices.data ( ) + f * 6, 2, ring );

			for ( int32_t k = 0; flat && k < 4; k++ ) {

				stock::vector3 along = models::fitting_read ( one.vertices [ static_cast < int32_t > ( ring [ ( k + 1 ) % 4 ] ) ].position ) - models::fitting_read ( one.vertices [ static_cast < int32_t > ( ring [ k ] ) ].position );

				flat = stock::abs ( stock::length ( along ) - 2.0f ) < 0.00001f;

			}

		}

		report.expect ( flat, "each with four sides of the right length and no diagonal among them" );
		report.expect ( trees_turned_in ( one, 0 ) == 0, mirrored ? "all facing out under a node that mirrors" : "all facing out" );

	}

}

void tests::rounding_places_points_by_the_rule ( check& report ) {

	models::model made;
	int32_t kinds [ 3 ] = { 0, 0, 0 };
	float worst = 0.0f;
	bool outward = true;

	rounding_cube ( made );
	report.expect ( models::rounding_apply ( made, 1 ), "a cube is rounded" );
	report.same ( made.indices.count ( ), 6 * 4 * 6, "every face becomes four" );
	report.same ( made.vertices.count ( ), 6 + 12 + 8, "with a point for each face, edge and corner" );
	report.same ( rounding_open_edges ( made ), 0, "and stays closed" );

	for ( const models::model_vertex& one : made.vertices ) {

		int32_t still = 0;
		float far = 0.0f;

		for ( float at : one.position ) {

			still += at == 0.0f ? 1 : 0;
			far = stock::max ( far, stock::abs ( at ) );

		}

		worst = stock::max ( worst, stock::abs ( far - ( still == 2 ? 1.0f : still == 1 ? 0.75f : 5.0f / 9.0f ) ) );
		kinds [ still ]++;
		outward = outward && stock::dot ( models::fitting_read ( one.position ), models::fitting_read ( one.normal ) ) > 0.0f;

	}

	report.expect ( kinds [ 0 ] == 8 && kinds [ 1 ] == 12 && kinds [ 2 ] == 6 && worst < 0.000001f, stock::writer ( ).add ( "faces stay at 1, edges move to 3/4 and corners to 5/9, within " ).real ( worst ).take ( ).get ( ) );
	report.expect ( outward, "and its normals point out" );
	made = models::model ( );
	rounding_cube ( made );
	report.expect ( models::rounding_apply ( made, 3 ) && made.indices.count ( ) == 6 * 64 * 6 && rounding_open_edges ( made ) == 0, "three times gives 64 for each, still closed" );

}

void tests::rounding_keeps_a_flat_sheet ( check& report ) {

	models::model made;
	models::model many;
	stock::text why;
	bool flat = true;
	bool drawn = true;
	int32_t corners = 0;

	rounding_sheet ( 3, made );
	report.expect ( models::rounding_apply ( made, 2 ) && models::model_valid ( made, why ), "an open sheet is rounded" );

	for ( const models::model_vertex& one : made.vertices ) {

		flat = flat && stock::abs ( one.position [ 1 ] ) < 0.000001f && one.normal [ 1 ] > 0.999f;
		corners += ( one.position [ 0 ] == 0.0f || one.position [ 0 ] == 3.0f ) && ( one.position [ 2 ] == 0.0f || one.position [ 2 ] == 3.0f ) ? 1 : 0;
		drawn = drawn && one.uv [ 0 ] >= 0.0f && one.uv [ 0 ] <= 3.0f && one.uv [ 1 ] >= 0.0f && one.uv [ 1 ] <= 3.0f;

	}

	report.expect ( flat && drawn, "it stays flat, facing the way it did, with its picture on it" );
	report.same ( corners, 4, "and its four corners stay where they are" );
	many.vertices.resize ( 1 );
	many.indices.fill ( ROUNDING_CORNERS_MOST / 4 + 1, 0 );
	many.parts.resize ( 1 );
	many.parts [ 0 ].index_count = many.indices.count ( );
	report.expect ( !models::rounding_apply ( many, 1 ), "a model that would grow too large is left as it is" );

}

void tests::rounding_keeps_looks_and_pictures ( check& report ) {

	models::model made;
	models::model_part second;
	stock::text why;

	rounding_cube ( made );
	second = made.parts [ 0 ];
	second.material = stock::text ( "lid" );
	second.first_index = 18;
	second.index_count = 18;
	second.faces.fill ( 3, 2 );
	made.parts [ 0 ].index_count = 18;
	made.parts [ 0 ].faces.fill ( 3, 2 );
	made.parts.push ( second );
	report.expect ( models::rounding_apply ( made, 1 ) && models::model_valid ( made, why ), "a model of two materials is rounded" );
	report.expect ( made.parts.count ( ) == 2 && made.parts [ 0 ].index_count == 72 && made.parts [ 1 ].index_count == 72 && made.parts [ 1 ].first_index == 72 && made.parts [ 1 ].material == "lid", "each keeps its own faces" );
	report.same ( rounding_open_edges ( made ), 0, "and no gap opens where they meet" );

}

void tests::rounding_carries_shapes_and_skins ( check& report ) {

	stock::random_state drawn = stock::random_seeded ( 11 );
	models::model plain;
	models::model moved;
	models::model_morph morph;
	stock::list < uint8_t > file;
	models::model skinned;
	stock::text why;
	float worst = 0.0f;
	float off = 0.0f;

	rounding_cube ( plain );
	moved = plain;
	morph.count = plain.vertices.count ( );

	for ( models::model_vertex& one : moved.vertices )
		for ( float& at : one.position ) {

			float change = stock::random_between ( drawn, -0.3f, 0.3f );

			morph.positions.push ( change );
			at += change;

		}

	plain.morphs.push ( morph );
	report.expect ( models::rounding_apply ( plain, 2 ) && models::rounding_apply ( moved, 2 ) && plain.vertices.count ( ) == moved.vertices.count ( ), "a shape and the model it leads to are rounded alike" );

	for ( int32_t i = 0; i < plain.morphs [ 0 ].count; i++ ) {

		int32_t vertex = models::model_morph_vertex ( plain.morphs [ 0 ], i );

		for ( int32_t k = 0; k < 3; k++ )
			worst = stock::max ( worst, stock::abs ( plain.vertices [ vertex ].position [ k ] + plain.morphs [ 0 ].positions [ i * 3 + k ] - moved.vertices [ vertex ].position [ k ] ) );

	}

	report.expect ( plain.morphs [ 0 ].count == plain.vertices.count ( ) && worst < 0.00001f, stock::writer ( ).add ( "so the rounded shape leads to the rounded model, within " ).real ( worst ).take ( ).get ( ) );
	models_skin_glb ( false, file );
	report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), skinned, why ) && models::rounding_apply ( skinned, 1 ) && models::model_valid ( skinned, why ) && skinned.binds.count ( ) == skinned.vertices.count ( ), "a skinned model is rounded" );

	for ( const models::model_bind& one : skinned.binds ) {

		float total = 0.0f;

		for ( float weight : one.weights )
			total += weight;

		off = stock::max ( off, stock::abs ( total - 1.0f ) );

	}

	report.expect ( off < 0.00001f, "and every new point still hangs on its joints whole" );

}

void tests::rounding_survives_damage ( check& report ) {

	stock::random_state drawn = stock::random_seeded ( 5 );
	int32_t sound = 0;

	for ( int32_t round = 0; round < 2000; round++ ) {

		models::model made;
		stock::text why;
		int32_t points = 1 + static_cast < int32_t > ( stock::random_below ( drawn, 12 ) );
		int32_t parts = 1 + static_cast < int32_t > ( stock::random_below ( drawn, 3 ) );

		for ( int32_t v = 0; v < points; v++ ) {

			models::model_vertex one;

			for ( float& at : one.position )
				at = static_cast < float > ( stock::random_below ( drawn, 3 ) );

			made.vertices.push ( one );

		}

		for ( int32_t p = 0; p < parts; p++ ) {

			models::model_part part;
			int32_t triangles = static_cast < int32_t > ( stock::random_below ( drawn, 10 ) );

			part.first_index = made.indices.count ( );
			part.index_count = triangles * 3;

			for ( int32_t i = 0; i < triangles * 3; i++ )
				made.indices.push ( static_cast < uint32_t > ( stock::random_below ( drawn, static_cast < uint32_t > ( points ) ) ) );

			for ( int32_t left = triangles; left > 0; ) {

				int32_t one = static_cast < int32_t > ( stock::random_below ( drawn, 6 ) ) - ( stock::random_below ( drawn, 40 ) == 0 ? 3 : 0 );

				part.faces.push ( one );
				left -= stock::max ( one, 1 );

			}

			made.parts.push ( stock::move ( part ) );

		}

		bool before = models::model_valid ( made, why );

		models::rounding_apply ( made, 1 + static_cast < int32_t > ( stock::random_below ( drawn, 3 ) ) );
		sound += models::model_valid ( made, why ) == before ? 1 : 0;

	}

	report.same ( sound, 2000, "a sound model of random faces is still sound when rounded" );

}

void tests::rounding_tests ( suite& into ) {

	into.add ( "faces_come_whole_from_a_file", faces_come_whole_from_a_file );
	into.add ( "faces_give_back_their_outline", faces_give_back_their_outline );
	into.add ( "faces_are_written_whole", faces_are_written_whole );
	into.add ( "rounding_places_points_by_the_rule", rounding_places_points_by_the_rule );
	into.add ( "rounding_keeps_a_flat_sheet", rounding_keeps_a_flat_sheet );
	into.add ( "rounding_keeps_looks_and_pictures", rounding_keeps_looks_and_pictures );
	into.add ( "rounding_carries_shapes_and_skins", rounding_carries_shapes_and_skins );
	into.add ( "rounding_survives_damage", rounding_survives_damage );

}