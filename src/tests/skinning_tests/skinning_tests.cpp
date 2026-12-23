#include "tests/skinning_tests/skinning_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "models/gltf/gltf.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/meshes/meshes.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::skinning_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const skinning_scene& scene = *static_cast < const skinning_scene* > ( given );
	graphics::scene_view view;

	view.detail.error = 0.0f;
	graphics::mesh_item arm;
	stock::vector3 eye = scene.ground ? stock::vector3 { 0.75f, SKINNING_TEST_GROUND, 0.0f } : stock::vector3 { 0.0f, 1.0f, 4.0f };
	stock::vector3 target = scene.ground ? stock::vector3 { 0.75f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };
	stock::matrix4 look = stock::look_at ( eye, target, scene.ground ? stock::vector3 { 0.0f, 0.0f, -1.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = scene.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 0 ] = eye.x;
	view.eye [ 1 ] = eye.y;
	view.eye [ 2 ] = eye.z;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.light.sun_color [ c ] = scene.ground ? 1.0f : 0.0f;
		view.light.ambient [ c ] = scene.ground ? 0.15f : 0.0f;

	}

	if ( scene.ground ) {

		graphics::mesh_item floor;
		stock::matrix4 wide = stock::scaling ( { 20.0f, 1.0f, 20.0f } );

		view.light.sun [ 0 ] = 1.0f;
		view.light.sun [ 1 ] = -1.0f;
		view.light.sun [ 2 ] = 0.0f;
		view.light.sun_shadows = true;
		stock::bytes_copy ( floor.model, &wide, 64 );
		floor.shape = graphics::solid::PLANE;
		view.items.push ( floor );

	}

	arm.file = scene.file;
	arm.animated = scene.animated;
	arm.clip = scene.clip;
	arm.clip_time = scene.time;
	arm.loop = false;
	arm.weights = scene.weights;
	view.items.push ( arm );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( SKINNING_TEST_SIZE ), static_cast < float > ( SKINNING_TEST_SIZE ) );

}

bool tests::skinning_draw ( gpu::device on, skinning_scene& scene, stock::list < uint8_t >& pixels, stock::text& why ) {

	return graphics::offscreen_draw ( on, SKINNING_TEST_SIZE, SKINNING_TEST_SIZE, nullptr, skinning_fill, &scene, pixels, why ) && pixels.count ( ) == SKINNING_TEST_SIZE * SKINNING_TEST_SIZE * 4;

}

void tests::skinning_posed ( const models::model& arm, const char* clip, float time, stock::list < float >& out ) {

	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	int32_t found = models::model_clip_find ( arm, stock::text ( clip ) );

	out.clear ( );
	models::model_pose ( arm.nodes, found >= 0 ? &arm.clips [ found ] : nullptr, time, deltas );
	models::model_skin_matrices ( arm.skins [ 0 ], arm.nodes, deltas, joints );

	for ( int32_t v = 0; v < arm.binds.count ( ); v++ ) {

		models::model_vertex posed;

		models::model_skin_vertex ( arm.binds [ v ], joints, posed );
		out.add ( posed.position, 3 );

	}

}

int32_t tests::skinning_differ ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, int32_t step, int32_t& first ) {

	int32_t wrong = 0;

	first = -1;

	for ( int32_t i = 0; i < SKINNING_TEST_SIZE * SKINNING_TEST_SIZE; i++ ) {

		bool close = true;

		for ( int32_t c = 0; c < 3; c++ )
			close = close && stock::abs ( static_cast < int32_t > ( a [ i * 4 + c ] ) - static_cast < int32_t > ( b [ i * 4 + c ] ) ) <= step;

		if ( !close && wrong++ == 0 )
			first = i;

	}

	return wrong;

}

int32_t tests::skinning_covered ( const stock::list < uint8_t >& pixels ) {

	int32_t covered = 0;

	for ( int32_t i = 0; i < SKINNING_TEST_SIZE * SKINNING_TEST_SIZE; i++ )
		if ( pixels [ i * 4 ] > 128 )
			covered++;

	return covered;

}

