#include "tests/fbx_writing_tests/fbx_writing_tests.h"
#include "tests/fbx_tests/fbx_tests.h"
#include "tests/fixtures_tests/fixtures_tests.h"
#include "tests/glb_tests/glb_tests.h"
#include "tests/models_tests/models_tests.h"
#include "image/picture/picture.h"
#include "image/png/png.h"
#include "image/tga/tga.h"
#include "models/fbx/reading/reading.h"
#include "models/fbx/writing/writing.h"
#include "models/gltf/gltf.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

bool tests::fbx_writing_round ( const models::model& from, models::model& out, stock::list < uint8_t >& file, stock::text& why ) {

	return models::fbx_write ( from, file, why ) && models::fbx_read ( file.data ( ), file.count ( ), stock::text ( ), out, why );

}

void tests::fbx_writing_model ( int32_t which, models::model& out, check& report ) {

	stock::list < uint8_t > file;
	fbx_out tree;
	stock::text why;
	bool fine = false;

	if ( which == 0 )
		models_door_glb ( file );

	if ( which == 1 )
		models_skin_glb ( false, file );

	if ( which < 2 )
		fine = models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), out, why );

	if ( which == 2 )
		fbx_bend_tree ( tree, 0 );

	if ( which == 3 )
		fbx_nodes_tree ( tree );

	if ( which >= 2 )
		fine = fbx_tree_read ( tree, 7400, false, stock::text ( ), out, why );

	report.expect ( fine, fine ? "a model to write is made" : why.get ( ) );

}

void tests::fbx_writing_keeps_bent_and_moving_models ( check& report ) {

	for ( int32_t which = 0; which < 4; which++ ) {

		stock::list < uint8_t > file;
		stock::list < uint8_t > again;
		models::model made;
		models::model back;
		models::model twice;
		stock::text why;

		fbx_writing_model ( which, made, report );

		bool fine = fbx_writing_round ( made, back, file, why );

		if ( !report.expect ( fine, fine ? "a model is written as FBX and read back" : why.get ( ) ) )
			return;

		bool same = back.nodes.count ( ) == made.nodes.count ( ) && back.skins.count ( ) == made.skins.count ( ) && back.parts.count ( ) == made.parts.count ( );

		for ( int32_t n = 0; same && n < made.nodes.count ( ); n++ )
			same = back.nodes [ n ].name == made.nodes [ n ].name && back.nodes [ n ].parent == made.nodes [ n ].parent;

		report.expect ( same, "with its nodes, their names and parents, its skins and its parts" );
		report.expect ( glb_apart ( made, back, -1 ) < 0.0001f, "every corner is where it was and faces the way it did" );

		for ( int32_t c = 0; c < made.clips.count ( ); c++ ) {

			report.expect ( c < back.clips.count ( ) && back.clips [ c ].name == made.clips [ c ].name && stock::abs ( back.clips [ c ].length - made.clips [ c ].length ) < 0.00001f, "a clip keeps its name and length" );
			report.expect ( glb_apart ( made, back, c ) < 0.0005f, "and moves every corner the same way" );

		}

		report.expect ( fbx_writing_round ( back, twice, again, why ) && glb_apart ( made, twice, -1 ) < 0.0001f, "and writing what was read changes nothing more" );

	}

}

void tests::fbx_writing_keeps_shapes_and_mirrors ( check& report ) {

	fbx_out tree;
	stock::list < uint8_t > file;
	models::model made;
	models::model back;
	stock::text why;

	fbx_shapes_tree ( tree, false );

	bool fine = fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why ) && fbx_writing_round ( made, back, file, why );

	if ( !report.expect ( fine, fine ? "a face with blend shapes is written and read back" : why.get ( ) ) )
		return;

	bool named = back.nodes [ 0 ].morph_names.count ( ) == 3 && back.nodes [ 0 ].morph_names [ 1 ] == "Open 40" && stock::abs ( back.nodes [ 0 ].weights [ 0 ] - 0.25f ) < 0.000001f;

	report.expect ( named, "with its shapes' names and weights" );
	report.expect ( glb_apart ( made, back, -1 ) < 0.0001f, "at rest" );
	report.expect ( glb_apart ( made, back, 0 ) < 0.0001f, "and in motion" );

	for ( models::model_node& node : made.nodes ) {

		node.matrix = stock::scaling ( { -2.0f, 1.0f, 3.0f } ) * node.matrix;
		stock::transform_from_matrix ( node.matrix, node.rest );
		node.matrix = stock::transform_matrix ( node.rest );
		node.rest_world = node.matrix;
		stock::invert ( node.rest_world, node.rest_inverse );

	}

	made.clips.clear ( );

	for ( models::model_part& part : made.parts )
		part.faces.clear ( );

	report.expect ( fbx_writing_round ( made, back, file, why ) && back.nodes [ 0 ].rest.scale.x * back.nodes [ 0 ].rest.scale.y * back.nodes [ 0 ].rest.scale.z < 0.0f, "a node that mirrors still does" );
	report.expect ( glb_apart ( made, back, -1 ) < 0.0001f, "and keeps its corners in their order" );

}

