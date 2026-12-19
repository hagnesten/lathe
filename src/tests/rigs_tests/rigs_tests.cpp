#include "tests/rigs_tests/rigs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/skins/skins.h"
#include "animation/weights/weights.h"
#include "workshop/views/scene/scene.h"
#include "workshop/naming/naming.h"
#include "fonts/builtin/pixel/pixel.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::rigs_put ( stock::list < uint8_t >& out, uint64_t value, int32_t size ) {

	for ( int32_t i = size - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::rigs_psd ( const rigs_layer* layers, int32_t count, int32_t width, int32_t height, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > records;
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > info;
	stock::list < uint8_t > section;

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( "8BPS" ), 4 );
	rigs_put ( out, 1, 2 );
	rigs_put ( out, 0, 6 );
	rigs_put ( out, 4, 2 );
	rigs_put ( out, static_cast < uint64_t > ( height ), 4 );
	rigs_put ( out, static_cast < uint64_t > ( width ), 4 );
	rigs_put ( out, 8, 2 );
	rigs_put ( out, 3, 2 );
	rigs_put ( out, 0, 4 );
	rigs_put ( out, 0, 4 );

	for ( int32_t l = 0; l < count; l++ ) {

		const rigs_layer& one = layers [ l ];
		int32_t wide = one.right - one.left;
		int32_t high = one.bottom - one.top;
		const int32_t ids [ 4 ] = { -1, 0, 1, 2 };
		int32_t name = stock::length ( one.name );
		int32_t padded = ( name + 1 + 3 ) / 4 * 4;

		rigs_put ( records, static_cast < uint64_t > ( one.top ), 4 );
		rigs_put ( records, static_cast < uint64_t > ( one.left ), 4 );
		rigs_put ( records, static_cast < uint64_t > ( one.bottom ), 4 );
		rigs_put ( records, static_cast < uint64_t > ( one.right ), 4 );
		rigs_put ( records, 4, 2 );

		for ( int32_t c = 0; c < 4; c++ ) {

			rigs_put ( records, static_cast < uint64_t > ( static_cast < uint16_t > ( ids [ c ] ) ), 2 );
			rigs_put ( records, static_cast < uint64_t > ( 2 + wide * high ), 4 );

		}

		records.add ( reinterpret_cast < const uint8_t* > ( "8BIMnorm" ), 8 );
		records.push ( 255 );
		records.push ( 0 );
		records.push ( 0 );
		records.push ( 0 );
		rigs_put ( records, static_cast < uint64_t > ( 8 + padded ), 4 );
		rigs_put ( records, 0, 4 );
		rigs_put ( records, 0, 4 );
		records.push ( static_cast < uint8_t > ( name ) );
		records.add ( reinterpret_cast < const uint8_t* > ( one.name ), name );

		for ( int32_t p = name + 1; p < padded; p++ )
			records.push ( 0 );

		for ( int32_t c = 0; c < 4; c++ ) {

			rigs_put ( pixels, 0, 2 );

			for ( int32_t i = 0; i < wide * high; i++ )
				pixels.push ( c == 0 ? 255 : one.color [ c - 1 ] );

		}

	}

	rigs_put ( info, static_cast < uint64_t > ( static_cast < uint16_t > ( count ) ), 2 );
	info.add ( records.data ( ), records.count ( ) );
	info.add ( pixels.data ( ), pixels.count ( ) );

	if ( info.count ( ) % 2 != 0 )
		info.push ( 0 );

	rigs_put ( section, static_cast < uint64_t > ( info.count ( ) ), 4 );
	section.add ( info.data ( ), info.count ( ) );
	rigs_put ( section, 0, 4 );
	rigs_put ( out, static_cast < uint64_t > ( section.count ( ) ), 4 );
	out.add ( section.data ( ), section.count ( ) );
	rigs_put ( out, 0, 2 );

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t i = 0; i < width * height; i++ )
			out.push ( c == 3 ? 0 : 128 );

}

