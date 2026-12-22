#include "tests/glb_tests/glb_tests.h"
#include "tests/fbx_tests/fbx_tests.h"
#include "tests/fixtures_tests/fixtures_tests.h"
#include "tests/models_tests/models_tests.h"
#include "image/picture/picture.h"
#include "image/png/png.h"
#include "image/tga/tga.h"
#include "models/fixtures/fixtures.h"
#include "models/glb/glb.h"
#include "models/gltf/gltf.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

bool tests::glb_round ( const models::model& from, models::model& out, stock::list < uint8_t >& file, stock::text& why ) {

	stock::list < uint8_t > beside;

	return models::glb_write ( from, nullptr, file, beside, why ) && models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), out, why );

}

void tests::glb_corners_of ( const models::model& made, int32_t clip, float time, stock::list < stock::vector3 >& places, stock::list < stock::vector3 >& facings ) {

	const models::model_clip* playing = clip >= 0 && clip < made.clips.count ( ) ? &made.clips [ clip ] : nullptr;
	stock::list < stock::matrix4 > deltas;
	stock::list < float > weights;
	stock::list < int32_t > firsts;
	stock::list < stock::list < stock::matrix4 > > joints;
	models::model moved = made;

	models::model_pose ( made.nodes, playing, time, deltas );
	models::model_weights ( made.nodes, playing, time, weights );
	models::model_weight_firsts ( made.nodes, firsts );

	for ( const models::model_skin& skin : made.skins ) {

		joints.push ( stock::list < stock::matrix4 > ( ) );
		models::model_skin_matrices ( skin, made.nodes, deltas, joints.back ( ) );

	}

	for ( const models::model_morph& morph : made.morphs )
		for ( int32_t i = 0; i < morph.count * 3; i++ ) {

			float* place = morph.bound ? moved.binds [ morph.first_vertex + i / 3 ].position : moved.vertices [ morph.first_vertex + i / 3 ].position;

			place [ i % 3 ] += morph.positions [ i ] * weights [ firsts [ morph.node ] + morph.target ];

		}

	places.clear ( );
	facings.clear ( );

	for ( const models::model_part& part : made.parts )
		for ( int32_t i = part.first_index; i < part.first_index + part.index_count; i++ ) {

			int32_t v = static_cast < int32_t > ( made.indices [ i ] );
			models::model_vertex one = moved.vertices [ v ];
			bool bent = part.skin >= 0;
			stock::matrix4 placed = !bent && part.node >= 0 && part.node < deltas.count ( ) ? deltas [ part.node ] : stock::matrix4 ( );

			if ( bent )
				models::model_skin_vertex ( moved.binds [ v ], joints [ part.skin ], one );

			places.push ( stock::transform_point ( placed, { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] } ) );
			facings.push ( { one.normal [ 0 ], one.normal [ 1 ], one.normal [ 2 ] } );

		}

}

float tests::glb_apart ( const models::model& a, const models::model& b, int32_t clip ) {

	float worst = 0.0f;
	float length = clip >= 0 && clip < a.clips.count ( ) ? a.clips [ clip ].length : 0.0f;

	for ( int32_t t = 0; t < GLB_TESTS_TIMES; t++ ) {

		stock::list < stock::vector3 > places [ 2 ];
		stock::list < stock::vector3 > facings [ 2 ];

		glb_corners_of ( a, clip, length * static_cast < float > ( t ) / ( GLB_TESTS_TIMES - 1 ), places [ 0 ], facings [ 0 ] );
		glb_corners_of ( b, clip, length * static_cast < float > ( t ) / ( GLB_TESTS_TIMES - 1 ), places [ 1 ], facings [ 1 ] );

		if ( places [ 0 ].count ( ) != places [ 1 ].count ( ) || places [ 0 ].empty ( ) )
			return 1.0e9f;

		for ( int32_t i = 0; i < places [ 0 ].count ( ); i++ )
			worst = stock::max ( worst, stock::max ( stock::length ( places [ 0 ] [ i ] - places [ 1 ] [ i ] ), stock::length ( facings [ 0 ] [ i ] - facings [ 1 ] [ i ] ) ) );

	}

	return worst;

}

