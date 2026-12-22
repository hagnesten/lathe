#include "tests/fixtures_tests/fixtures_tests.h"
#include "tests/fbx_tests/fbx_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/models_tests/models_tests.h"
#include "models/fitting/fitting.h"
#include "models/fixtures/fixtures.h"
#include "models/gltf/gltf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

bool tests::fixtures_read ( const char* extra, models::model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;

	models_triangle_bytes ( bytes );
	models_glb ( models_triangle_json ( nullptr, 44, stock::writer ( ).add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1 } ] } ], " ).add ( extra ).get ( ) ), bytes, file );

	return models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), out, why );

}

bool tests::fixtures_near ( stock::vector3 a, float x, float y, float z ) {

	return stock::length ( a - stock::vector3 { x, y, z } ) < 0.0001f;

}

stock::vector3 tests::fixtures_ahead ( const models::model& made, int32_t node, stock::vector3 ahead, stock::vector3 up ) {

	stock::transform placed;

	return models::fixture_place ( made, node, ahead, up, placed ) ? stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } ) : stock::vector3 ( );

}

void tests::fixtures_come_from_gltf ( check& report ) {

	const char* said = "\"extensions\": { \"KHR_lights_punctual\": { \"lights\": [ { \"type\": \"directional\", \"intensity\": 2145.7, \"color\": [ 1, 0.5, 0.25 ] }, { \"type\": \"point\", \"intensity\": 54351.4 }, { \"type\": \"spot\", \"intensity\": 54351.4, \"range\": 6, \"spot\": { \"innerConeAngle\": 0.2617994, \"outerConeAngle\": 0.5235988 } } ] } }, \"cameras\": [ { \"type\": \"perspective\", \"perspective\": { \"yfov\": 0.7853982, \"znear\": 0.25, \"zfar\": 250 } }, { \"type\": \"orthographic\", \"orthographic\": { \"xmag\": 1, \"ymag\": 1, \"znear\": 0, \"zfar\": 10 } } ], \"nodes\": [ { \"name\": \"Set\", \"mesh\": 0, \"children\": [ 1, 2, 3, 4 ], \"translation\": [ 1, 0, 0 ] }, { \"name\": \"Day\", \"rotation\": [ -0.7071068, 0, 0, 0.7071068 ], \"extensions\": { \"KHR_lights_punctual\": { \"light\": 0 } } }, { \"translation\": [ 0, 2, 0 ], \"camera\": 0, \"scale\": [ 3, 3, 3 ], \"extensions\": { \"KHR_lights_punctual\": { \"light\": 1 } } }, { \"camera\": 1, \"extensions\": { \"KHR_lights_punctual\": { \"light\": 2 } } }, { \"camera\": 7, \"extensions\": { \"KHR_lights_punctual\": { \"light\": 9 } } } ], \"scenes\": [ { \"nodes\": [ 0 ] } ]";
	models::model made;
	stock::text why;

	if ( !report.expect ( fixtures_read ( said, made, why ), why.empty ( ) ? "a file with cameras and lights is read" : why.get ( ) ) )
		return;

	if ( !report.expect ( made.lamps.count ( ) == 3 && made.cameras.count ( ) == 1, "its lights and its perspective camera are found, and names of ones it lacks are passed over" ) )
		return;

	const models::model_lamp& day = made.lamps [ 0 ];
	const models::model_lamp& bulb = made.lamps [ 1 ];
	const models::model_lamp& torch = made.lamps [ 2 ];
	stock::transform placed;

	report.expect ( day.kind == models::lamp_kind::SUN && stock::abs ( day.strength - 1.0f ) < 0.001f && day.color [ 1 ] == 0.5f && fixtures_near ( fixtures_ahead ( made, day.node, day.ahead, day.up ), 0.0f, -1.0f, 0.0f ), "a sun keeps its color and way, and pi watts a square meter is full strength" );
	report.expect ( bulb.kind == models::lamp_kind::POINT && stock::abs ( bulb.range - 15.0988f ) < 0.001f && stock::abs ( bulb.strength - 1.9372f ) < 0.001f, "a bulb of a thousand watts reaches 15 meters" );
	report.expect ( torch.kind == models::lamp_kind::SPOT && torch.range == 6.0f && stock::abs ( torch.cone - 60.0f ) < 0.001f && stock::abs ( torch.inner - 30.0f ) < 0.001f && torch.strength > bulb.strength, "a spot's half angles become whole ones, and it stops where the file says" );
	report.expect ( models::fixture_place ( made, made.cameras [ 0 ].node, made.cameras [ 0 ].ahead, made.cameras [ 0 ].up, placed ) && fixtures_near ( placed.position, 1.0f, 2.0f, 0.0f ) && fixtures_near ( stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } ), 0.0f, 0.0f, -1.0f ), "a camera stands where its node does, whatever the node's size" );
	report.expect ( stock::abs ( made.cameras [ 0 ].field - 45.0f ) < 0.001f && made.cameras [ 0 ].near == 0.25f && made.cameras [ 0 ].far == 250.0f, "and sees as wide, as near and as far as the file says" );

	report.expect ( fixtures_read ( "\"extensions\": { \"KHR_lights_punctual\": { \"lights\": [ { \"type\": \"directional\", \"intensity\": 3 } ] } }, \"nodes\": [ { \"mesh\": 0, \"extensions\": { \"KHR_lights_punctual\": { \"light\": 0 } } } ]", made, why ) && made.lamps.count ( ) == 1 && stock::abs ( made.lamps [ 0 ].strength - 0.95493f ) < 0.0001f, "lights that would be too dim to see have their numbers taken as watts" );

}