void tests::fbx_writing_keeps_materials_and_pictures ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > png;
	stock::list < uint8_t > tga;
	models::model made;
	models::model back;
	image::picture small;
	image::picture read;
	models::model_image picture;
	stock::text why;

	fbx_writing_model ( 0, made, report );
	small.create ( 2, 1, image::layout::RGBA8 );
	small.pixels [ 0 ] = 200;
	small.pixels [ 3 ] = 255;
	small.pixels [ 5 ] = 90;
	small.pixels [ 7 ] = 255;
	image::png_write ( small, png );
	image::tga_write ( small, tga );
	made.images.clear ( );
	picture.name = stock::text ( "maps/stone.png" );
	picture.bytes = png;
	made.images.push ( picture );
	picture.name = stock::text ( "maps/gloss.tga" );
	picture.bytes = tga;
	made.images.push ( picture );
	picture.bytes.resize ( 3 );
	made.images.push ( picture );

	models::model_part& part = made.parts [ 0 ];

	part.material = stock::text ( "Stone \"old\"" );
	part.image = -1;
	part.bumps = 0;
	part.glow_image = 2;
	part.bump_scale = 0.5f;
	part.color [ 0 ] = 0.25f;
	part.color [ 1 ] = 0.5f;
	part.color [ 2 ] = 0.75f;
	part.color [ 3 ] = 0.625f;
	part.metal = 0.75f;
	part.rough = 0.125f;
	part.glow [ 0 ] = 8.0f;
	part.glow [ 1 ] = 2.0f;

	bool fine = fbx_writing_round ( made, back, file, why );

	if ( !report.expect ( fine, fine ? "its material is written and read back" : why.get ( ) ) )
		return;

	const models::model_part& got = back.parts [ 0 ];

	report.expect ( got.material == part.material && stock::abs ( got.metal - 0.75f ) < 0.00001f && stock::abs ( got.rough - 0.125f ) < 0.00001f && got.bump_scale == 0.5f, "a material keeps its name, metal, roughness and bump" );

	for ( int32_t k = 0; k < 4; k++ )
		report.expect ( stock::abs ( got.color [ k ] - part.color [ k ] ) < 0.00001f, "its color" );

	for ( int32_t k = 0; k < 3; k++ )
		report.expect ( stock::abs ( got.glow [ k ] - part.glow [ k ] ) < 0.00001f, "and a glow brighter than white" );

	report.expect ( got.bumps >= 0 && got.glow_image < 0 && back.images [ got.bumps ].bytes.count ( ) == png.count ( ) && stock::path_stem ( back.images [ got.bumps ].name ) == "stone", "a PNG goes in as it is, and a picture that cannot be read is left out" );
	part.image = 1;
	part.glow_image = 1;

	for ( int32_t k = 0; k < 3; k++ )
		part.color [ k ] = 0.5f;

	report.expect ( fbx_writing_round ( made, back, file, why ) && back.images.count ( ) == 2 && back.parts [ 0 ].image == back.parts [ 0 ].glow_image, "a picture used twice is written once" );
	report.expect ( stock::abs ( back.parts [ 0 ].color [ 1 ] - 0.5f ) < 0.00001f, "a gray over a picture stays" );

	if ( back.parts [ 0 ].image < 0 )
		return;

	const stock::list < uint8_t >& turned = back.images [ back.parts [ 0 ].image ].bytes;

	report.expect ( image::png_read ( turned.data ( ), turned.count ( ), read ) == image::status::OK && read.width == 2 && read.pixels [ 0 ] == 200 && read.pixels [ 5 ] == 90, "and other pictures are turned into PNG" );

}

