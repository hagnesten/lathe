#include "tests/faces_tests/faces_tests.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/retargeting/retargeting.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/shelf/shelf.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/stances_tests/stances_tests.h"
#include "workshop/journal/journal.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t tests::faces_node ( models::model& into, const char* name, int32_t parent, stock::vector3 at, float turned ) {

	models::model_node made;

	made.name = stock::text ( name );
	made.parent = parent;
	made.rest.position = at;
	made.rest.rotation = stock::axis_angle ( stock::normalize ( stock::vector3 { 0.3f, 1.0f, -0.5f } ), turned );
	into.nodes.push ( stock::move ( made ) );

	return into.nodes.count ( ) - 1;

}

void tests::faces_morph ( models::model& into, int32_t node, const char* name ) {

	into.nodes [ node ].weights.push ( 0.0f );
	into.nodes [ node ].morph_names.push ( stock::text ( name ) );

}

void tests::faces_weights_clip ( models::model& into, int32_t node, const char* name, const stock::list < float >& half ) {

	models::model_clip clip;
	models::model_channel channel;

	channel.node = node;
	channel.path = MODEL_WEIGHTS;
	channel.parts = half.count ( );

	for ( int32_t k = 0; k < 3; k++ ) {

		channel.times.push ( static_cast < float > ( k ) * 0.5f );

		for ( float weight : half )
			channel.values.push ( k == 1 ? weight : 0.0f );

	}

	clip.name = stock::text ( name );
	clip.length = 1.0f;
	clip.channels.push ( stock::move ( channel ) );
	into.clips.push ( stock::move ( clip ) );

}

void tests::faces_actor ( models::model& out ) {

	int32_t head = faces_node ( out, "Head", -1, { 0.0f, 1.6f, 0.0f } );
	int32_t skin = faces_node ( out, "Skin", head, { 0.0f, 0.0f, 0.0f } );
	stock::list < float > half;

	faces_morph ( out, skin, "jawOpen" );
	faces_morph ( out, skin, "mouthSmileLeft" );
	faces_morph ( out, skin, "browUp" );
	half.push ( 0.5f );
	half.push ( 0.8f );
	half.push ( 1.0f );
	faces_weights_clip ( out, skin, "Line", half );

}

void tests::faces_puppet ( models::model& out ) {

	int32_t head = faces_node ( out, "Skull", -1, { 0.0f, 0.9f, 0.0f }, 0.7f );
	int32_t skin = faces_node ( out, "Mask", head, { 0.0f, 0.0f, 0.0f } );

	faces_node ( out, "Jaw", head, { 0.0f, -0.05f, 0.02f }, -1.1f );
	faces_morph ( out, skin, "Smile_L_mouth" );
	faces_morph ( out, skin, "Puff" );

}

bool tests::faces_carry ( check& report, const models::model& from, const models::model& to, const animation::face_map* map, animation::skeleton& bones, models::model_clip& out ) {

	animation::skeleton from_bones;
	animation::retarget_plan plan;
	animation::face_map filled;
	stock::list < animation::face_reach > reaches;
	stock::text why;

	if ( !report.expect ( animation::skeletons_make ( from, from_bones, why ) && animation::skeletons_make ( to, bones, why ), why.get ( ) ) )
		return false;

	animation::faces_reaches ( from_bones, -1, from.clips, reaches );
	animation::faces_fill ( reaches, bones, -1, filled );
	plan.from.bones = &from_bones;
	plan.to.bones = &bones;

	return report.expect ( animation::faces_plan ( map ? *map : filled, from_bones, bones, plan.face, why ) && animation::retargeting_clip ( plan, from.clips [ 0 ], out, why ), why.get ( ) );

}

animation::pose tests::faces_posed ( const animation::skeleton& bones, const models::model_clip& clip, float time ) {

	animation::pose out;

	animation::skeletons_rest ( bones, out );
	animation::sampling_clip ( bones, clip, time, out );

	return out;

}

float tests::faces_weight ( const animation::skeleton& bones, const animation::pose& at, const char* name ) {

	int32_t morph = animation::skeletons_morph_find ( bones, animation::machines_key ( name ) );

	return morph >= 0 ? at.weights [ morph ] : -1.0f;

}

