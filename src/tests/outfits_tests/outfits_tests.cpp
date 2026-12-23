#include "tests/outfits_tests/outfits_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/stances_tests/stances_tests.h"
#include "animation/skeletal/carrying/carrying.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/kinds/kinds.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "models/loading/loading.h"
#include "models/outfits/joining/joining.h"
#include "models/outfits/paging/paging.h"
#include "models/outfits/wearing/wearing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/wearing/wearing.h"
#include "ship/bundle/bundle.h"
#include "stock/codecs/base64/base64.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/outfitting/outfitting.h"
#include "workshop/shell/shell.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"

constinit const char* const tests::outfits_test_file =
	"{ \"body\": \"body.glb\", \"page\": 256, "
	"\"slots\": [ { \"name\": \"Hat\", \"choices\": [ { \"name\": \"Cap\", \"model\": \"cap.glb\", \"hides\": [ \"Hair\" ] }, { \"name\": \"Bald\", \"hides\": [ \"Hair\" ] } ] } ], "
	"\"shapes\": [ { \"name\": \"Belly\" } ], "
	"\"tints\": [ { \"name\": \"Skin color\", \"materials\": [ \"Skin\" ] } ] }";

void tests::outfits_picture_file ( uint32_t color, stock::list < uint8_t >& out ) {

	image::picture made;

	made.create ( OUTFITS_TILE, OUTFITS_TILE, image::layout::RGBA8 );

	for ( int32_t y = 0; y < OUTFITS_TILE; y++ ) {

		for ( int32_t x = 0; x < OUTFITS_TILE; x++ ) {

			uint8_t* to = made.row ( y ) + x * 4;

			to [ 0 ] = static_cast < uint8_t > ( color >> 16 );
			to [ 1 ] = static_cast < uint8_t > ( color >> 8 );
			to [ 2 ] = static_cast < uint8_t > ( color );
			to [ 3 ] = 255;

		}

	}

	image::png_write ( made, out );

}