void tests::skinning_reads_joints_binds_weights_and_morphs ( check& report ) {

	stock::list < uint8_t > file;
	models::model arm;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why ), why.empty ( ) ? "the generated arm is read" : why.get ( ) ) )
		return;

	if ( !report.expect ( arm.skins.count ( ) == 1 && arm.skins [ 0 ].joints.count ( ) == 3 && arm.skins [ 0 ].inverse_binds.count ( ) == 3 && arm.binds.count ( ) == FIGURE_ARM_RINGS * FIGURE_ARM_SIDES, "the arm has one skin of three joints, an inverse bind for each and a bind for each point" ) )
		return;

	report.expect ( arm.skins [ 0 ].joints [ 0 ] == 1 && arm.skins [ 0 ].joints [ 1 ] == 2 && arm.skins [ 0 ].joints [ 2 ] == 3 && arm.nodes [ 2 ].parent == 1 && arm.nodes [ 3 ].parent == 2 && arm.nodes [ 1 ].parent == -1, "the joints name the shoulder, elbow and hand nodes, each the child of the one before" );

	stock::matrix4 elbow = stock::translation ( { 0.0f, -1.0f, 0.0f } );
	stock::matrix4 hand = stock::translation ( { 0.0f, -2.0f, 0.0f } );

	report.expect ( stock::near ( arm.skins [ 0 ].inverse_binds [ 0 ], stock::matrix4 ( ), 1.0e-9f ) && stock::near ( arm.skins [ 0 ].inverse_binds [ 1 ], elbow, 1.0e-9f ) && stock::near ( arm.skins [ 0 ].inverse_binds [ 2 ], hand, 1.0e-9f ),"the inverse bind matrices are read exactly: none for the shoulder, one unit and two units down for the elbow and hand" );

	bool undone = true;

	for ( int32_t j = 0; j < 3; j++ )
		undone = undone && stock::near ( arm.nodes [ arm.skins [ 0 ].joints [ j ] ].rest_world * arm.skins [ 0 ].inverse_binds [ j ], stock::matrix4 ( ), 0.00001f );

	report.expect ( undone, "each joint's rest place times its inverse bind is the identity, so the arm at rest is where it was modeled" );

	const models::model_bind& ring = arm.binds [ 3 * FIGURE_ARM_SIDES ];
	const float wanted [ 4 ] = { 0.4f / 0.95f, 0.4f / 0.95f, 0.1f / 0.95f, 0.05f / 0.95f };
	const int32_t picked [ 4 ] = { 0, 1, 1, 2 };
	bool kept = true;

	for ( int32_t k = 0; k < 4; k++ )
		kept = kept && ring.joints [ k ] == picked [ k ] && stock::abs ( ring.weights [ k ] - wanted [ k ] ) < 0.000001f;

	report.expect ( kept, "of the elbow ring's eight influences over two sets, the four strongest are kept, strongest first, and scaled to add up to one" );
	report.expect ( arm.binds [ 0 ].joints [ 0 ] == 0 && arm.binds [ 0 ].weights [ 0 ] == 1.0f && arm.binds [ 6 * FIGURE_ARM_SIDES ].joints [ 0 ] == 1 && arm.binds [ 6 * FIGURE_ARM_SIDES ].weights [ 0 ] == 1.0f, "the shoulder holds the foot of the arm whole and the elbow its top" );

	if ( !report.expect ( arm.morphs.count ( ) == 1 && arm.morphs [ 0 ].node == 0 && arm.morphs [ 0 ].bound && arm.morphs [ 0 ].count == FIGURE_ARM_RINGS * FIGURE_ARM_SIDES, "the arm's one morph target is read for its node, in the skin's bind space" ) )
		return;

	report.expect ( arm.morphs [ 0 ].positions [ FIGURE_ARM_SIDES * 3 ] == FIGURE_ARM_BULGE && arm.morphs [ 0 ].positions [ 0 ] == 0.0f && arm.morphs [ 0 ].normals.empty ( ), "its moves are kept point by point, with no normals when the target has none" );
	report.expect ( arm.nodes [ 0 ].weights.count ( ) == 1 && arm.nodes [ 0 ].weights [ 0 ] == 0.0f && arm.nodes [ 0 ].morph_names.count ( ) == 1 && arm.nodes [ 0 ].morph_names [ 0 ] == "Bulge", "the node keeps the mesh's default weight and the target's name" );

	int32_t flex = models::model_clip_find ( arm, stock::text ( "Flex" ) );
	stock::list < float > weights;

	if ( !report.expect ( flex >= 0 && arm.clips [ flex ].channels.count ( ) == 1 && arm.clips [ flex ].channels [ 0 ].path == MODEL_WEIGHTS && arm.clips [ flex ].channels [ 0 ].parts == 1, "a clip moving the weights is read as a weights channel of one value a key" ) )
		return;

	models::model_weights ( arm.nodes, &arm.clips [ flex ], 0.25f, weights );
	report.expect ( weights.count ( ) == 1 && stock::abs ( weights [ 0 ] - 0.25f ) < 0.000001f, "a quarter of the way through it the weight is a quarter" );

	stock::list < stock::matrix4 > deltas;

	models::model_pose ( arm.nodes, &arm.clips [ flex ], 0.5f, deltas );
	report.expect ( deltas.count ( ) == 4 && stock::near ( deltas [ 2 ], stock::matrix4 ( ), 0.000001f ), "and moving weights moves no joint" );

}