void tests::face_names_pair_whatever_their_order ( check& report ) {

	report.expect ( animation::faces_alike ( stock::text ( "jawOpen" ), stock::text ( "Open jaw" ) ), "one target named jawOpen and one named Open jaw are the same" );
	report.expect ( animation::faces_alike ( stock::text ( "face:mouthSmile_L" ), stock::text ( "Mouth Smile Left" ) ), "a name before a colon is left out, and L is left" );
	report.expect ( !animation::faces_alike ( stock::text ( "mouthSmileLeft" ), stock::text ( "mouthSmileRight" ) ) && !animation::faces_alike ( stock::text ( "browUp" ), stock::text ( "browDown" ) ), "left is not right, and up is not down" );
	report.expect ( !animation::faces_alike ( stock::text ( "Target 1" ), stock::text ( "Target 1" ) ), "targets without a name of their own are never taken for one another" );
	report.expect ( animation::faces_is_jaw ( stock::text ( "rig:Jaw" ) ) && !animation::faces_is_jaw ( stock::text ( "Jaw end" ) ) && animation::faces_opens_jaw ( stock::text ( "MouthOpen" ) ) && !animation::faces_opens_jaw ( stock::text ( "jawOpenWide" ) ), "the jaw joint and the target that opens it are known" );

}

void tests::face_performances_reach_other_controls ( check& report ) {

	models::model actor;
	models::model puppet;
	animation::skeleton bones;
	models::model_clip clip;

	faces_actor ( actor );
	faces_puppet ( puppet );

	if ( !faces_carry ( report, actor, puppet, nullptr, bones, clip ) )
		return;

	animation::pose half = faces_posed ( bones, clip, 0.5f );
	animation::pose quarter = faces_posed ( bones, clip, 0.25f );
	const stock::transform& jaw = half.locals [ 2 ];
	stock::quaternion above = bones.joints [ 0 ].rest.rotation;
	stock::quaternion turned = above * jaw.rotation * stock::conjugate ( above * bones.joints [ 2 ].rest.rotation );
	stock::quaternion wanted = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, FACES_JAW_OPEN * 0.5f * stock::pi_float / 180.0f );

	report.expect ( clip.name == "Line" && clip.length == 1.0f, "the clip keeps its name and length" );
	report.expect ( stock::abs ( faces_weight ( bones, half, "Smile_L_mouth" ) - 0.8f ) < 0.0001f && stock::abs ( faces_weight ( bones, quarter, "Smile_L_mouth" ) - 0.4f ) < 0.0001f, "a smile named in another order follows the performance" );
	report.expect ( stock::near ( turned, wanted, 0.0005f ), "where the actor's face has a target the puppet's jaw joint turns, about the character's own side to side axis whatever the joint's axes" );
	report.expect ( stock::length ( jaw.position - bones.joints [ 2 ].rest.position ) == 0.0f, "and stays where it is" );
	report.expect ( faces_weight ( bones, half, "Puff" ) == 0.0f, "a target the actor has no counterpart for rests" );

}

void tests::face_joints_and_targets_drive_each_other ( check& report ) {

	models::model puppet;
	models::model actor;
	animation::skeleton bones;
	models::model_clip clip;
	models::model_clip talk;
	models::model_channel channel;

	faces_puppet ( puppet );
	faces_actor ( actor );
	talk.name = stock::text ( "Talk" );
	talk.length = 1.0f;
	channel.node = 2;
	channel.path = MODEL_TURN;

	stock::quaternion above = puppet.nodes [ 0 ].rest.rotation;

	for ( int32_t k = 0; k < 3; k++ ) {

		stock::quaternion open = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, k == 1 ? 20.0f * stock::pi_float / 180.0f : 0.0f );
		stock::quaternion local = stock::normalize ( stock::conjugate ( above ) * open * above * puppet.nodes [ 2 ].rest.rotation );

		channel.times.push ( static_cast < float > ( k ) * 0.5f );
		channel.values.add ( &local.x, 4 );

	}

	talk.channels.push ( stock::move ( channel ) );
	puppet.clips.push ( stock::move ( talk ) );

	if ( !faces_carry ( report, puppet, actor, nullptr, bones, clip ) )
		return;

	float half = faces_weight ( bones, faces_posed ( bones, clip, 0.25f ), "jawOpen" );
	float whole = faces_weight ( bones, faces_posed ( bones, clip, 0.5f ), "jawOpen" );

	report.expect ( stock::abs ( whole - 1.0f ) < 0.0005f && stock::abs ( half - 0.5f ) < 0.0005f, stock::writer ( ).add ( "the widest the jaw joint opens is the target whole, and half way is half of it: " ).fixed ( half, 4 ).add ( ", " ).fixed ( whole, 4 ).get ( ) );

}