void tests::glb_keeps_bent_and_moving_models ( check& report ) {

	for ( int32_t which = 0; which < 4; which++ ) {

		stock::list < uint8_t > file;
		stock::list < uint8_t > again;
		models::model made;
		models::model back;
		models::model twice;
		fbx_out tree;
		stock::text why;
		bool fine = false;

		if ( which == 0 )
			models_door_glb ( file );

		if ( which == 1 )
			models_skin_glb ( false, file );

		if ( which < 2 )
			fine = models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why );

		if ( which == 2 )
			fbx_bend_tree ( tree, 0 );

		if ( which == 3 )
			fbx_nodes_tree ( tree );

		if ( which >= 2 )
			fine = fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why );

		if ( !report.expect ( fine && glb_round ( made, back, file, why ), why.empty ( ) ? "a model is written and read back" : why.get ( ) ) )
			return;

		bool same = back.nodes.count ( ) == made.nodes.count ( ) && back.skins.count ( ) == made.skins.count ( ) && back.parts.count ( ) == made.parts.count ( );

		for ( int32_t n = 0; same && n < made.nodes.count ( ); n++ )
			same = back.nodes [ n ].name == made.nodes [ n ].name && back.nodes [ n ].parent == made.nodes [ n ].parent;

		report.expect ( same, "with its nodes, their names and parents, its skins and its parts" );
		report.expect ( glb_apart ( made, back, -1 ) < 0.0001f, "every corner is where it was and faces the way it did" );

		for ( int32_t c = 0; c < made.clips.count ( ); c++ )
			report.expect ( c < back.clips.count ( ) && back.clips [ c ].name == made.clips [ c ].name && glb_apart ( made, back, c ) < 0.0001f, made.clips [ c ].name.get ( ) );

		report.expect ( glb_round ( back, twice, again, why ) && glb_apart ( made, twice, -1 ) < 0.0001f, "and writing what was read changes nothing more" );

	}

}

void tests::glb_keeps_morphs_layers_and_mirrors ( check& report ) {

	fbx_out tree;
	stock::list < uint8_t > file;
	models::model made;
	models::model back;
	stock::text why;

	fbx_shapes_tree ( tree, false );

	if ( report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why ) && glb_round ( made, back, file, why ), why.empty ( ) ? "a face with blend shapes is written and read back" : why.get ( ) ) ) {

		bool named = back.nodes [ 0 ].morph_names.count ( ) == 3 && back.nodes [ 0 ].morph_names [ 1 ] == "Open 40" && back.nodes [ 0 ].weights [ 0 ] == 0.25f;

		report.expect ( named && glb_apart ( made, back, -1 ) < 0.0001f && glb_apart ( made, back, 0 ) < 0.0001f, "with its shapes' names, weights and motion" );

	}

	report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ), "the file is read" );

	for ( models::model_node& node : made.nodes ) {

		node.matrix = stock::scaling ( { -2.0f, 1.0f, 3.0f } ) * node.matrix;
		node.fixed = true;
		stock::transform_from_matrix ( node.matrix, node.rest );
		node.rest_world = node.matrix;
		stock::invert ( node.rest_world, node.rest_inverse );

	}

	made.clips.clear ( );
	report.expect ( glb_round ( made, back, file, why ) && back.nodes [ 0 ].fixed && glb_apart ( made, back, -1 ) < 0.0001f, "a node that mirrors keeps its corners in their order" );

}

void tests::glb_bends_normals_on_stretched_nodes ( check& report ) {

	fbx_out tree;
	stock::list < uint8_t > file;
	models::model made;
	models::model back;
	stock::text why;
	stock::matrix4 stretched = stock::scaling ( { 4.0f, 0.5f, 2.0f } );
	stock::matrix3 turning;
	stock::vector3 normal = stock::normalize ( stock::vector3 { 1.0f, 2.0f, 3.0f } );
	stock::vector3 bend = { 0.5f, -0.25f, 0.125f };

	stock::normal_matrix ( stretched, turning );

	stock::vector3 whole = stock::normalize ( turning * ( normal + bend ) );
	stock::vector3 apart = stock::normalize ( stock::normalize ( turning * normal ) + models::model_bend ( turning, normal, bend ) );

	report.expect ( stock::length ( whole - apart ) < 0.00001f, "a normal bent in a stretched node faces where it would if it were bent first" );
	fbx_shapes_tree ( tree, false );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why ), why.empty ( ) ? "a face with blend shapes is read" : why.get ( ) ) )
		return;

	for ( models::model_node& node : made.nodes ) {

		node.matrix = stretched * node.matrix;
		node.fixed = true;
		stock::transform_from_matrix ( node.matrix, node.rest );
		node.rest_world = node.matrix;
		stock::invert ( node.rest_world, node.rest_inverse );

	}

	made.clips.clear ( );

	if ( !report.expect ( glb_round ( made, back, file, why ) && back.morphs.count ( ) == made.morphs.count ( ), why.empty ( ) ? "it is written and read back" : why.get ( ) ) )
		return;

	float most [ 2 ] = { 0.0f, 0.0f };

	for ( int32_t i = 0; i < 2; i++ )
		for ( const models::model_morph& morph : i == 0 ? made.morphs : back.morphs )
			for ( float one : morph.normals )
				most [ i ] = stock::max ( most [ i ], stock::abs ( one ) );

	report.expect ( most [ 0 ] > 0.5f && stock::abs ( most [ 0 ] - most [ 1 ] ) < 0.0001f, "and its normals bend as far as they did" );

}