void tests::fixtures_tree ( fbx_out& tree, bool blender ) {

	const double points [ 9 ] = { 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0, 100.0, 0.0 };
	const int64_t corners [ 3 ] = { 0, 1, -3 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 2, 1, 1, -1, 0, 1, 1.0 );

	if ( blender ) {

		int32_t scene = fbx_out_add ( tree, tree.nodes [ 0 ].children [ 0 ], "SceneInfo" );
		int32_t name = fbx_out_property ( tree, fbx_out_add ( tree, scene, "Properties70" ), "Original|ApplicationName", "KString", "", "" );

		fbx_out_text ( tree, name, "Blender (stable FBX IO)" );

	}

	fbx_mesh_add ( tree, 800, "Set", points, 3, corners, 3 );
	fbx_model_add ( tree, 801, "Set", "Mesh", 0 );
	fbx_out_link ( tree, 800, 801, nullptr );

	for ( int32_t i = 0; i < 3; i++ ) {

		const char* names [ 3 ] = { "Day", "Bulb", "Torch" };
		int32_t light = fbx_out_object ( tree, "NodeAttribute", 810 + i, names [ i ], "NodeAttribute", "Light" );
		int32_t properties = fbx_out_properties ( tree, light );

		fbx_out_integer ( tree, properties, "LightType", i == 0 ? 1 : i == 1 ? 0 : 2 );
		fbx_out_number ( tree, properties, "Intensity", i == 0 ? 150.0 : 100000.0 );
		fbx_out_integer ( tree, properties, "DecayType", i == 0 ? 0 : 2 );
		fbx_out_number ( tree, properties, "OuterAngle", 50.0 );
		fbx_out_number ( tree, properties, "InnerAngle", 35.0 );
		fbx_model_add ( tree, 820 + i, names [ i ], "Light", 0 );
		fbx_out_link ( tree, 810 + i, 820 + i, nullptr );

	}

	int32_t camera = fbx_out_object ( tree, "NodeAttribute", 830, "Eye", "NodeAttribute", "Camera" );
	int32_t properties = fbx_out_properties ( tree, camera );

	fbx_out_integer ( tree, properties, "ApertureMode", 3 );
	fbx_out_number ( tree, properties, "FilmWidth", 36.0 / 25.4 );
	fbx_out_number ( tree, properties, "FilmHeight", 24.0 / 25.4 );
	fbx_out_number ( tree, properties, "FocalLength", 12.0 );
	fbx_out_number ( tree, properties, "NearPlane", 20.0 );
	fbx_out_number ( tree, properties, "FarPlane", 5000.0 );
	fbx_model_add ( tree, 831, "Eye", "Camera", 0 );
	fbx_out_link ( tree, 830, 831, nullptr );

}