void tests::face_tables_mix_sources_and_clamp ( check& report ) {

	models::model actor;
	models::model puppet;
	animation::skeleton bones;
	models::model_clip clip;
	animation::face_map map;
	animation::face_row puff;
	animation::face_row slide;

	faces_actor ( actor );
	faces_puppet ( puppet );
	puff.to.name = stock::text ( "Puff" );
	puff.from.push ( { .of = { .name = stock::text ( "browUp" ) }, .low = 0.0f, .high = 0.5f, .least = 0.0f, .most = 0.4f } );
	puff.from.push ( { .of = { .name = stock::text ( "mouthSmileLeft" ) }, .low = 1.0f, .high = 0.0f, .least = 0.0f, .most = 1.0f } );
	slide.to = { .name = stock::text ( "Jaw" ), .channel = animation::face_channel::MOVE_Z };
	slide.from.push ( { .of = { .name = stock::text ( "jawOpen" ) }, .most = 0.02f } );
	map.rows.push ( puff );
	map.rows.push ( slide );

	if ( !faces_carry ( report, actor, puppet, &map, bones, clip ) )
		return;

	animation::pose half = faces_posed ( bones, clip, 0.5f );
	stock::vector3 moved = stock::rotate ( bones.joints [ 0 ].rest.rotation, half.locals [ 2 ].position - bones.joints [ 2 ].rest.position );

	report.expect ( stock::abs ( faces_weight ( bones, half, "Puff" ) - 0.6f ) < 0.0001f, "a row adds up its sources, one past its range held at the most and one turned around" );
	report.expect ( stock::length ( moved - stock::vector3 { 0.0f, 0.0f, 0.01f } ) < 0.00001f, "a joint is moved along the character's own axis" );
	report.expect ( faces_weight ( bones, half, "Smile_L_mouth" ) == 0.0f, "and what the table leaves out rests" );

	animation::face_plan plan;
	animation::skeleton from;
	stock::text why;

	map.rows [ 0 ].from [ 0 ].of.name = stock::text ( "earWiggle" );
	animation::skeletons_make ( actor, from, why );
	report.expect ( !animation::faces_plan ( map, from, bones, plan, why ) && why == "the face table names earWiggle, a morph target the model it reads does not have", why.get ( ) );

}