void tests::glb_keeps_materials_and_pictures ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > png;
	stock::list < uint8_t > tga;
	models::model made;
	models::model back;
	image::picture small;
	image::picture read;
	models::model_image picture;
	stock::text why;

	models_door_glb ( file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ), why.empty ( ) ? "a model is read" : why.get ( ) ) )
		return;

	small.create ( 2, 1, image::layout::RGBA8 );
	small.pixels [ 0 ] = 200;
	small.pixels [ 3 ] = 255;
	small.pixels [ 5 ] = 90;
	small.pixels [ 7 ] = 255;
	image::png_write ( small, png );
	image::tga_write ( small, tga );
	picture.name = stock::text ( "maps/stone.png" );
	picture.bytes = png;
	made.images.push ( picture );
	picture.name = stock::text ( "maps/gloss.tga" );
	picture.bytes = tga;
	made.images.push ( picture );
	picture.name = stock::text ( "maps/broken.tga" );
	picture.bytes.resize ( 3 );
	made.images.push ( picture );

	models::model_part& part = made.parts [ 0 ];

	part.material = stock::text ( "Stone \"old\"" );
	part.image = made.images.count ( ) - 3;
	part.glow_image = made.images.count ( ) - 2;
	part.shade_image = made.images.count ( ) - 1;
	part.bumps = part.image;
	part.bump_scale = 0.5f;
	part.color [ 0 ] = 0.25f;
	part.metal = 0.75f;
	part.rough = 0.125f;
	part.cutout = 0.375f;
	part.glow [ 0 ] = 8.0f;
	part.glow [ 1 ] = 2.0f;

	if ( !report.expect ( glb_round ( made, back, file, why ) && back.images.count ( ) >= 2, why.empty ( ) ? "its material is written and read back" : why.get ( ) ) )
		return;

	const models::model_part& got = back.parts [ 0 ];

	report.expect ( got.material == part.material && got.metal == part.metal && got.rough == part.rough && got.color [ 0 ] == part.color [ 0 ] && got.cutout == part.cutout && got.bump_scale == part.bump_scale && got.glow [ 0 ] == 8.0f && got.glow [ 1 ] == 2.0f, "a material keeps its name and numbers, a glow brighter than white too" );
	report.expect ( got.image >= 0 && got.bumps == got.image && got.glow_image >= 0 && got.glow_image != got.image && got.shade_image < 0, "a picture used twice is written once, and one that cannot be read is left out" );

	if ( got.image < 0 || got.glow_image < 0 )
		return;

	report.expect ( back.images [ got.image ].bytes.count ( ) == png.count ( ) && back.images [ got.image ].name == "stone", "a PNG goes in as it is" );

	const stock::list < uint8_t >& turned = back.images [ got.glow_image ].bytes;

	report.expect ( image::png_read ( turned.data ( ), turned.count ( ), read ) == image::status::OK && read.width == 2 && read.pixels [ 0 ] == 200 && read.pixels [ 5 ] == 90, "and other pictures are turned into PNG" );

}

void tests::glb_keeps_cameras_and_lights ( check& report ) {

	fbx_out tree;
	stock::list < uint8_t > file;
	models::model made;
	models::model back;
	stock::text why;

	fixtures_tree ( tree, true );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why ) && glb_round ( made, back, file, why ) && back.lamps.count ( ) == 3 && back.cameras.count ( ) == 1, why.empty ( ) ? "cameras and lights are written and read back" : why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		const models::model_lamp& a = made.lamps [ i ];
		const models::model_lamp& b = back.lamps [ i ];
		stock::vector3 way = fixtures_ahead ( made, a.node, a.ahead, a.up );
		bool lit = a.kind == b.kind && stock::abs ( a.strength - b.strength ) < 0.001f && ( i == 0 || stock::abs ( a.range - b.range ) < 0.001f ) && ( i != 2 || ( stock::abs ( a.cone - b.cone ) < 0.001f && stock::abs ( a.inner - b.inner ) < 0.001f ) );

		report.expect ( lit && fixtures_near ( fixtures_ahead ( back, b.node, b.ahead, b.up ), way.x, way.y, way.z ), "a light keeps its kind, strength, reach, cone and way" );

	}

	stock::vector3 seen = fixtures_ahead ( made, made.cameras [ 0 ].node, made.cameras [ 0 ].ahead, made.cameras [ 0 ].up );

	report.expect ( stock::abs ( back.cameras [ 0 ].field - 90.0f ) < 0.001f && back.cameras [ 0 ].near == made.cameras [ 0 ].near && back.cameras [ 0 ].far == made.cameras [ 0 ].far && fixtures_near ( fixtures_ahead ( back, back.cameras [ 0 ].node, back.cameras [ 0 ].ahead, back.cameras [ 0 ].up ), seen.x, seen.y, seen.z ), "and a camera what it sees" );

}