int32_t tests::rigs_body ( rigs_layer* out ) {

	const char* names [ 10 ] = { "Shin R", "Leg R", "Shin L", "Leg L", "Torso", "Hand R", "Arm R", "Hand L", "Arm L", "Head" };
	const int32_t boxes [ 10 ] [ 4 ] = { { 22, 46, 28, 58 }, { 22, 34, 28, 48 }, { 12, 46, 18, 58 }, { 12, 34, 18, 48 }, { 10, 14, 30, 38 }, { 30, 28, 36, 38 }, { 29, 15, 35, 30 }, { 4, 28, 10, 38 }, { 5, 15, 11, 30 }, { 13, 1, 27, 16 } };

	for ( int32_t i = 0; i < 10; i++ ) {

		out [ i ].name = names [ i ];
		out [ i ].left = boxes [ i ] [ 0 ];
		out [ i ].top = boxes [ i ] [ 1 ];
		out [ i ].right = boxes [ i ] [ 2 ];
		out [ i ].bottom = boxes [ i ] [ 3 ];
		out [ i ].color [ 0 ] = static_cast < uint8_t > ( 40 + i * 20 );
		out [ i ].color [ 1 ] = static_cast < uint8_t > ( 200 - i * 15 );
		out [ i ].color [ 2 ] = 90;

	}

	return 10;

}

animation::rig_part tests::rigs_box ( double left, double bottom, double right, double top ) {

	animation::rig_part made;

	made.left = left;
	made.bottom = bottom;
	made.right = right;
	made.top = top;

	return made;

}

void tests::rigs_plan_hangs_parts_from_their_joints ( check& report ) {

	stock::list < animation::rig_part > parts;

	parts.push ( rigs_box ( -8.0, -28.0, -2.0, -16.0 ) );
	parts.push ( rigs_box ( -8.0, -18.0, -2.0, -4.0 ) );
	parts.push ( rigs_box ( -10.0, -8.0, 10.0, 16.0 ) );
	parts.push ( rigs_box ( -16.0, -8.0, -10.0, 2.0 ) );
	parts.push ( rigs_box ( -15.0, 0.0, -9.0, 15.0 ) );
	parts.push ( rigs_box ( -7.0, 14.0, 7.0, 29.0 ) );

	report.expect ( animation::rigs_plan ( parts ), "six parts are planned" );

	const animation::rig_part& shin = parts [ 0 ];
	const animation::rig_part& leg = parts [ 1 ];
	const animation::rig_part& torso = parts [ 2 ];
	const animation::rig_part& hand = parts [ 3 ];
	const animation::rig_part& arm = parts [ 4 ];
	const animation::rig_part& head = parts [ 5 ];

	report.expect ( torso.parent == -1 && torso.rank == 0 && torso.joint_x == 0.0 && torso.joint_y == -8.0 && torso.tip_y == 16.0 && torso.length == 24.0, "the largest part is the root, from its bottom middle to its top" );
	report.expect ( head.parent == 2 && head.joint_x == 0.0 && head.joint_y == 15.0 && head.tip_y == 29.0 && head.length == 14.0 && stock::abs ( head.angle - 1.5707963 ) < 1.0e-6, "the head hangs from the middle of where it overlaps the torso and points up" );
	report.expect ( arm.parent == 2 && arm.joint_x == -12.0 && arm.joint_y == 15.0 && arm.tip_y == 0.0 && stock::abs ( arm.angle + 1.5707963 ) < 1.0e-6, "an arm beside the torso hangs from its top end, the shoulder" );
	report.expect ( hand.parent == 4 && hand.joint_y == 1.0 && hand.tip_y == -8.0 && hand.length == 9.0, "the hand hangs from the arm it overlaps more than anything, at their overlap" );
	report.expect ( leg.parent == 2 && leg.joint_y == -6.0 && leg.tip_y == -18.0 && shin.parent == 1 && shin.joint_y == -17.0 && shin.tip_y == -28.0, "legs hang from the hips and shins from the legs" );

	stock::list < animation::rig_part > apart;

	apart.push ( rigs_box ( 0.0, 0.0, 4.0, 2.0 ) );
	apart.push ( rigs_box ( 6.0, 0.5, 9.0, 1.5 ) );
	animation::rigs_plan ( apart );
	report.expect ( apart [ 1 ].parent == 0 && apart [ 1 ].joint_x == 6.0 && apart [ 1 ].tip_x == 9.0 && apart [ 1 ].angle == 0.0, "a part that touches nothing hangs from the nearest by its nearer end" );

	stock::list < animation::rig_part > none;

	report.expect ( !animation::rigs_plan ( none ), "nothing is no rig" );

}