void tests::face_tables_read_write_and_refuse ( check& report ) {

	const char* table = "[ { \"of\": \"art/actor.glb\", \"rows\": [ { \"to\": \"Jaw\", \"channel\": \"turn_x\", \"from\": [ { \"of\": \"jawOpen\", \"most\": 18 }, { \"of\": \"Chin\", \"channel\": \"move_y\", \"low\": 0, \"high\": -0.02, \"most\": 4 } ] } ] } ]";
	const char* broken [ 6 ] = {
		"[ { \"rows\": [ ] } ]",
		"[ { \"of\": \"a.glb\", \"rows\": [ ] }, { \"of\": \"a.glb\", \"rows\": [ ] } ]",
		"[ { \"of\": \"a.glb\", \"rows\": [ { \"to\": \"Jaw\", \"from\": [ ] } ] } ]",
		"[ { \"of\": \"a.glb\", \"rows\": [ { \"to\": \"Jaw\", \"channel\": \"spin\", \"from\": [ { \"of\": \"b\" } ] } ] } ]",
		"[ { \"of\": \"a.glb\", \"rows\": [ { \"to\": \"Jaw\", \"from\": [ { \"of\": \"b\", \"low\": 1 } ] } ] } ]",
		"[ { \"of\": \"a.glb\", \"rows\": [ { \"to\": \"Jaw\", \"from\": [ { \"of\": \"b\", \"most\": 1e300 } ] } ] } ]"
	};

	stock::json_document json;
	stock::json_document again;
	stock::list < animation::face_map > maps;
	stock::list < animation::face_map > kept;
	stock::json_writer to;
	stock::text why;

	stock::json_read ( table, stock::text ( table ).size ( ), json );

	if ( !report.expect ( animation::faces_read ( json, 0, maps, why ) && maps.count ( ) == 1 && maps [ 0 ].rows.count ( ) == 1 && maps [ 0 ].rows [ 0 ].from.count ( ) == 2, "a table with one row of two sources is read" ) )
		return;

	animation::faces_write ( maps, to );

	stock::text written = to.out.take ( );
	stock::json_read ( written.get ( ), written.size ( ), again );

	bool same = animation::faces_read ( again, 0, kept, why ) && kept.count ( ) == 1 && kept [ 0 ].path == maps [ 0 ].path && kept [ 0 ].rows.count ( ) == 1 && animation::faces_same ( kept [ 0 ].rows [ 0 ].to, maps [ 0 ].rows [ 0 ].to );

	for ( int32_t s = 0; same && s < 2; s++ ) {

		const animation::face_source& a = maps [ 0 ].rows [ 0 ].from [ s ];
		const animation::face_source& b = kept [ 0 ].rows [ 0 ].from [ s ];

		same = animation::faces_same ( a.of, b.of ) && a.low == b.low && a.high == b.high && a.least == b.least && a.most == b.most;

	}

	report.expect ( same, "and written so that it reads the same again" );

	for ( const char* one : broken ) {

		stock::json_document bad;

		stock::json_read ( one, stock::text ( one ).size ( ), bad );
		report.expect ( !animation::faces_read ( bad, 0, maps, why ), one );

	}

}

bool tests::faces_bench_open ( check& report, figures_bench& made ) {

	stock::list < uint8_t > arm;

	if ( !figures_bench_open ( report, made ) )
		return false;

	figure_arm ( "", arm );
	os::file_replace ( stock::path_join ( made.root, "arm.glb" ), arm.data ( ), arm.count ( ) );

	workshop::action_result borrowed = figures_act ( made, faces_line ( made, "body_borrow" ).get ( ) );

	return report.expect ( borrowed.fine && borrowed.message == stock::writer ( ).add ( "borrowed " ).number ( FACES_TEST_CLIPS ).add ( " clips of arm.glb" ).get ( ), borrowed.message.get ( ) );

}

stock::text tests::faces_line ( const figures_bench& made, const char* action, const char* rest ) {

	return stock::writer ( ).add ( action ).add ( " id=@" ).natural ( made.hero ).add ( " path=arm.glb " ).add ( rest ).take ( );

}

float tests::faces_head_turn ( float time ) {

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	int32_t flex = model ? animation::shelf_clip_find ( *model, "Flex" ) : -1;

	if ( flex < 0 )
		return -1.0f;

	animation::pose posed = faces_posed ( model->bones, model->clips [ flex ], time );

	return stock::angle_between ( posed.locals [ FIGURE_HEAD ].rotation, model->rest.locals [ FIGURE_HEAD ].rotation ) * 180.0f / stock::pi_float;

}