void tests::fixtures_come_from_fbx ( check& report ) {

	for ( int32_t k = 0; k < 2; k++ ) {

		fbx_out tree;
		models::model made;
		stock::text why;

		fixtures_tree ( tree, k == 1 );

		if ( !report.expect ( fbx_tree_read ( tree, 7400, k == 1, stock::text ( ), made, why ) && made.lamps.count ( ) == 3 && made.cameras.count ( ) == 1, why.empty ( ) ? "an FBX file's lights and camera are found" : why.get ( ) ) )
			return;

		const models::model_lamp& day = made.lamps [ 0 ];
		const models::model_lamp& bulb = made.lamps [ 1 ];
		const models::model_lamp& torch = made.lamps [ 2 ];
		const models::model_camera& eye = made.cameras [ 0 ];

		report.expect ( day.kind == models::lamp_kind::SUN && fixtures_near ( fixtures_ahead ( made, day.node, day.ahead, day.up ), 0.0f, 0.0f, 1.0f ), "an FBX light shines down its own -Y, turned with the file into Y up" );
		report.expect ( fixtures_near ( fixtures_ahead ( made, eye.node, eye.ahead, eye.up ), 1.0f, 0.0f, 0.0f ), "and its camera looks along its own X" );
		report.expect ( stock::abs ( eye.field - 90.0f ) < 0.001f && stock::abs ( eye.near - 0.2f ) < 0.0001f && stock::abs ( eye.far - 50.0f ) < 0.001f, "the camera's film and lens give how wide it sees, and its planes are in meters" );
		report.expect ( torch.kind == models::lamp_kind::SPOT && stock::abs ( torch.cone - 50.0f ) < 0.001f && stock::abs ( torch.inner - 35.0f ) < 0.001f, "a spot keeps its whole angles" );
		report.expect ( stock::abs ( day.strength - ( k == 0 ? 1.5f : 0.477465f ) ) < 0.0001f && stock::abs ( bulb.range - ( k == 0 ? 0.94868f : 15.0988f ) ) < 0.001f, k == 0 ? "strengths are in hundredths and fall off from one unit away" : "and a file Blender wrote has them in watts" );

	}

}

void tests::fixtures_take_any_number ( check& report ) {

	const char* numbers [ 6 ] = { "0", "-5", "1e39", "-1e300", "1e-300", "\"far\"" };
	bool sane = true;
	bool read = true;

	for ( const char* one : numbers ) {

		stock::writer said;
		models::model made;
		stock::text why;

		said.add ( "\"extensions\": { \"KHR_lights_punctual\": { \"lights\": [ { \"type\": \"spot\", \"intensity\": " ).add ( one ).add ( ", \"range\": " ).add ( one ).add ( ", \"color\": [ " ).add ( one ).add ( ", 1 ], \"spot\": { \"innerConeAngle\": " ).add ( one ).add ( ", \"outerConeAngle\": " ).add ( one ).add ( " } } ] } }, \"cameras\": [ { \"perspective\": { \"yfov\": " ).add ( one ).add ( ", \"znear\": " ).add ( one ).add ( ", \"zfar\": " ).add ( one ).add ( " } } ], \"nodes\": [ { \"mesh\": 0, \"camera\": 0, \"extensions\": { \"KHR_lights_punctual\": { \"light\": 0 } } } ]" );
		read = read && fixtures_read ( said.get ( ), made, why ) && made.lamps.count ( ) == 1 && made.cameras.count ( ) == 1;

		if ( !read )
			break;

		const models::model_lamp& lamp = made.lamps [ 0 ];
		const models::model_camera& camera = made.cameras [ 0 ];

		sane = sane && lamp.strength >= 0.0f && lamp.strength <= FIXTURE_STRENGTH_MOST && lamp.range >= FIXTURE_RANGE_LEAST && lamp.range <= FIXTURE_RANGE_MOST && lamp.cone >= 1.0f && lamp.cone <= 179.0f && lamp.inner >= 0.0f && lamp.inner <= lamp.cone;
		sane = sane && lamp.color [ 0 ] >= 0.0f && lamp.color [ 0 ] <= 1.0f && camera.near > 0.0f && camera.far > camera.near && camera.far <= FIXTURE_FAR_MOST && camera.field >= FIXTURE_FIELD_LEAST && camera.field <= FIXTURE_FIELD_MOST;

	}

	report.expect ( read && sane, "whatever numbers a file gives, a light and a camera end up with ones that can be drawn" );

}