void tests::rigs_create_rigs_layered_art ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-rig", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	rigs_layer layers [ 10 ];
	int32_t count = rigs_body ( layers );
	stock::list < uint8_t > bytes;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	rigs_psd ( layers, count, RIGS_TESTS_WIDTH, RIGS_TESTS_HEIGHT, bytes );
	os::folder_create ( stock::path_join ( root, stock::text ( "art" ) ) );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/body.psd" ) ), bytes.data ( ), bytes.count ( ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_layers path=\"art/body.psd\" pixels=1" );
	uint64_t character = workshop::actions_id ( made.value.get ( ) );

	if ( !report.expect ( made.fine, made.message.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::text before = journal_text ( bench );
	int32_t steps = bench.doc.at;
	workshop::action_result rigged = workshop::actions_command ( registry, at, stock::writer ( ).add ( "rig_create id=@" ).natural ( character ).get ( ) );
	world::entity top = world::scenes_find ( bench.game, character );
	stock::list < world::entity > bones;

	animation::bones_under ( bench.game, top, bones );
	report.expect ( rigged.fine && bench.doc.at == steps + 1 && bones.count ( ) == 10 && rigged.message == "rigged body with 10 bones, Torso at the root", rigged.message.get ( ) );

	auto named = [ & ] ( const char* name ) {

		for ( world::entity bone : bones )
			if ( workshop::naming_title ( bench.game, bone ) == name )
				return bone;

		return world::entity ( );

	};

	world::entity torso = named ( "Torso" );
	world::entity skeleton = torso.valid ( ) ? world::hierarchy_parent ( bench.game, torso ) : world::entity ( );

	report.expect ( skeleton.valid ( ) && workshop::naming_title ( bench.game, skeleton ) == "Skeleton" && world::hierarchy_parent ( bench.game, skeleton ) == top && animation::bones_parent ( bench.game, named ( "Head" ) ) == torso && animation::bones_parent ( bench.game, named ( "Hand L" ) ) == named ( "Arm L" ) && animation::bones_parent ( bench.game, named ( "Shin R" ) ) == named ( "Leg R" ), "a Skeleton holds the chain: the torso at the root, the head and arms on it, hands on arms and shins on legs" );

	double x = 0.0;
	double y = 0.0;
	animation::affine_2d shoulder = animation::bones_place ( bench.game, named ( "Arm L" ) );

	animation::bones_tip ( bench.game, named ( "Arm L" ), x, y );
	stock::writer arm_said;

	arm_said.add ( "the left arm's bone runs from the shoulder down to the end of the arm: " ).real ( shoulder.x ).letter ( ' ' ).real ( shoulder.y ).add ( " to " ).real ( x ).letter ( ' ' ).real ( y );
	report.expect ( stock::abs ( shoulder.x + 12.0 ) < 1.0e-4 && stock::abs ( shoulder.y - 15.0 ) < 1.0e-4 && stock::abs ( x + 12.0 ) < 1.0e-4 && stock::abs ( y ) < 1.0e-4, arm_said.get ( ) );

	stock::list < world::entity > sprites;
	int32_t bound = 0;

	for ( int32_t index = 0; index < bench.game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( bench.game.entities, static_cast < uint32_t > ( index ) );
		animation::skin_data data;
		stock::text why;

		if ( !one.valid ( ) || !world::world_has ( bench.game, one, bench.game.types.sprite_2d ) )
			continue;

		sprites.push ( one );

		if ( animation::skins_read ( bench.game, one, data, why ) && data.bound && data.bones [ 0 ].valid ( ) && workshop::naming_title ( bench.game, data.bones [ 0 ] ) == workshop::naming_title ( bench.game, one ) )
			bound++;

	}

	report.expect ( sprites.count ( ) == 10 && bound == 10, "every layer's sprite is bound to the bone named after it" );

	world::entity hand_sprite;

	for ( world::entity one : sprites )
		if ( workshop::naming_title ( bench.game, one ) == "Hand L" )
			hand_sprite = one;

	animation::skin_mesh mesh;

	animation::skins_mesh ( bench.game, hand_sprite, mesh );
	report.expect ( mesh.points.count ( ) == 8 && stock::abs ( mesh.points [ 0 ] + 16.0 ) < 1.0e-5 && stock::abs ( mesh.points [ 1 ] + 8.0 ) < 1.0e-5, "at rest the bound sprites lie where the layers do" );

	animation::channels_set ( bench.game, named ( "Arm L" ), CHANNELS_ANGLE, 0.0f );
	animation::skins_mesh ( bench.game, hand_sprite, mesh );
	report.expect ( mesh.points.count ( ) == 8 && mesh.points [ 0 ] > -12.0 && mesh.points [ 1 ] > 10.0, "turning the arm's bone swings the hand with it" );
	animation::bones_rest ( bench.game, named ( "Arm L" ) );

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "rig_create id=@" ).natural ( character ).get ( ) ).fine, "a character with bones is not rigged twice" );
	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( journal_text ( bench ) == before, "undo takes the whole rig away in one step" );

	workshop::action_result smooth = workshop::actions_command ( registry, at, stock::writer ( ).add ( "rig_create id=@" ).natural ( character ).add ( " blend=true columns=2 rows=4" ).get ( ) );
	animation::skin_data arm;
	stock::text why;
	world::entity arm_sprite;

	for ( world::entity one : sprites )
		if ( world::entities_alive ( bench.game.entities, one ) && workshop::naming_title ( bench.game, one ) == "Arm L" )
			arm_sprite = one;

	report.expect ( smooth.fine && animation::skins_read ( bench.game, arm_sprite, arm, why ) && arm.bones [ 1 ].valid ( ) && workshop::naming_title ( bench.game, arm.bones [ 1 ] ) == "Torso" && arm.weighted && arm.columns == 2 && arm.rows == 4, "with blend each part also leans on its parent's bone by weights" );

	uint64_t empty = workshop::journal_create ( bench.doc );

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "rig_create id=@" ).natural ( empty ).get ( ) ).fine, "an entity with no sprites under it is refused" );
	os::folder_remove_tree ( root );

}