void tests::fbx_writing_keeps_cameras_and_lights ( check& report ) {

	fbx_out tree;
	stock::list < uint8_t > file;
	models::model made;
	models::model back;
	stock::text why;

	fixtures_tree ( tree, true );

	bool fine = fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why ) && fbx_writing_round ( made, back, file, why ) && back.lamps.count ( ) == 3 && back.cameras.count ( ) == 1;

	if ( !report.expect ( fine, fine ? "cameras and lights are written and read back" : why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		const models::model_lamp& a = made.lamps [ i ];
		const models::model_lamp& b = back.lamps [ i ];
		stock::vector3 way = fixtures_ahead ( made, a.node, a.ahead, a.up );
		bool lit = a.kind == b.kind && stock::abs ( a.strength - b.strength ) < 0.001f * stock::max ( a.strength, 1.0f ) && ( i == 0 || stock::abs ( a.range - b.range ) < 0.001f * a.range ) && ( i != 2 || ( stock::abs ( a.cone - b.cone ) < 0.001f && stock::abs ( a.inner - b.inner ) < 0.001f ) );

		report.expect ( lit && fixtures_near ( fixtures_ahead ( back, b.node, b.ahead, b.up ), way.x, way.y, way.z ), "a light keeps its kind, strength, reach, cone and way" );

	}

	const models::model_camera& a = made.cameras [ 0 ];
	const models::model_camera& b = back.cameras [ 0 ];
	stock::vector3 seen = fixtures_ahead ( made, a.node, a.ahead, a.up );
	stock::vector3 over = fixtures_ahead ( made, a.node, a.up, a.ahead );

	report.expect ( stock::abs ( a.field - b.field ) < 0.001f && stock::abs ( a.near - b.near ) < 0.00001f && stock::abs ( a.far - b.far ) < 0.01f, "a camera keeps its field and planes" );
	report.expect ( fixtures_near ( fixtures_ahead ( back, b.node, b.ahead, b.up ), seen.x, seen.y, seen.z ) && fixtures_near ( fixtures_ahead ( back, b.node, b.up, b.ahead ), over.x, over.y, over.z ), "and looks the same way, the same way up" );

}

stock::quaternion tests::fbx_writing_turned ( const double* degrees ) {

	stock::quaternion x = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, static_cast < float > ( stock::radians ( degrees [ 0 ] ) ) );
	stock::quaternion y = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, static_cast < float > ( stock::radians ( degrees [ 1 ] ) ) );
	stock::quaternion z = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, static_cast < float > ( stock::radians ( degrees [ 2 ] ) ) );

	return z * y * x;

}

void tests::fbx_writing_turns_never_jump ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 41 );
	double before [ 3 ] = { 0.0, 0.0, 0.0 };
	float worst = 0.0f;
	double farthest = 0.0;

	for ( int32_t i = 0; i < FBX_WRITING_TURNS; i++ ) {

		float around = static_cast < float > ( i ) * 0.05f;
		stock::quaternion turn = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, around ) * stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, around * 0.5f );
		double degrees [ 3 ] = { };

		models::fbx_turn_degrees ( turn, before, degrees );
		worst = stock::max ( worst, 1.0f - stock::abs ( stock::dot ( fbx_writing_turned ( degrees ), turn ) ) );

		for ( int32_t k = 0; k < 3; k++ ) {

			farthest = stock::max ( farthest, stock::abs ( degrees [ k ] - before [ k ] ) );
			before [ k ] = degrees [ k ];

		}

	}

	report.expect ( worst < 0.00001f, "three angles stand for the same turn" );
	report.expect ( farthest < 3.0, "and go on past half a circle without a jump" );
	worst = 0.0f;

	for ( int32_t i = 0; i < FBX_WRITING_TURNS; i++ ) {

		double way [ 3 ] = { static_cast < double > ( stock::random_range ( dice, -170, 170 ) ), i % 2 == 0 ? 90.0 : -90.0, 0.0 };
		double degrees [ 3 ] = { };

		before [ 2 ] = static_cast < double > ( stock::random_range ( dice, -170, 170 ) );
		models::fbx_turn_degrees ( fbx_writing_turned ( way ), before, degrees );
		worst = stock::max ( worst, 1.0f - stock::abs ( stock::dot ( fbx_writing_turned ( degrees ), fbx_writing_turned ( way ) ) ) );

	}

	report.expect ( worst < 0.00001f, "straight up and down too, where two of the angles turn the same way" );

}