void tests::glb_writes_loose_parts_and_side_files ( check& report ) {

	stock::text root;
	models::model made;
	models::model back;
	models::model_vertex corner;
	models::model_part part;
	stock::text why;

	for ( int32_t i = 0; i < 3; i++ ) {

		corner.position [ 0 ] = i == 1 ? 1.0f : 0.0f;
		corner.position [ 1 ] = i == 2 ? 1.0f : 0.0f;
		made.vertices.push ( corner );
		made.indices.push ( static_cast < uint32_t > ( i ) );

	}

	part.index_count = 3;
	made.parts.push ( part );

	if ( !report.expect ( os::folder_temp_make ( "lathe-glb", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "a b%.gltf" );
	bool fine = models::glb_save ( made, path, why ) && models::gltf_load ( path, back, why );

	report.expect ( fine && back.parts.count ( ) == 1 && back.nodes.count ( ) == 1 && glb_apart ( made, back, -1 ) == 0.0f, why.empty ( ) ? "a model with no nodes is written as a .gltf with its .bin beside it, whatever the name" : why.get ( ) );
	report.expect ( !models::glb_save ( made, stock::path_join ( root, "a.obj" ), why ) && why == "a model is written to a .glb or .gltf file", "other endings are refused" );
	report.expect ( !models::glb_save ( made, stock::path_join ( root, "none/a.glb" ), why ) && why.starts ( "cannot write " ), "and so is a folder that is not there" );
	made.indices [ 1 ] = 7;
	report.expect ( !models::glb_save ( made, path, why ) && why == "the model names a point it does not have", "a model that is not sound is not written" );
	os::folder_remove_tree ( root );

}

void tests::glb_exports_from_an_action ( check& report ) {

	stock::text root;
	fbx_out tree;
	stock::list < uint8_t > file;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	models::model made;
	models::model back;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-export", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	fbx_bend_tree ( tree, 0 );
	fbx_out_binary ( tree, 7400, file );
	os::folder_create ( stock::path_join ( root, "art" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	os::file_replace ( stock::path_join ( root, "art/rig.fbx" ), file );
	game.file = stock::path_join ( root, "project/test.project" );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	workshop::actions_builtin ( registry );
	at.game = &game;

	workshop::action_result once = workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\"" );
	workshop::action_result twice = workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\"" );
	bool read = models::model_load ( stock::path_join ( root, "art/rig.fbx" ), made, why ) && models::model_load ( stock::path_join ( root, "art/rig.glb" ), back, why );

	report.expect ( once.fine && once.value == "art/rig.glb" && read && glb_apart ( made, back, 0 ) < 0.0001f, once.message.get ( ) );
	report.expect ( twice.fine && twice.value == "art/rig 2.glb", "written again, it takes a name of its own" );
	report.expect ( !workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\" to=\"art/rig.glb\"" ).fine && workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\" to=\"art/rig.glb\" replace=true" ).fine, "a file that is there is written over only when asked" );
	report.expect ( !workshop::actions_command ( registry, at, "model_export path=\"art/rig.fbx\" to=\"../out.glb\"" ).fine && !workshop::actions_command ( registry, at, "model_export path=\"art/none.fbx\"" ).fine, "and nothing goes outside the game or comes from nowhere" );
	os::folder_remove_tree ( root );

}

void tests::glb_tests ( suite& into ) {

	into.add ( "glb_keeps_bent_and_moving_models", glb_keeps_bent_and_moving_models );
	into.add ( "glb_keeps_morphs_layers_and_mirrors", glb_keeps_morphs_layers_and_mirrors );
	into.add ( "glb_bends_normals_on_stretched_nodes", glb_bends_normals_on_stretched_nodes );
	into.add ( "glb_keeps_materials_and_pictures", glb_keeps_materials_and_pictures );
	into.add ( "glb_keeps_cameras_and_lights", glb_keeps_cameras_and_lights );
	into.add ( "glb_writes_loose_parts_and_side_files", glb_writes_loose_parts_and_side_files );
	into.add ( "glb_exports_from_an_action", glb_exports_from_an_action );

}