void tests::fixtures_scale_with_the_model ( check& report ) {

	fbx_out tree;
	models::model made;
	models::fitting wanted;
	stock::text why;

	fixtures_tree ( tree, true );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), made, why ), why.empty ( ) ? "the file is read" : why.get ( ) ) )
		return;

	float range = made.lamps [ 1 ].range;
	float strength = made.lamps [ 1 ].strength;

	wanted.scale = 2.0f;
	wanted.turn = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );
	models::fitting_apply ( made, wanted );
	report.expect ( stock::abs ( made.lamps [ 1 ].range - range * 2.0f ) < 0.001f && made.lamps [ 1 ].strength == strength && stock::abs ( made.cameras [ 0 ].far - 100.0f ) < 0.001f, "a model made twice as large has lights that reach twice as far and a camera that sees so" );
	report.expect ( fixtures_near ( fixtures_ahead ( made, made.cameras [ 0 ].node, made.cameras [ 0 ].ahead, made.cameras [ 0 ].up ), 0.0f, 0.0f, -1.0f ), "and they turn with it" );

}

void tests::fixtures_are_made_under_the_model ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-fixtures", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	fbx_out tree;
	stock::list < uint8_t > file;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	fixtures_tree ( tree, true );
	fbx_out_binary ( tree, 7400, file );
	os::folder_create ( stock::path_join ( root, "art" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	os::file_replace ( stock::path_join ( root, "art/set.fbx" ), file.data ( ), file.count ( ) );
	game.file = stock::path_join ( root, "project/test.project" );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_model path=\"art/set.fbx\"" );
	stock::text text = journal_text ( bench );

	os::folder_remove_tree ( root );

	if ( !report.expect ( made.fine && made.message.find ( "1 camera, 3 lights" ) >= 0, made.message.get ( ) ) )
		return;

	report.expect ( text.find ( "name.value \"Torch\"" ) >= 0 && text.find ( "light_3d.kind 2" ) >= 0 && text.find ( "name.value \"Eye\"" ) >= 0 && text.find ( "camera_3d.field_y 90.0" ) >= 0, text.get ( ) );
	report.expect ( bench.doc.steps.count ( ) == 1 && workshop::actions_command ( registry, at, "edit_undo" ).fine && journal_text ( bench ).find ( "light_3d" ) < 0, "all of it is one step to undo" );

}

void tests::fixtures_tests ( suite& into ) {

	into.add ( "fixtures_come_from_gltf", fixtures_come_from_gltf );
	into.add ( "fixtures_come_from_fbx", fixtures_come_from_fbx );
	into.add ( "fixtures_take_any_number", fixtures_take_any_number );
	into.add ( "fixtures_scale_with_the_model", fixtures_scale_with_the_model );
	into.add ( "fixtures_are_made_under_the_model", fixtures_are_made_under_the_model );

}