void tests::skinning_matches_the_processor_on_the_reference ( check& report ) {

	skinning_scene scene;

	if ( !report.expect ( os::folder_temp_make ( "lathe-skinning", scene.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > file;
	models::model arm;
	stock::list < float > posed;
	stock::list < float > positions;
	stock::list < float > normals;
	stock::list < uint16_t > indices;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );
	os::file_replace ( stock::path_join ( scene.root, "arm.glb" ), file.data ( ), file.count ( ) );
	models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why );
	figure_arm_points ( positions, normals, indices );
	skinning_posed ( arm, "Bend", 0.5f, posed );
	figure_static ( posed, indices, FIGURE_GLOWING, file );
	os::file_replace ( stock::path_join ( scene.root, "posed.glb" ), file.data ( ), file.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( scene.root );

		return;

	}

	stock::list < uint8_t > bent;
	stock::list < uint8_t > processor;
	stock::list < uint8_t > straight;

	scene.file = stock::text ( "arm.glb" );
	scene.clip = stock::text ( "Bend" );
	scene.animated = true;
	scene.time = 0.5f;

	bool drawn = skinning_draw ( on, scene, bent, why );

	scene.time = 0.0f;
	drawn = drawn && skinning_draw ( on, scene, straight, why );
	scene.file = stock::text ( "posed.glb" );
	scene.animated = false;
	drawn = drawn && skinning_draw ( on, scene, processor, why );
	gpu::device_close ( on );
	os::folder_remove_tree ( scene.root );

	if ( !report.expect ( drawn, why.empty ( ) ? "the arm is drawn skinned on the graphics card and posed by the processor" : why.get ( ) ) )
		return;

	int32_t first = -1;
	int32_t wrong = skinning_differ ( bent, processor, 0, first );
	stock::writer said;

	said.add ( "the arm bent half way by the vertex shader covers exactly the pixels of the arm the processor bent: " ).number ( skinning_covered ( bent ) ).add ( " pixels, " ).number ( wrong ).add ( " differ" );
	report.same ( wrong, 0, said.get ( ) );
	said.clear ( );
	said.add ( "and it is not the straight arm: " ).number ( skinning_differ ( bent, straight, 0, first ) ).add ( " pixels differ" );
	report.expect ( skinning_differ ( bent, straight, 0, first ) > 20 && skinning_covered ( bent ) > 100, said.get ( ) );

}

void tests::skinning_matches_vulkan ( check& report ) {

	skinning_scene scene;

	if ( !report.expect ( os::folder_temp_make ( "lathe-skinning-vulkan", scene.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > file;
	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );
	os::file_replace ( stock::path_join ( scene.root, "arm.glb" ), file.data ( ), file.count ( ) );
	scene.file = stock::text ( "arm.glb" );
	scene.clip = stock::text ( "Bend" );
	scene.animated = true;
	scene.time = 0.5f;

	gpu_session session;

	if ( !gpu_begin ( "skinning_matches_vulkan", report, session ) ) {

		os::folder_remove_tree ( scene.root );

		return;

	}

	bool drawn = skinning_draw ( session.device, scene, hardware, why );

	gpu_end ( session );

	if ( !report.expect ( drawn, why.empty ( ) ? "the bent arm is drawn on Vulkan" : why.get ( ) ) ) {

		os::folder_remove_tree ( scene.root );

		return;

	}

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		report.expect ( skinning_draw ( on, scene, reference, why ), "and on the reference" );
		gpu::device_close ( on );

	}

	os::folder_remove_tree ( scene.root );

	if ( reference.count ( ) != hardware.count ( ) )
		return;

	int32_t first = -1;
	int32_t wrong = skinning_differ ( hardware, reference, 2, first );
	int32_t covered = skinning_covered ( reference );
	stock::writer said;

	said.add ( "the arm skinned on Vulkan covers the reference's pixels but for a few on its edges: " ).number ( wrong ).add ( " of " ).number ( covered ).add ( " differ" );

	if ( first >= 0 )
		said.add ( ", the first at " ).number ( first % SKINNING_TEST_SIZE ).letter ( ',' ).number ( first / SKINNING_TEST_SIZE );

	report.expect ( covered > 100 && wrong * 50 <= covered, said.get ( ) );

}

void tests::skinned_meshes_cast_posed_shadows ( check& report ) {

	skinning_scene scene;

	if ( !report.expect ( os::folder_temp_make ( "lathe-skinning-shadows", scene.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > file;
	stock::list < uint8_t > straight;
	stock::list < uint8_t > bent;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );
	os::file_replace ( stock::path_join ( scene.root, "arm.glb" ), file.data ( ), file.count ( ) );
	scene.file = stock::text ( "arm.glb" );
	scene.clip = stock::text ( "Bend" );
	scene.animated = true;
	scene.ground = true;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( scene.root );

		return;

	}

	scene.time = 0.0f;

	bool drawn = skinning_draw ( on, scene, straight, why );

	scene.time = 1.0f;
	drawn = drawn && skinning_draw ( on, scene, bent, why );
	gpu::device_close ( on );
	os::folder_remove_tree ( scene.root );

	if ( !report.expect ( drawn, why.empty ( ) ? "the arm and the ground are drawn in sunlight" : why.get ( ) ) )
		return;

	stock::matrix4 look = stock::look_at ( { 0.75f, SKINNING_TEST_GROUND, 0.0f }, { 0.75f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * look;
	stock::vector3 under = stock::project_point ( both, { 1.6f, 0.0f, 0.0f } );
	int32_t x = static_cast < int32_t > ( ( under.x * 0.5f + 0.5f ) * SKINNING_TEST_SIZE );
	int32_t y = static_cast < int32_t > ( ( 0.5f - under.y * 0.5f ) * SKINNING_TEST_SIZE );
	int32_t at = ( stock::clamp ( y, 0, SKINNING_TEST_SIZE - 1 ) * SKINNING_TEST_SIZE + stock::clamp ( x, 0, SKINNING_TEST_SIZE - 1 ) ) * 4;
	stock::writer said;

	said.add ( "the straight forearm shades the ground 1.6 units along the sun, and once the elbow bends a quarter turn the ground there is lit: " ).number ( straight [ at + 1 ] ).add ( " against " ).number ( bent [ at + 1 ] );
	report.expect ( static_cast < int32_t > ( bent [ at + 1 ] ) > static_cast < int32_t > ( straight [ at + 1 ] ) + 30, said.get ( ) );

}

void tests::morph_targets_reshape_skinned_meshes ( check& report ) {

	skinning_scene scene;

	if ( !report.expect ( os::folder_temp_make ( "lathe-morphs", scene.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > file;
	stock::list < uint8_t > thin;
	stock::list < uint8_t > flexed;
	stock::list < uint8_t > given;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );
	os::file_replace ( stock::path_join ( scene.root, "arm.glb" ), file.data ( ), file.count ( ) );
	scene.file = stock::text ( "arm.glb" );
	scene.clip = stock::text ( "Flex" );
	scene.animated = true;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( scene.root );

		return;

	}

	scene.time = 0.0f;

	bool drawn = skinning_draw ( on, scene, thin, why );

	scene.time = 1.0f;
	drawn = drawn && skinning_draw ( on, scene, flexed, why );
	scene.animated = false;
	scene.weights.push ( 1.0f );
	drawn = drawn && skinning_draw ( on, scene, given, why );
	gpu::device_close ( on );
	os::folder_remove_tree ( scene.root );

	if ( !report.expect ( drawn, why.empty ( ) ? "the arm is drawn with its morph target off and on" : why.get ( ) ) )
		return;

	stock::matrix4 look = stock::look_at ( { 0.0f, 1.0f, 4.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * look;
	stock::vector3 side = stock::project_point ( both, { 0.265f, 0.5f, 0.0f } );
	int32_t x = static_cast < int32_t > ( ( side.x * 0.5f + 0.5f ) * SKINNING_TEST_SIZE );
	int32_t y = static_cast < int32_t > ( ( 0.5f - side.y * 0.5f ) * SKINNING_TEST_SIZE );
	int32_t at = ( stock::clamp ( y, 0, SKINNING_TEST_SIZE - 1 ) * SKINNING_TEST_SIZE + stock::clamp ( x, 0, SKINNING_TEST_SIZE - 1 ) ) * 4;
	int32_t first = -1;
	stock::writer said;

	said.add ( "with the Flex clip's weight at one the ring at half height bulges past the plain arm's side: " ).number ( thin [ at ] ).add ( " against " ).number ( flexed [ at ] );
	report.expect ( thin [ at ] < 40 && flexed [ at ] > 200, said.get ( ) );
	report.same ( skinning_differ ( flexed, given, 0, first ), 0, "a weight set on the drawn item shapes it the same as the clip does" );

}

void tests::skinning_tests ( suite& into ) {

	into.add ( "skinning_reads_joints_binds_weights_and_morphs", skinning_reads_joints_binds_weights_and_morphs );
	into.add ( "skinning_matches_the_processor_on_the_reference", skinning_matches_the_processor_on_the_reference );
	into.add ( "skinning_matches_vulkan", skinning_matches_vulkan );
	into.add ( "skinned_meshes_cast_posed_shadows", skinned_meshes_cast_posed_shadows );
	into.add ( "morph_targets_reshape_skinned_meshes", morph_targets_reshape_skinned_meshes );

}