void tests::rigs_weights_paint_by_action_and_brush ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	workshop::action_result first = workshop::actions_command ( registry, at, "bone_create name=Upper length=1" );
	workshop::action_result second = workshop::actions_command ( registry, at, stock::writer ( ).add ( "bone_create name=Lower x=1 length=1 parent=" ).add ( first.value ).get ( ) );
	workshop::action_result third = workshop::actions_command ( registry, at, "bone_create name=Other x=5 length=1" );
	uint64_t sprite = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, sprite, "position.value", "1 0 0" );
	workshop::journal_set ( bench.doc, sprite, "sprite_2d.picture", "\"arm.png\"" );
	workshop::journal_set ( bench.doc, sprite, "sprite_2d.size", "2 0.5" );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_bind id=@" ).natural ( sprite ).add ( " columns=4 rows=1 bones=\"" ).add ( first.value ).letter ( ' ' ).add ( second.value ).letter ( '"' ).get ( ) );

	world::entity skin = world::scenes_find ( bench.game, sprite );
	animation::skin_data data;
	stock::text why;

	animation::skins_read ( bench.game, skin, data, why );

	float lower_before = animation::weights_of ( data.vertices [ 0 ], 1 );
	stock::text unpainted = journal_text ( bench );
	int32_t steps = bench.doc.at;
	workshop::action_result painted = workshop::actions_command ( registry, at, stock::writer ( ).add ( "weights_paint id=@" ).natural ( sprite ).add ( " bone=" ).add ( second.value ).add ( " x=0 y=0 radius=1 strength=1" ).get ( ) );

	animation::skins_read ( bench.game, skin, data, why );
	report.expect ( painted.fine && bench.doc.at == steps + 1 && animation::weights_of ( data.vertices [ 0 ], 1 ) > lower_before + 0.4f && data.vertices [ 0 ].weights [ 0 ] + data.vertices [ 0 ].weights [ 1 ] + data.vertices [ 0 ].weights [ 2 ] + data.vertices [ 0 ].weights [ 3 ] == SKINS_WHOLE, painted.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "weights_paint id=@" ).natural ( sprite ).add ( " bone=" ).add ( third.value ).add ( " x=0 y=0" ).get ( ) ).fine, "a bone the skin does not follow is refused" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "weights_paint id=@" ).natural ( sprite ).add ( " bone=" ).add ( second.value ).add ( " x=40 y=40" ).get ( ) ).fine, "and so is a dab that reaches no point" );
	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( journal_text ( bench ) == unpainted, "undo takes the dab back" );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is there" ) )
		return;

	gui::node view = *found;

	made.selected = sprite;
	workshop::shell_act ( made, "weights_brush" );
	workshop::shell_act ( made, stock::writer ( ).add ( "weights_pick bone=" ).add ( second.value ).add ( " radius=0.6 strength=0.2" ).get ( ) );
	report.expect ( made.weights.held && made.weights.bone == workshop::actions_id ( second.value.get ( ) ) && made.weights.radius == 0.6f, "the brush is taken up with the bone it paints" );

	float from_x = 0.0f;
	float from_y = 0.0f;
	float to_x = 0.0f;
	float to_y = 0.0f;

	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, from_x, from_y );
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.5, 0.0, to_x, to_y );
	steps = bench.doc.at;
	shell_pointer_held ( made, from_x, from_y, false, false );
	shell_pointer_held ( made, from_x, from_y, true, false );

	for ( int32_t i = 1; i <= 4; i++ )
		shell_pointer_held ( made, from_x + ( to_x - from_x ) * static_cast < float > ( i ) / 4.0f, from_y, true, false );

	shell_pointer_held ( made, to_x, to_y, false, false );
	skin = world::scenes_find ( bench.game, sprite );
	animation::skins_read ( bench.game, skin, data, why );
	stock::writer said;

	said.add ( "a drag with the brush paints the points it passes as one step, without picking anything: " ).number ( bench.doc.at - steps ).add ( " steps, " ).add ( bench.doc.steps.back ( ).title ).add ( ", " ).real ( animation::weights_of ( data.vertices [ 0 ], 1 ) ).add ( " from " ).real ( lower_before );
	report.expect ( bench.doc.at == steps + 1 && bench.doc.steps.back ( ).title == "Paint weights" && animation::weights_of ( data.vertices [ 0 ], 1 ) > lower_before + 0.1f && made.selected == sprite, said.get ( ) );

	workshop::shell_act ( made, "weights_brush" );
	report.expect ( !made.weights.held, "and the action puts it down again" );

}

void tests::rigs_tests ( suite& into ) {

	into.add ( "rigs_plan_hangs_parts_from_their_joints", rigs_plan_hangs_parts_from_their_joints );
	into.add ( "rigs_create_rigs_layered_art", rigs_create_rigs_layered_art );
	into.add ( "rigs_weights_paint_by_action_and_brush", rigs_weights_paint_by_action_and_brush );

}