void tests::fbx_writing_welds_points_and_counts_objects ( check& report ) {

	models::model made;
	models::model back;
	models::model_vertex corner;
	models::model_part part;
	stock::list < uint8_t > file;
	models::fbx_document document;
	stock::text why;
	const uint32_t order [ 6 ] = { 0, 1, 2, 3, 5, 4 };

	for ( int32_t i = 0; i < 6; i++ ) {

		corner.position [ 0 ] = i % 3 == 1 ? 1.0f : 0.0f;
		corner.position [ 1 ] = i % 3 == 2 ? 1.0f : 0.0f;
		corner.normal [ 1 ] = 0.0f;
		corner.normal [ 2 ] = i < 3 ? 1.0f : -1.0f;
		made.vertices.push ( corner );

	}

	made.indices.add ( order, 6 );
	part.index_count = 6;
	made.parts.push ( part );

	bool fine = fbx_writing_round ( made, back, file, why ) && models::fbx_parse ( file.data ( ), file.count ( ), document, why );

	if ( !report.expect ( fine, fine ? "a model with no nodes is written and read back" : why.get ( ) ) )
		return;

	int32_t objects = models::fbx_child ( document, 0, "Objects" );
	int32_t mesh = models::fbx_child ( document, objects, "Geometry" );
	int32_t counted = models::fbx_child ( document, models::fbx_child ( document, 0, "Definitions" ), "Count" );
	const models::fbx_value* points = models::fbx_array_of ( document, mesh, "Vertices" );

	report.expect ( points && points->count == 9 && back.vertices.count ( ) == 6 && glb_apart ( made, back, -1 ) == 0.0f, "corners at one place share one point, and keep their own way to face" );
	report.same ( static_cast < int32_t > ( models::fbx_whole_of ( document, counted, 0, 0 ) ), 4, "the file counts its settings, model, mesh and material" );
	report.same ( ( file.count ( ) - FBX_RECORDS_ALIGN - FBX_RECORDS_GAP - 4 ) % FBX_RECORDS_ALIGN, 0, "and what closes it starts at a multiple of 16 bytes" );

}

void tests::fbx_writing_refuses_and_exports ( check& report ) {

	stock::text root;
	fbx_out tree;
	stock::list < uint8_t > file;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	models::model made;
	models::model back;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-fbx", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	fbx_bend_tree ( tree, 0 );
	fbx_out_binary ( tree, 7400, file );
	os::folder_create ( stock::path_join ( root, "art" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	os::file_replace ( stock::path_join ( root, "art/rig.fbx" ), file );
	game.file = stock::path_join ( root, "project/test.lathe" );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	workshop::actions_builtin ( registry );
	at.game = &game;

	workshop::action_result once = workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\" as=fbx" );
	bool read = models::model_load ( stock::path_join ( root, "art/rig.fbx" ), made, why ) && models::model_load ( stock::path_join ( root, "art/rig 2.fbx" ), back, why );

	report.expect ( once.fine && once.value == "art/rig 2.fbx" && read && glb_apart ( made, back, 0 ) < 0.0005f, once.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\" to=\"art/other.FBX\"" ).fine && !workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\" as=obj" ).fine, "the ending says what is written, and other kinds are refused" );
	report.expect ( !models::fbx_save ( made, stock::path_join ( root, "none/a.fbx" ), why ) && why.starts ( "cannot write " ), "a folder that is not there is named" );
	made.indices [ 0 ] = 100000;
	report.expect ( !models::fbx_write ( made, file, why ) && why == "the model names a point it does not have" && file.empty ( ), "and a model that is not sound is not written" );
	os::folder_remove_tree ( root );

}

void tests::fbx_writing_tests ( suite& into ) {

	into.add ( "fbx_writing_keeps_bent_and_moving_models", fbx_writing_keeps_bent_and_moving_models );
	into.add ( "fbx_writing_keeps_shapes_and_mirrors", fbx_writing_keeps_shapes_and_mirrors );
	into.add ( "fbx_writing_keeps_materials_and_pictures", fbx_writing_keeps_materials_and_pictures );
	into.add ( "fbx_writing_keeps_cameras_and_lights", fbx_writing_keeps_cameras_and_lights );
	into.add ( "fbx_writing_turns_never_jump", fbx_writing_turns_never_jump );
	into.add ( "fbx_writing_welds_points_and_counts_objects", fbx_writing_welds_points_and_counts_objects );
	into.add ( "fbx_writing_refuses_and_exports", fbx_writing_refuses_and_exports );

}