void tests::face_tables_are_edited_and_undone ( check& report ) {

	figures_bench made;

	if ( !faces_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	report.expect ( faces_head_turn ( 1.0f ) == 0.0f, "the hero has nothing named like the arm's target, so the borrowed clip leaves it at rest" );

	workshop::action_result read = figures_act ( made, faces_line ( made, "face_map_read" ).get ( ) );

	report.expect ( read.fine && read.value.find ( "\"by_hand\":false" ) >= 0 && read.value.find ( "\"Bulge\"" ) >= 0, "the table read lists the target that moves" );

	workshop::action_result set = figures_act ( made, faces_line ( made, "face_map_set", "to=Head channel=turn_y from=Bulge most=30" ).get ( ) );

	report.expect ( set.fine && set.message == "Bulge drives Head turn y", set.message.get ( ) );
	report.expect ( stock::abs ( faces_head_turn ( 1.0f ) - 30.0f ) < 0.05f && stock::abs ( faces_head_turn ( 0.5f ) - 15.0f ) < 0.05f, "a row by hand turns the head 30 degrees at the target's whole weight and 15 at half" );
	report.expect ( figures_act ( made, faces_line ( made, "face_map_set", "to=Head channel=turn_y from=Bulge high=0.5" ).get ( ) ).fine && stock::abs ( faces_head_turn ( 0.5f ) - 30.0f ) < 0.05f && stock::abs ( faces_head_turn ( 1.0f ) - 30.0f ) < 0.05f, "a narrower range gets there sooner and holds, what the row said before being kept" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && stock::abs ( faces_head_turn ( 0.5f ) - 15.0f ) < 0.05f, "one undo takes the range back" );
	report.expect ( !figures_act ( made, faces_line ( made, "face_map_set", "to=Head channel=turn_y from=Bulge low=1" ).get ( ) ).fine, "a range with no width is refused" );
	report.expect ( !figures_act ( made, faces_line ( made, "face_map_set", "to=Horn channel=turn_y from=Bulge" ).get ( ) ).fine && !figures_act ( made, faces_line ( made, "face_map_set", "to=Head channel=turn_y from=Dent" ).get ( ) ).fine, "and so are controls neither model has" );
	report.expect ( !figures_act ( made, faces_line ( made, "face_map_remove", "to=Head channel=turn_x" ).get ( ) ).fine && figures_act ( made, faces_line ( made, "face_map_remove", "to=Head channel=turn_y" ).get ( ) ).fine && faces_head_turn ( 1.0f ) == 0.0f, "a row that is there is taken out" );
	report.expect ( figures_act ( made, faces_line ( made, "face_map_reset" ).get ( ) ).fine && !figures_act ( made, faces_line ( made, "face_map_reset" ).get ( ) ).fine, "and the table once" );
	figures_bench_close ( made );

}

void tests::face_table_view_adds_and_removes_sources ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !faces_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, faces_line ( made, "face_map_set", "to=Head channel=turn_y from=Bulge most=30" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	workshop::shell_act ( shell, "body_edit" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	stances_press ( shell, "Face" );
	report.expect ( shell.animation.face.path == "arm.glb" && shell_node ( shell, gui::node_kind::TEXT, "Face control and what drives it" ), "Face beside the borrowed model shows its table" );

	stock::writer small;

	shell_audit_notes ( shell, 1100.0f, 700.0f, small );
	report.expect ( small.take ( ).find ( "Pick a" ) < 0, "at 1100 by 700 the note that says to pick a control wraps to its column" );
	shell.animation.face.control = stock::text ( "Head" );
	shell.animation.face.channel = animation::face_channel::TURN_Y;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "What drives Head" ) && shell_node ( shell, gui::node_kind::TEXT, "Reads" ) && shell_node ( shell, gui::node_kind::FIELD, "30.0" ), "the picked control shows what drives it and over which range" );

	stock::writer cut;
	int32_t notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, cut );

	report.expect ( notes == 0, notes == 0 ? "at 1920 by 1080 nothing it shows is cut off, even in the widest font" : cut.get ( ) );
	stances_press ( shell, "Pair by names" );
	report.expect ( faces_head_turn ( 1.0f ) == 0.0f, "Pair by names drops the table" );
	report.expect ( workshop::journal_undo ( made.bench.doc ) && stock::abs ( faces_head_turn ( 1.0f ) - 30.0f ) < 0.05f, "and one undo brings it back" );
	stances_press ( shell, "Face" );
	report.expect ( shell.animation.face.path.empty ( ) && shell_node ( shell, gui::node_kind::TEXT, "Body part and its joint" ), "Face again goes back to the parts" );
	figures_bench_close ( made );

}

void tests::faces_tests ( suite& into ) {

	into.add ( "face_names_pair_whatever_their_order", face_names_pair_whatever_their_order );
	into.add ( "face_performances_reach_other_controls", face_performances_reach_other_controls );
	into.add ( "face_joints_and_targets_drive_each_other", face_joints_and_targets_drive_each_other );
	into.add ( "face_tables_mix_sources_and_clamp", face_tables_mix_sources_and_clamp );
	into.add ( "face_tables_read_write_and_refuse", face_tables_read_write_and_refuse );
	into.add ( "face_tables_are_edited_and_undone", face_tables_are_edited_and_undone );
	into.add ( "face_table_view_adds_and_removes_sources", face_table_view_adds_and_removes_sources );

}