void tests::outfits_piece_file ( const outfits_piece& of, stock::list < uint8_t >& file ) {

	const float corners [ 4 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	figure_gltf made;
	stock::writer primitives;
	stock::writer materials;
	stock::writer images;
	stock::writer textures;
	stock::writer rest;
	int32_t drawn = figure_accessor ( made, indices, sizeof ( indices ), 5123, 6, "SCALAR" );

	for ( int32_t p = 0; p < 2; p++ ) {

		float positions [ 12 ] = { };
		float normals [ 12 ] = { };
		float moved [ 12 ] = { };
		float uvs [ 8 ] = { };
		uint8_t joints [ 16 ] = { };
		float weights [ 16 ] = { };
		stock::list < uint8_t > picture;

		for ( int32_t c = 0; c < 4; c++ ) {

			positions [ c * 3 ] = corners [ c ] [ 0 ] * 0.5f;
			positions [ c * 3 + 1 ] = of.heights [ p ] + corners [ c ] [ 1 ] * 0.5f;
			normals [ c * 3 + 2 ] = 1.0f;
			moved [ c * 3 + 2 ] = 1.0f;
			uvs [ c * 2 ] = corners [ c ] [ 0 ] * of.across;
			uvs [ c * 2 + 1 ] = corners [ c ] [ 1 ];
			joints [ c * 4 ] = static_cast < uint8_t > ( p );
			weights [ c * 4 ] = 1.0f;

		}

		primitives.add ( p > 0 ? ", " : "" ).add ( "{ \"material\": " ).number ( p ).add ( ", \"indices\": " ).number ( drawn );
		primitives.add ( ", \"attributes\": { \"POSITION\": " ).number ( figure_accessor ( made, positions, sizeof ( positions ), 5126, 4, "VEC3" ) );
		primitives.add ( ", \"NORMAL\": " ).number ( figure_accessor ( made, normals, sizeof ( normals ), 5126, 4, "VEC3" ) );
		primitives.add ( ", \"TEXCOORD_0\": " ).number ( figure_accessor ( made, uvs, sizeof ( uvs ), 5126, 4, "VEC2" ) );
		primitives.add ( ", \"JOINTS_0\": " ).number ( figure_accessor ( made, joints, sizeof ( joints ), 5121, 4, "VEC4" ) );
		primitives.add ( ", \"WEIGHTS_0\": " ).number ( figure_accessor ( made, weights, sizeof ( weights ), 5126, 4, "VEC4" ) ).add ( " }" );

		if ( of.morph )
			primitives.add ( ", \"targets\": [ { \"POSITION\": " ).number ( figure_accessor ( made, moved, sizeof ( moved ), 5126, 4, "VEC3" ) ).add ( " } ]" );

		primitives.add ( " }" );
		outfits_picture_file ( of.colors [ p ], picture );
		images.add ( p > 0 ? ", " : "" ).add ( "{ \"uri\": \"data:image/png;base64," ).add ( stock::base64_write ( picture.data ( ), picture.count ( ) ) ).add ( "\" }" );
		textures.add ( p > 0 ? ", " : "" ).add ( "{ \"source\": " ).number ( p ).add ( " }" );
		materials.add ( p > 0 ? ", " : "" ).add ( "{ \"name\": \"" ).add ( of.materials [ p ] ).add ( "\", \"pbrMetallicRoughness\": { \"baseColorTexture\": { \"index\": " ).number ( p ).add ( " } } }" );

	}

	float binds [ 32 ] = { };

	for ( int32_t j = 0; j < 2; j++ ) {

		for ( int32_t a = 0; a < 4; a++ )
			binds [ j * 16 + a * 5 ] = 1.0f;

		binds [ j * 16 + 13 ] = -of.heights [ j ];

	}

	int32_t bound = figure_accessor ( made, binds, sizeof ( binds ), 5126, 2, "MAT4" );

	rest.add ( "\"images\": [ " ).add ( images.get ( ) ).add ( " ], \"textures\": [ " ).add ( textures.get ( ) ).add ( " ], \"materials\": [ " ).add ( materials.get ( ) ).add ( " ], " );
	rest.add ( "\"skins\": [ { \"joints\": [ 0, 1 ], \"inverseBindMatrices\": " ).number ( bound ).add ( " } ], " );
	rest.add ( "\"meshes\": [ { \"primitives\": [ " ).add ( primitives.get ( ) ).add ( " ]" );

	if ( of.morph )
		rest.add ( ", \"weights\": [ 0 ], \"extras\": { \"targetNames\": [ \"" ).add ( of.morph ).add ( "\" ] }" );

	rest.add ( " } ], \"nodes\": [ { \"name\": \"" ).add ( of.joints [ 0 ] ).add ( "\", \"translation\": [ 0, " ).real ( of.heights [ 0 ] ).add ( ", 0 ], \"children\": [ 1 ] }, " );
	rest.add ( "{ \"name\": \"" ).add ( of.joints [ 1 ] ).add ( "\", \"translation\": [ 0, " ).real ( of.heights [ 1 ] - of.heights [ 0 ] ).add ( ", 0 ] }, { \"mesh\": 0, \"skin\": 0 } ], " );
	rest.add ( "\"scenes\": [ { \"nodes\": [ 0, 2 ] } ], \"scene\": 0" );
	figure_finish ( made, rest.get ( ), file );

}

bool tests::outfits_folder ( check& report, stock::text& root ) {

	stock::list < uint8_t > file;
	outfits_piece body;
	outfits_piece cap;

	if ( !report.expect ( os::folder_temp_make ( "lathe-outfits", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	body.morph = "Belly";
	cap.joints [ 0 ] = "Head";
	cap.joints [ 1 ] = "Feather";
	cap.heights [ 0 ] = 5.0f;
	cap.heights [ 1 ] = 6.0f;
	cap.materials [ 0 ] = "Felt";
	cap.materials [ 1 ] = "Plume";
	cap.colors [ 0 ] = 0x00ff00u;
	cap.colors [ 1 ] = 0xffff00u;
	cap.morph = "Belly";
	outfits_piece_file ( body, file );
	os::file_replace ( stock::path_join ( root, "body.glb" ), file.data ( ), file.count ( ) );
	outfits_piece_file ( cap, file );
	os::file_replace ( stock::path_join ( root, "cap.glb" ), file.data ( ), file.count ( ) );

	return report.expect ( os::file_replace ( stock::path_join ( root, "hero.outfit" ), outfits_test_file, stock::length ( outfits_test_file ) ) == os::file_error::NONE, "a body, a cap and an outfit are written" );

}

bool tests::outfits_open ( check& report, const stock::text& root, const char* worn, models::model& out ) {

	stock::text why;
	bool fine = models::model_load ( stock::path_join ( root, worn ), out, why );

	return report.expect ( fine, fine ? worn : why.get ( ) );

}

bool tests::outfits_find ( const models::model& in, stock::vector3 at, stock::vector3& color ) {

	for ( const models::model_part& part : in.parts ) {

		for ( int32_t i = 0; i + 2 < part.index_count; i += 6 ) {

			stock::vector3 middle;
			float uv [ 2 ] = { };

			for ( int32_t c = 0; c < 3; c += 2 ) {

				const models::model_vertex& vertex = in.vertices [ static_cast < int32_t > ( in.indices [ part.first_index + i + c ] ) ];

				middle = middle + stock::vector3 { vertex.position [ 0 ], vertex.position [ 1 ], vertex.position [ 2 ] } * 0.5f;
				uv [ 0 ] += vertex.uv [ 0 ] * 0.5f;
				uv [ 1 ] += vertex.uv [ 1 ] * 0.5f;

			}

			if ( stock::length ( middle - at ) > 0.001f )
				continue;

			image::picture read;
			image::picture plain;
			stock::text why;

			color = { part.color [ 0 ], part.color [ 1 ], part.color [ 2 ] };

			if ( part.image < 0 )
				return true;

			const models::model_image& image = in.images [ part.image ];

			if ( !image::decoding_read ( image.bytes.data ( ), image.bytes.count ( ), nullptr, read, why ) || !image::convert_for_file ( read, image::layout::RGBA8, plain ) )
				return false;

			int32_t x = stock::clamp ( static_cast < int32_t > ( uv [ 0 ] * static_cast < float > ( plain.width ) ), 0, plain.width - 1 );
			int32_t y = stock::clamp ( static_cast < int32_t > ( uv [ 1 ] * static_cast < float > ( plain.height ) ), 0, plain.height - 1 );
			const uint8_t* pixel = plain.row ( y ) + x * 4;

			color.x *= static_cast < float > ( pixel [ 0 ] ) / 255.0f;
			color.y *= static_cast < float > ( pixel [ 1 ] ) / 255.0f;
			color.z *= static_cast < float > ( pixel [ 2 ] ) / 255.0f;

			return true;

		}

	}

	return false;

}

void tests::outfits_read_write_and_refuse ( check& report ) {

	const char* wrong [ ] [ 2 ] = {
		{ "{ \"slots\": [ ] }", "an outfit needs a body, the model all else is worn over" },
		{ "{ \"body\": \"a.glb\", \"page\": 100 }", "an outfit's page is 64 to 4096 pixels wide, doubling from one size to the next" },
		{ "{ \"body\": \"a.glb\", \"slots\": [ { \"name\": \"Hat\" } ], \"tints\": [ { \"name\": \"Hat\" } ] }", "Hat names two things of the outfit" },
		{ "{ \"body\": \"a.glb\", \"slots\": [ { \"name\": \"A&B\" } ] }", "every slot, shape and tint needs a name, without = & ? or %" },
		{ "{ \"body\": \"a.glb\", \"slots\": [ { \"name\": \"Hat\", \"usual\": \"Cap\" } ] }", "Hat usually has Cap, which is not one of its choices" },
		{ "{ \"body\": \"a.glb\", \"shapes\": [ { \"name\": \"Nose\", \"low\": 1, \"high\": 0 } ] }", "shape Nose needs a low below its high, and a usual between them" },
		{ "{ \"body\": \"a.glb\", \"tints\": [ { \"name\": \"Skin\", \"usual\": \"red\" } ] }", "tint Skin needs a usual color of six digits, such as c08a5e" },
		{ "body", "the outfit file is not JSON" }
	};
	models::outfit made;
	models::outfit again;
	stock::text why;
	stock::text first;
	stock::text second;

	bool read = models::outfits_read ( outfits_test_file, stock::length ( outfits_test_file ), made, why );

	report.expect ( read && made.slots.count ( ) == 1 && made.slots [ 0 ].choices.count ( ) == 2 && made.shapes.count ( ) == 1 && made.shapes [ 0 ].morphs.count ( ) == 1 && made.tints.count ( ) == 1 && made.page == 256, read ? "an outfit file is read" : why.get ( ) );
	models::outfits_write ( made, first );
	report.expect ( models::outfits_read ( first.get ( ), first.size ( ), again, why ), why.get ( ) );
	models::outfits_write ( again, second );
	report.expect ( first == second, "and written the same each time" );

	for ( const auto& one : wrong ) {

		stock::text said;

		report.expect ( !models::outfits_read ( one [ 0 ], stock::length ( one [ 0 ] ), made, said ) && said == one [ 1 ], said.get ( ) );

	}

}

void tests::outfits_say_what_is_worn_in_their_path ( check& report ) {

	models::outfit of;
	models::outfit_worn worn;
	stock::text why;
	stock::text path ( "art/hero.outfit?Hat=Cap&Belly=0.400&Skin color=c08a5e" );

	models::outfits_read ( outfits_test_file, stock::length ( outfits_test_file ), of, why );
	report.expect ( models::outfits_is ( path ) && models::outfits_bare ( path ) == "art/hero.outfit" && models::loading_known ( path ) && content::kinds_of ( path ) == content::asset_kind::MODEL, "an outfit is a model whatever its path says is worn" );
	report.expect ( !models::outfits_is ( stock::text ( "art/hero.glb" ) ) && models::outfits_bare ( stock::text ( "art/hero.glb" ) ) == "art/hero.glb", "and other models are left alone" );
	report.expect ( models::outfits_worn ( of, models::outfits_words ( path ), worn, why ) && worn.choices [ 0 ] == 0 && stock::abs ( worn.shapes [ 0 ] - 0.4f ) < 0.0001f && worn.tints [ 0 ] == 0xc08a5eu, "a slot, a shape and a tint are read from it" );
	report.expect ( models::outfits_path ( models::outfits_bare ( path ), of, worn ) == path, "and written back as they were" );
	models::outfits_usual ( of, worn );
	report.expect ( models::outfits_path ( stock::text ( "hero.outfit" ), of, worn ) == "hero.outfit", "what is usual needs no words" );
	report.expect ( !models::outfits_worn ( of, stock::text ( "Boots=Red&Belly=7&Hat=Bald" ), worn, why ) && why == "the outfit has no slot, shape or tint called Boots" && worn.choices [ 0 ] == 1 && worn.shapes [ 0 ] == 1.0f, "what the outfit lost is passed over and named; a shape stays within its limits" );

}

void tests::outfits_pieces_follow_the_bodys_joints ( check& report ) {

	stock::text root;
	models::model bare;
	models::model worn;
	stock::vector3 color;

	if ( outfits_folder ( report, root ) && outfits_open ( report, root, "hero.outfit", bare ) && outfits_open ( report, root, "hero.outfit?Hat=Cap", worn ) ) {

		int32_t head = -1;
		int32_t feather = -1;
		int32_t heads = 0;

		for ( int32_t n = 0; n < worn.nodes.count ( ); n++ ) {

			head = worn.nodes [ n ].name == "Head" ? n : head;
			heads += worn.nodes [ n ].name == "Head" ? 1 : 0;
			feather = worn.nodes [ n ].name == "Feather" ? n : feather;

		}

		report.expect ( bare.skins.count ( ) == 1 && worn.skins.count ( ) == 1 && heads == 1 && feather >= 0 && worn.nodes [ feather ].parent == head, "the cap is worn on the body's own head, and its feather's joint is added under it" );
		report.expect ( outfits_find ( worn, { 0.25f, 1.25f, 0.0f }, color ), "a cap made at another height sits at the body's head" );
		report.expect ( outfits_find ( worn, { 0.25f, 2.25f, 0.0f }, color ), "and its feather above it" );
		report.expect ( feather >= 0 && stock::abs ( worn.nodes [ feather ].rest_world.columns [ 3 ].y - 2.0f ) < 0.0001f, "where the feather's joint rests" );

		bool bound = worn.binds.count ( ) == worn.vertices.count ( );

		for ( const models::model_bind& bind : worn.binds )
			bound = bound && bind.skin == 0 && bind.joints [ 0 ] < worn.skins [ 0 ].joints.count ( );

		report.expect ( bound && worn.skins [ 0 ].joints.count ( ) == worn.skins [ 0 ].inverse_binds.count ( ), "every point leans on a joint of the one skin" );

	}

	os::folder_remove_tree ( root );

}

void tests::outfits_hide_what_is_covered ( check& report ) {

	stock::text root;
	models::model bare;
	models::model worn;
	models::model bald;
	stock::vector3 color;

	if ( outfits_folder ( report, root ) && outfits_open ( report, root, "hero.outfit", bare ) && outfits_open ( report, root, "hero.outfit?Hat=Cap", worn ) && outfits_open ( report, root, "hero.outfit?Hat=Bald", bald ) ) {

		report.expect ( bare.vertices.count ( ) == 8 && worn.vertices.count ( ) == 12 && bald.vertices.count ( ) == 4, "hair under a cap is gone, with its points" );
		report.expect ( outfits_find ( worn, { 0.25f, 0.25f, 0.0f }, color ) && !outfits_find ( bald, { 0.25f, 1.25f, 0.0f }, color ), "the rest of the body stays" );

	}

	os::folder_remove_tree ( root );

}

void tests::outfits_shapes_move_the_body_and_what_is_worn ( check& report ) {

	stock::text root;
	models::model worn;
	stock::vector3 color;

	if ( outfits_folder ( report, root ) && outfits_open ( report, root, "hero.outfit?Hat=Cap&Belly=0.5", worn ) ) {

		report.expect ( outfits_find ( worn, { 0.25f, 0.25f, 0.5f }, color ) && outfits_find ( worn, { 0.25f, 1.25f, 0.5f }, color ), "half of a shape moves the body and the cap half the way" );
		report.expect ( worn.morphs.empty ( ), "and nothing is left to blend while it plays" );

		bool still = true;

		for ( const models::model_node& node : worn.nodes )
			for ( float weight : node.weights )
				still = still && weight == 0.0f;

		report.expect ( still && worn.binds [ 0 ].position [ 2 ] == 0.5f, "the skin moves from the new shape" );

	}

	os::folder_remove_tree ( root );

}

void tests::outfits_paint_one_picture_for_all ( check& report ) {

	stock::text root;
	models::model worn;
	stock::vector3 skin;
	stock::vector3 felt;
	stock::vector3 plume;

	if ( outfits_folder ( report, root ) && outfits_open ( report, root, "hero.outfit?Hat=Cap&Skin color=808080", worn ) ) {

		report.expect ( worn.parts.count ( ) == 1 && worn.images.count ( ) == 1 && worn.parts [ 0 ].index_count == 18, "three materials are drawn at once with one picture" );
		report.expect ( outfits_find ( worn, { 0.25f, 0.25f, 0.0f }, skin ) && stock::length ( skin - stock::vector3 { 128.0f / 255.0f, 0.0f, 0.0f } ) < 0.01f, "the tinted skin has its color" );
		report.expect ( outfits_find ( worn, { 0.25f, 1.25f, 0.0f }, felt ) && felt.y > 0.99f && felt.x < 0.01f, "the cap keeps its own" );
		report.expect ( outfits_find ( worn, { 0.25f, 2.25f, 0.0f }, plume ) && plume.x > 0.99f && plume.y > 0.99f && plume.z < 0.01f, "and the feather too" );

		bool inside = true;

		for ( const models::model_vertex& vertex : worn.vertices )
			inside = inside && vertex.uv [ 0 ] > 0.0f && vertex.uv [ 0 ] < 1.0f && vertex.uv [ 1 ] > 0.0f && vertex.uv [ 1 ] < 1.0f;

		report.expect ( inside, "every point looks inside the picture" );

	}

	os::folder_remove_tree ( root );

}

void tests::outfits_repeat_a_picture_that_tiles ( check& report ) {

	stock::text root;
	stock::list < uint8_t > file;
	models::model twice;
	models::model often;
	outfits_piece body;
	stock::vector3 color;

	if ( outfits_folder ( report, root ) ) {

		body.across = 2.0f;
		outfits_piece_file ( body, file );
		os::file_replace ( stock::path_join ( root, "body.glb" ), file.data ( ), file.count ( ) );

		if ( outfits_open ( report, root, "hero.outfit", twice ) )
			report.expect ( twice.parts.count ( ) == 1 && outfits_find ( twice, { 0.25f, 0.25f, 0.0f }, color ) && color.x > 0.99f && color.z < 0.01f, "a picture that repeats twice is painted twice" );

		body.across = 40.0f;
		outfits_piece_file ( body, file );
		os::file_replace ( stock::path_join ( root, "body.glb" ), file.data ( ), file.count ( ) );

		if ( outfits_open ( report, root, "hero.outfit", often ) )
			report.expect ( often.parts.count ( ) == 2 && often.images.count ( ) == 2, "one that repeats forty times keeps its own picture" );

	}

	os::folder_remove_tree ( root );

}

void tests::outfits_are_read_again_when_a_piece_changes ( check& report ) {

	stock::text root;
	stock::list < stock::text > beside;

	if ( outfits_folder ( report, root ) ) {

		stock::text full = stock::path_normalize ( stock::path_join ( root, "hero.outfit?Hat=Cap" ) );

		models::loading_side_files ( full, beside );
		report.expect ( beside.count ( ) == 2 && beside.has ( stock::text ( "body.glb" ) ) && beside.has ( stock::text ( "cap.glb" ) ), "an outfit needs its body and its pieces beside it" );
		report.expect ( models::outfits_rests_on ( full, stock::path_normalize ( stock::path_join ( root, "cap.glb" ) ) ) && models::outfits_rests_on ( full, models::outfits_bare ( full ) ) && !models::outfits_rests_on ( full, stock::path_normalize ( stock::path_join ( root, "tree.glb" ) ) ), "and is read again when one of them or the outfit itself changes" );
		beside.clear ( );
		animation::carrying_files ( root, stock::text ( "hero.outfit?Hat=Cap" ), beside );
		report.expect ( beside.has ( stock::text ( "body.glb" ) ) && beside.has ( stock::text ( "cap.glb" ) ), "a shipped game takes them along" );
		animation::shelf_open ( root );

		const animation::shelf_model* before = animation::shelf_model_find ( "hero.outfit?Hat=Cap" );

		report.expect ( before && !before->failed && before->bones.joints.count ( ) >= 3, "the shelf knows the skeleton of what is worn" );
		animation::shelf_forget ( "cap.glb" );
		report.expect ( animation::shelf_now.open->models.empty ( ), "and forgets it when the cap changes" );
		animation::shelf_close ( );

	}

	os::folder_remove_tree ( root );

}

void tests::outfits_ship_as_they_are_with_their_pieces ( check& report ) {

	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;
	stock::text out;

	if ( !outfits_folder ( report, root ) || !report.expect ( os::folder_temp_make ( "lathe-outfit-ship", out ) == os::file_error::NONE, "a folder to build in is made" ) )
		return;

	asked.content = root;
	asked.build = out;

	report.expect ( ship::ship_scene_assets ( asked, stock::text ( "lathe scene 1\n@1 entity\n@1 model_3d.path \"hero.outfit?Hat=Cap\"\n" ), made ), made.problem.empty ( ) ? "a level shows a character in the cap" : made.problem.get ( ) );

	bool outfit = false;
	bool cap = false;

	for ( const content::billet_source& one : made.packed ) {

		outfit = outfit || ( one.path == "hero.outfit" && one.file.ends ( "hero.outfit" ) );
		cap = cap || one.path == "cap.glb";

	}

	report.expect ( outfit, "the outfit ships as its own file, so a character can still change" );
	report.expect ( cap, "and what it can wear comes along" );
	os::folder_remove_tree ( root );
	os::folder_remove_tree ( out );

}

bool tests::outfits_bench_open ( check& report, figures_bench& made, workshop::project& game ) {

	const char* names [ 2 ] = { "body.glb", "cap.glb" };
	stock::list < uint8_t > file;
	stock::text root;

	if ( !figures_bench_open ( report, made ) || !outfits_folder ( report, root ) )
		return false;

	for ( const char* name : names ) {

		os::file_load ( stock::path_join ( root, name ), file );
		os::file_replace ( stock::path_join ( made.root, name ), file.data ( ), file.count ( ) );

	}

	os::folder_remove_tree ( root );
	game.file = stock::path_join ( made.root, "game.project" );
	made.at.game = &game;

	return report.expect ( workshop::journal_set ( made.bench.doc, made.hero, "model_3d.path", "\"body.glb\"" ), "an entity is given the body" );

}

stock::text tests::outfits_bench_path ( const figures_bench& made ) {

	return workshop::outfitting_path ( made.bench.game, world::scenes_find ( made.bench.game, made.hero ) );

}

void tests::outfit_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;
	workshop::project game;

	if ( !outfits_bench_open ( report, made, game ) ) {

		figures_bench_close ( made );

		return;

	}

	auto act = [ & ] ( const char* action, const char* rest ) { return figures_act ( made, borrowing_line ( made, action, rest ).get ( ) ); };
	auto fine = [ & ] ( const char* action, const char* rest ) {

		workshop::action_result done = act ( action, rest );

		return report.expect ( done.fine, done.fine ? action : done.message.get ( ) );

	};

	stock::text file = stock::path_join ( made.root, "body.outfit" );

	report.expect ( !act ( "outfit_read", "" ).fine, "a plain model has no outfit to read" );
	fine ( "outfit_new", "" );
	report.expect ( outfits_bench_path ( made ) == "body.outfit" && os::file_exists ( file ), "Component, Outfit puts one around the model" );
	fine ( "outfit_piece", "slot=Hat model=cap.glb choice=Cap hides=\"Hair, Skin\"" );
	fine ( "outfit_shape", "name=Belly usual=0.25" );
	fine ( "outfit_tint", "name=Skin usual=c08a5e" );
	report.expect ( !act ( "outfit_wear", "name=Hat value=Crown" ).fine && !act ( "outfit_wear", "name=Boots value=Red" ).fine && !act ( "outfit_shape", "name=Belly low=2" ).fine && !act ( "outfit_piece", "slot=Hat choice=Crown model=gone.glb" ).fine, "what does not hold is refused" );
	fine ( "outfit_wear", "name=Hat value=Cap" );
	fine ( "outfit_wear", "name=Belly value=1" );
	report.expect ( outfits_bench_path ( made ) == "body.outfit?Hat=Cap&Belly=1.000", outfits_bench_path ( made ).get ( ) );
	report.expect ( figures_act ( made, "edit_undo" ).fine && outfits_bench_path ( made ) == "body.outfit?Hat=Cap", "each is one step back" );
	fine ( "outfit_usual", "" );
	report.expect ( outfits_bench_path ( made ) == "body.outfit" && act ( "outfit_read", "" ).value.find ( "\"usual\":\"Cap\"" ) >= 0, "Keep as usual moves what is worn into the file" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && outfits_bench_path ( made ) == "body.outfit?Hat=Cap", "one undo takes both back" );
	fine ( "outfit_remove", "name=Hat" );
	report.expect ( outfits_bench_path ( made ) == "body.outfit", "a removed slot is no longer worn" );

	for ( int32_t i = 0; i < 6; i++ )
		figures_act ( made, "edit_undo" );

	report.expect ( outfits_bench_path ( made ) == "body.glb" && !os::file_exists ( file ), "undoing it all leaves the plain model and no file" );
	report.expect ( workshop::outfitting_near ( stock::text ( "art/hero.outfit" ), stock::text ( "art/hats/cap.glb" ) ) == "hats/cap.glb" && workshop::outfitting_near ( stock::text ( "art/hero.outfit" ), stock::text ( "cap.glb" ) ).size ( ) == 10, "a piece is named from the outfit's folder" );
	figures_bench_close ( made );

}

bool tests::outfits_bench_dress ( check& report, figures_bench& made ) {

	const char* steps [ 4 ] [ 2 ] = { { "outfit_new", "" }, { "outfit_piece", "slot=Hat model=cap.glb choice=Cap hides=Hair" }, { "outfit_shape", "name=Belly" }, { "outfit_tint", "name=Skin" } };

	for ( const auto& step : steps ) {

		workshop::action_result done = figures_act ( made, borrowing_line ( made, step [ 0 ], step [ 1 ] ).get ( ) );

		if ( !report.expect ( done.fine, done.fine ? step [ 0 ] : done.message.get ( ) ) )
			return false;

	}

	return true;

}

void tests::outfits_are_worn_by_the_game_and_rewind ( check& report ) {

	figures_bench made;
	workshop::project game;

	if ( !outfits_bench_open ( report, made, game ) || !outfits_bench_dress ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& in = made.bench.game;
	world::entity hero = world::scenes_find ( in, made.hero );
	lathe::wear_3d wear;
	world::snapshot start;

	world::cells_put ( in, hero, in.types.wear_3d, wear );
	world::snapshot_take ( in, start );
	play::wearing_tick ( in );
	report.expect ( outfits_bench_path ( made ) == "body.outfit", "a game that asks for nothing changes nothing" );
	report.expect ( wear.wear ( "Hat", "Cap" ) && wear.shape ( "Belly", 3.0f ) && wear.tint ( "Skin", 0xc08a5eu ) && wear.wear ( "Boots", "Red" ), "a game asks for a hat, a shape and a color" );
	world::cells_put ( in, hero, in.types.wear_3d, wear );
	play::wearing_tick ( in );

	stock::text worn = outfits_bench_path ( made );

	report.expect ( worn == "body.outfit?Hat=Cap&Belly=1.000&Skin=c08a5e", worn.get ( ) );
	play::wearing_tick ( in );
	report.expect ( outfits_bench_path ( made ) == worn, "it is put on once, within its limits, and a slot the outfit lacks is passed over" );
	wear.wear ( "Hat", nullptr );
	world::cells_put ( in, hero, in.types.wear_3d, wear );
	play::wearing_tick ( in );
	report.expect ( outfits_bench_path ( made ) == "body.outfit?Belly=1.000&Skin=c08a5e", "the hat comes off again" );
	world::snapshot_restore ( in, start );
	report.expect ( outfits_bench_path ( made ) == "body.outfit", "going back takes the clothes back" );

	for ( int32_t i = 0; i < 40; i++ )
		wear.shape ( stock::writer ( ).add ( "Shape " ).number ( i ).get ( ), 1.0f );

	report.expect ( !wear.shape ( "One more", 1.0f ) && wear.shape ( "Belly", 0.5f ), "when it is full, new names are refused and known ones still change" );
	figures_bench_close ( made );

}

void tests::outfit_rows_wear_and_edit_in_the_inspector ( check& report ) {

	figures_bench made;
	workshop::project game;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > plain_bytes;
	fonts::face font;
	fonts::face plain;

	if ( !outfits_bench_open ( report, made, game ) || !outfits_bench_dress ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Hat" ) && shell_node ( shell, gui::node_kind::TEXT, "Belly" ) && shell_node ( shell, gui::node_kind::FIELD, "ffffff" ), "the inspector lists what the outfit offers" );
	shell_click ( shell, gui::node_kind::CHOICE, "None" );
	shell_click ( shell, gui::node_kind::MENU_ITEM, "Cap" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( outfits_bench_path ( made ) == "body.outfit?Hat=Cap", outfits_bench_path ( made ).get ( ) );
	shell_click ( shell, gui::node_kind::BUTTON, "Keep as usual" );
	report.expect ( outfits_bench_path ( made ) == "body.outfit", "Keep as usual moves the cap into the file" );
	report.expect ( !shell_node ( shell, gui::node_kind::BUTTON, "Remove piece" ), "what changes the file is out of the way" );
	shell_click ( shell, gui::node_kind::BUTTON, "Edit" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::FIELD, "Hair" ) && shell_node ( shell, gui::node_kind::BUTTON, "Remove piece" ) && shell_node ( shell, gui::node_kind::BUTTON, "Remove tint" ), "until Edit shows it" );

	stock::writer wide;
	int32_t notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, wide );

	report.expect ( notes == 0, notes == 0 ? "at 1920 by 1080 nothing it shows is cut off, even in the widest font" : wide.get ( ) );

	if ( fonts::system_text ( plain_bytes, plain ) ) {

		stock::writer small;

		shell.font = &plain;
		notes = shell_audit_notes ( shell, 1100.0f, 700.0f, small );
		report.expect ( notes == 0, notes == 0 ? "nor at 1100 by 700 in the font the editor uses" : small.get ( ) );
		shell.font = &font;

	}

	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	stances_press ( shell, "Remove tint" );
	report.expect ( !shell_node ( shell, gui::node_kind::FIELD, "ffffff" ), "and Remove tint takes the color out" );
	figures_bench_close ( made );

}

void tests::outfits_tests ( suite& into ) {

	into.add ( "outfits_read_write_and_refuse", outfits_read_write_and_refuse );
	into.add ( "outfits_say_what_is_worn_in_their_path", outfits_say_what_is_worn_in_their_path );
	into.add ( "outfits_pieces_follow_the_bodys_joints", outfits_pieces_follow_the_bodys_joints );
	into.add ( "outfits_hide_what_is_covered", outfits_hide_what_is_covered );
	into.add ( "outfits_shapes_move_the_body_and_what_is_worn", outfits_shapes_move_the_body_and_what_is_worn );
	into.add ( "outfits_paint_one_picture_for_all", outfits_paint_one_picture_for_all );
	into.add ( "outfits_repeat_a_picture_that_tiles", outfits_repeat_a_picture_that_tiles );
	into.add ( "outfits_are_read_again_when_a_piece_changes", outfits_are_read_again_when_a_piece_changes );
	into.add ( "outfits_ship_as_they_are_with_their_pieces", outfits_ship_as_they_are_with_their_pieces );
	into.add ( "outfit_actions_edit_the_file_and_undo", outfit_actions_edit_the_file_and_undo );
	into.add ( "outfits_are_worn_by_the_game_and_rewind", outfits_are_worn_by_the_game_and_rewind );
	into.add ( "outfit_rows_wear_and_edit_in_the_inspector", outfit_rows_wear_and_edit_in_the_inspector );

}