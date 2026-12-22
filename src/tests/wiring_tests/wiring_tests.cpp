#include "tests/wiring_tests/wiring_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/wiring/wiring.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/characters/characters.h"
#include "world/scenes/scenes.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/snapshots/snapshots.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::wiring_test_file =
	"{ \"controls\": [ { \"name\": \"crouch\", \"value\": 0.5, \"least\": 0, \"most\": 2 } ], \"nodes\": [ "
	"{ \"name\": \"foot\", \"kind\": \"joint\", \"joint\": \"Foot\" }, "
	"{ \"name\": \"depth\", \"kind\": \"multiply\", \"a\": \"crouch\", \"b\": -0.2 }, "
	"{ \"name\": \"down\", \"kind\": \"combine\", \"y\": \"depth\" }, "
	"{ \"name\": \"hips\", \"kind\": \"move\", \"joint\": \"Hips\", \"by\": \"down\" }, "
	"{ \"name\": \"plant\", \"kind\": \"reach\", \"joint\": \"Foot\", \"at\": \"foot\", \"pole\": [ 0, 0, 1 ] } ] }";

bool tests::wiring_open ( check& report, const char* letters, animation::wiring& made ) {

	stock::text why;
	bool read = animation::wiring_read ( letters, stock::text ( letters ).size ( ), made, why );

	return report.expect ( read, read ? "the rig reads" : why.get ( ) );

}

void tests::wiring_refused ( check& report, const char* letters, const char* wanted ) {

	animation::wiring made;
	stock::text why;
	bool read = animation::wiring_read ( letters, stock::text ( letters ).size ( ), made, why );

	report.expect ( !read && why == wanted, read ? wanted : why.get ( ) );

}

void tests::rig_graphs_read_write_and_refuse ( check& report ) {

	animation::wiring made;
	animation::wiring again;
	stock::text first;
	stock::text second;

	if ( !wiring_open ( report, wiring_test_file, made ) )
		return;

	animation::wiring_write ( made, first );

	if ( wiring_open ( report, first.get ( ), again ) )
		animation::wiring_write ( again, second );

	report.expect ( first == second && again.nodes.count ( ) == 5 && again.controls.count ( ) == 1, "a rig written and read again writes the same bytes" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"add\", \"a\": \"b\" }, { \"name\": \"b\", \"kind\": \"time\" } ] }", "a of node a takes b, which is no control and no earlier node" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"time\" }, { \"name\": \"a\", \"kind\": \"time\" } ] }", "the rig already has something named a" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"wobble\" } ] }", "node a has no kind a rig knows" );
	wiring_refused ( report, "{ \"controls\": [ { \"name\": \"a\", \"value\": 3 } ] }", "control a needs a least below its most and a value between them" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a.x\", \"kind\": \"time\" } ] }", "a.x has a dot, which picks a part of a value" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"length\", \"value\": [ 1, 2 ] } ] }", "value of node a is not a number, three or four numbers, or a name" );

}

void tests::rig_graphs_work_out_values_in_order ( check& report ) {

	models::model model;
	animation::skeleton bones;
	animation::pose posed;
	animation::wiring made;
	stock::list < animation::wiring_value > values;
	const float controls [ 1 ] = { 0.25f };
	const char* file =
		"{ \"controls\": [ { \"name\": \"c\" } ], \"nodes\": [ "
		"{ \"name\": \"wave\", \"kind\": \"sine\", \"value\": \"c\" }, "
		"{ \"name\": \"sum\", \"kind\": \"add\", \"a\": [ 1, 2, 3 ], \"b\": \"wave\" }, "
		"{ \"name\": \"part\", \"kind\": \"subtract\", \"a\": \"sum.z\", \"b\": 1 }, "
		"{ \"name\": \"spin\", \"kind\": \"angle\", \"axis\": [ 0, 1, 0 ], \"degrees\": 90 }, "
		"{ \"name\": \"swung\", \"kind\": \"turned\", \"value\": [ 0, 0, 2 ], \"by\": \"spin\" }, "
		"{ \"name\": \"far\", \"kind\": \"length\", \"value\": \"swung\" }, "
		"{ \"name\": \"ranged\", \"kind\": \"remap\", \"value\": \"c\", \"from\": 0, \"to\": 0.5, \"into\": 10, \"onto\": 20 }, "
		"{ \"name\": \"clock\", \"kind\": \"time\" } ] }";

	if ( !limbs_humanoid ( report, model, bones ) || !wiring_open ( report, file, made ) )
		return;

	animation::skeletons_rest ( bones, posed );

	uint64_t before = animation::skeletons_pose_hash ( posed );

	animation::wiring_run ( made, bones, controls, 7.5f, 1.0f, posed, values );

	if ( !report.expect ( values.count ( ) == 8, "every node has a value" ) )
		return;

	report.expect ( stock::abs ( values [ 0 ].whole [ 0 ] - 1.0f ) < 0.0001f, "a quarter of a wave is at its top" );
	report.expect ( stock::abs ( values [ 1 ].whole [ 0 ] - 2.0f ) < 0.0001f && stock::abs ( values [ 1 ].whole [ 2 ] - 4.0f ) < 0.0001f, "a number goes into every part of the vector it is added to" );
	report.expect ( stock::abs ( values [ 2 ].whole [ 1 ] - 3.0f ) < 0.0001f, "a part of a value can be taken by itself" );
	report.expect ( stock::abs ( values [ 4 ].whole [ 0 ] - 2.0f ) < 0.0001f && stock::abs ( values [ 4 ].whole [ 2 ] ) < 0.0001f, "a quarter turn about y takes z to x" );
	report.expect ( stock::abs ( values [ 5 ].whole [ 0 ] - 2.0f ) < 0.0001f, "and keeps its length" );
	report.expect ( stock::abs ( values [ 6 ].whole [ 0 ] - 15.0f ) < 0.0001f && values [ 7 ].whole [ 0 ] == 7.5f, "half of one range is half of the other, and time is the time given" );
	report.expect ( animation::skeletons_pose_hash ( posed ) == before, "nodes that only work out values leave the pose alone" );

}

void tests::rig_graphs_pose_joints_from_their_controls ( check& report ) {

	models::model model;
	animation::skeleton bones;
	animation::pose rest;
	animation::pose posed;
	animation::wiring made;
	stock::list < animation::wiring_value > values;
	stock::text why;
	float control = 1.0f;

	if ( !limbs_humanoid ( report, model, bones ) || !wiring_open ( report, wiring_test_file, made ) )
		return;

	made.nodes [ 0 ].joint = bones.joints [ FIGURE_FOOT_L ].name;
	made.nodes [ 3 ].joint = bones.joints [ FIGURE_HIPS ].name;
	made.nodes [ 4 ].joint = bones.joints [ FIGURE_FOOT_L ].name;
	report.expect ( animation::wiring_bind ( made, bones, why ), "every joint the rig names is in the model" );
	animation::skeletons_rest ( bones, rest );
	posed = rest;
	animation::wiring_run ( made, bones, &control, 0.0f, 1.0f, posed, values );

	stock::vector3 sunk = limbs_place ( bones, posed, FIGURE_HIPS ) - limbs_place ( bones, rest, FIGURE_HIPS );

	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.2f, 0.0f } ) < 0.0001f, "the control lowers the hips by 0.2 m" );
	report.expect ( stock::length ( limbs_place ( bones, posed, FIGURE_FOOT_L ) - limbs_place ( bones, rest, FIGURE_FOOT_L ) ) < 0.001f, "the leg bends so the foot stays where it stood" );
	report.expect ( stock::length ( limbs_place ( bones, posed, FIGURE_FOOT_R ) - limbs_place ( bones, rest, FIGURE_FOOT_R ) ) > 0.19f, "the other foot, with nothing to hold it, goes down with the hips" );
	posed = rest;
	animation::wiring_run ( made, bones, &control, 0.0f, 0.0f, posed, values );
	report.expect ( animation::skeletons_pose_hash ( posed ) == animation::skeletons_pose_hash ( rest ), "with no weight the rig leaves the pose alone to the bit" );
	made.nodes [ 3 ].joint = stock::text ( "Tail" );
	report.expect ( !animation::wiring_bind ( made, bones, why ) && why == "node hips names a joint the model does not have: Tail", "a joint the model does not have is named" );
	made.nodes [ 4 ].inputs [ 0 ].from = animation::wiring_from::FIXED;
	made.nodes [ 4 ].inputs [ 0 ].value [ 0 ] = limbs_place ( bones, rest, FIGURE_FOOT_L ).x;
	made.nodes [ 4 ].inputs [ 0 ].value [ 1 ] = 0.3f;
	made.nodes [ 4 ].inputs [ 0 ].value [ 2 ] = 0.1f;
	posed = rest;
	animation::wiring_run ( made, bones, &control, 0.0f, 1.0f, posed, values );
	report.expect ( stock::length ( limbs_place ( bones, posed, FIGURE_HIPS ) - limbs_place ( bones, rest, FIGURE_HIPS ) ) < 0.0001f && stock::abs ( limbs_place ( bones, posed, FIGURE_FOOT_L ).y - 0.3f ) < 0.001f, "its node does nothing, and the foot still lifts to where another node puts it" );

}

void tests::rig_graphs_put_what_is_read_first ( check& report ) {

	animation::wiring made;
	stock::text written;
	int32_t needed = 3;
	int32_t reader = 0;
	const char* file =
		"{ \"nodes\": [ "
		"{ \"name\": \"a\", \"kind\": \"add\" }, "
		"{ \"name\": \"b\", \"kind\": \"time\" }, "
		"{ \"name\": \"c\", \"kind\": \"sine\", \"value\": \"b\" }, "
		"{ \"name\": \"d\", \"kind\": \"add\", \"a\": \"c\" }, "
		"{ \"name\": \"e\", \"kind\": \"add\", \"a\": \"a\", \"b\": \"d\" } ] }";

	if ( !wiring_open ( report, file, made ) )
		return;

	report.expect ( animation::wiring_put_ahead ( made, needed, reader ) && needed == 2 && reader == 3, "what a node is to read goes ahead of it, with all that needs itself" );

	const char* names [ 5 ] = { "b", "c", "d", "a", "e" };
	bool sorted = true;

	for ( int32_t n = 0; n < 5; n++ )
		sorted = sorted && made.nodes [ n ].name == names [ n ];

	report.expect ( sorted && made.nodes [ 1 ].inputs [ 0 ].index == 0 && made.nodes [ 2 ].inputs [ 0 ].index == 1 && made.nodes [ 4 ].inputs [ 0 ].index == 3 && made.nodes [ 4 ].inputs [ 1 ].index == 2, "the rest keeps its order and every input still reads the same node" );
	needed = 4;
	reader = 0;
	report.expect ( !animation::wiring_put_ahead ( made, needed, reader ), "a node that needs the reader cannot go ahead of it" );
	animation::wiring_drop ( made, animation::wiring_from::NODE, 1 );
	animation::wiring_write ( made, written );
	report.expect ( made.nodes [ 1 ].name == "d" && made.nodes [ 1 ].inputs [ 0 ].from == animation::wiring_from::FIXED && made.nodes [ 3 ].inputs [ 1 ].index == 1 && wiring_open ( report, written.get ( ), made ), "an input that read a removed node goes back to its number and the others follow theirs" );

}

void tests::rigs_pose_characters_on_the_tick_and_rewind ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::skeleton& bones = stage.model->bones;
	stock::text file = stock::writer ( ).add ( "{ \"controls\": [ { \"name\": \"crouch\" } ], \"nodes\": [ { \"name\": \"foot\", \"kind\": \"joint\", \"joint\": \"" ).add ( bones.joints [ FIGURE_FOOT_L ].name ).add ( "\" }, { \"name\": \"depth\", \"kind\": \"multiply\", \"a\": \"crouch\", \"b\": -0.2 }, { \"name\": \"down\", \"kind\": \"combine\", \"y\": \"depth\" }, { \"name\": \"hips\", \"kind\": \"move\", \"joint\": \"" ).add ( bones.joints [ FIGURE_HIPS ].name ).add ( "\", \"by\": \"down\" }, { \"name\": \"plant\", \"kind\": \"reach\", \"joint\": \"" ).add ( bones.joints [ FIGURE_FOOT_L ].name ).add ( "\", \"at\": \"foot\", \"pole\": [ 0, 0, 1 ] } ] }" ).take ( );
	animation::pose plain;
	animation::pose low;
	animation::pose posed;
	world::snapshot start;
	world::store_handle path;
	lathe::rig_3d rig;

	report.expect ( os::file_replace ( stock::path_join ( stage.root, "hero.rig" ), file.get ( ), file.size ( ) ) == os::file_error::NONE, "a rig file is written" );
	world::store_text_set ( stage.game.data, path, "hero.rig" );
	world::cells_hold ( rig.rig, path );
	world::cells_put ( stage.game, stage.hero, stage.game.types.rig_3d, rig );
	world::snapshot_take ( stage.game, start );
	animator_ticks ( stage, 12 );
	animator_pose ( stage, plain );
	world::snapshot_restore ( stage.game, start );
	world::cells_edit < lathe::rig_3d > ( stage.game, stage.hero, stage.game.types.rig_3d )->set ( "crouch", 1.0f );
	animator_ticks ( stage, 12 );
	animator_pose ( stage, low );

	uint64_t first = world::snapshot_hash ( stage.game );
	stock::vector3 sunk = limbs_place ( bones, low, FIGURE_HIPS ) - limbs_place ( bones, plain, FIGURE_HIPS );

	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.2f, 0.0f } ) < 0.0001f, "a control set by the game lowers the hips of a walking character by 0.2 m" );
	report.expect ( stock::length ( limbs_place ( bones, low, FIGURE_FOOT_L ) - limbs_place ( bones, plain, FIGURE_FOOT_L ) ) < 0.001f, "while its left foot goes where the walk puts it" );
	world::snapshot_restore ( stage.game, start );
	world::cells_edit < lathe::rig_3d > ( stage.game, stage.hero, stage.game.types.rig_3d )->set ( "crouch", 1.0f );
	animator_ticks ( stage, 12 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "going back 12 ticks and on again gives the same bits" );
	world::world_remove ( stage.game, stage.hero, stage.game.types.animator_3d );
	animator_ticks ( stage, 5 );
	animator_pose ( stage, posed );
	sunk = limbs_place ( bones, posed, FIGURE_HIPS ) - limbs_place ( bones, stage.model->rest, FIGURE_HIPS );
	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.2f, 0.0f } ) < 0.0001f, "without an animator it poses the rest pose, and does not add up tick after tick" );
	animator_stage_close ( stage );

}

stock::text tests::wiring_file ( const figures_bench& made ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::path_join ( made.root, "hero.rig" ), bytes ) != os::file_error::NONE )
		return stock::text ( );

	return stock::writer ( ).add ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ).take ( );

}

const animation::wiring* tests::wiring_kept ( ) {

	const animation::shelf_wiring* kept = animation::shelf_wiring_find ( nullptr, "hero.rig" );

	return kept && !kept->failed ? &kept->made : nullptr;

}

void tests::rig_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::text create = stock::writer ( ).add ( "rig_create_3d path=hero.rig id=@" ).natural ( made.hero ).take ( );

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );

	workshop::action_result done = figures_act ( made, create.get ( ) );

	report.expect ( done.fine, done.message.get ( ) );
	report.expect ( !figures_act ( made, create.get ( ) ).fine, "rig_create_3d does not write over a rig that is there" );

	stock::text before = wiring_file ( made );
	int32_t steps = made.bench.doc.at;

	report.expect ( figures_act ( made, "rig_node_add path=hero.rig kind=move name=sink joint=Hips" ).fine && figures_act ( made, "rig_node_add path=hero.rig kind=combine" ).value == "combine 1", "nodes are added, named after their kind when no name is given" );
	report.expect ( figures_act ( made, "rig_control_add path=hero.rig name=crouch value=0.25 most=2" ).fine, "and a control" );
	report.expect ( figures_act ( made, "rig_node_set path=hero.rig node=\"combine 1\" name=down input=y value=crouch" ).fine && figures_act ( made, "rig_node_set path=hero.rig node=sink input=by value=down" ).fine, "an input takes a control or a node" );

	const animation::wiring* kept = wiring_kept ( );

	report.expect ( kept && kept->nodes [ 0 ].name == "down" && kept->nodes [ 1 ].name == "sink" && kept->nodes [ 1 ].inputs [ 0 ].index == 0, "the node it reads is moved ahead" );
	report.expect ( figures_act ( made, "rig_node_set path=hero.rig node=down input=x value=down" ).message == "down cannot read down, which needs down itself", "a loop is refused" );
	report.expect ( !figures_act ( made, "rig_node_set path=hero.rig node=down input=x value=nothing" ).fine && !figures_act ( made, "rig_node_set path=hero.rig node=down input=w value=1" ).fine && !figures_act ( made, "rig_control_set path=hero.rig control=crouch name=down" ).fine && !figures_act ( made, "rig_control_set path=hero.rig control=crouch least=3" ).fine, "and so are names that are not there or taken, and a range the wrong way round" );
	report.expect ( figures_act ( made, "rig_node_set path=hero.rig node=sink input=by value=\"0 -0.5 0\"" ).fine && wiring_kept ( )->nodes [ 1 ].inputs [ 0 ].value [ 1 ] == -0.5f && figures_act ( made, "rig_control_remove path=hero.rig control=crouch" ).fine && wiring_kept ( )->nodes [ 0 ].inputs [ 1 ].from == animation::wiring_from::FIXED, "an input takes numbers again, and lets go of a control that is removed" );

	while ( made.bench.doc.at > steps && workshop::journal_undo ( made.bench.doc ) )
		continue;

	report.expect ( wiring_file ( made ) == before, "undoing every step gives the file back" );
	figures_bench_close ( made );

}

void tests::rig_controls_pose_a_stopped_character ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	const animation::shelf_model* model = play::characters_model ( *made.bench.doc.in, world::scenes_find ( *made.bench.doc.in, made.hero ) );

	if ( !report.expect ( model && !model->failed, "the character has a model" ) ) {

		figures_bench_close ( made );

		return;

	}

	const stock::text& hips = model->bones.joints [ FIGURE_HIPS ].name;
	const stock::vector3 rest = limbs_place ( model->bones, model->rest, FIGURE_HIPS );
	animation::pose posed;

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "rig_create_3d path=hero.rig id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "rig_control_add path=hero.rig name=lift most=2" );
	figures_act ( made, "rig_node_add path=hero.rig kind=combine name=up" );
	figures_act ( made, stock::writer ( ).add ( "rig_node_add path=hero.rig kind=move name=raise joint=" ).add ( hips ).get ( ) );
	figures_act ( made, "rig_node_set path=hero.rig node=up input=y value=lift" );
	figures_act ( made, "rig_node_set path=hero.rig node=raise input=by value=up" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_act ( made, stock::writer ( ).add ( "rig_set id=@" ).natural ( made.hero ).add ( " name=lift value=0.5" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_pose ( made, posed );
	report.expect ( stock::abs ( limbs_place ( model->bones, posed, FIGURE_HIPS ).y - rest.y - 0.5f ) < 0.0001f, "setting a control moves the character while the game is stopped" );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Controls" ) && shell_node ( shell, gui::node_kind::TEXT, "lift" ), "and the inspector lists it by name" );
	figures_act ( made, stock::writer ( ).add ( "rig_set id=@" ).natural ( made.hero ).add ( " name=lift value=9" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_pose ( made, posed );
	report.expect ( stock::abs ( limbs_place ( model->bones, posed, FIGURE_HIPS ).y - rest.y - 2.0f ) < 0.0001f, "a value past its most stops there" );
	report.expect ( workshop::journal_undo ( made.bench.doc ), "it is undone" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_pose ( made, posed );
	report.expect ( stock::abs ( limbs_place ( model->bones, posed, FIGURE_HIPS ).y - rest.y - 0.5f ) < 0.0001f, "and the character follows" );
	figures_act ( made, stock::writer ( ).add ( "component_remove id=@" ).natural ( made.hero ).add ( " type=rig_3d" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_pose ( made, posed );
	report.expect ( animation::skeletons_pose_hash ( posed ) == animation::skeletons_pose_hash ( model->rest ), "taking the rig away puts the character back at rest" );
	figures_bench_close ( made );

}

void tests::rig_controls_are_keyed_and_files_read_again ( check& report ) {

	figures_bench made;
	workshop::animation_state view;
	workshop::dock_layout layout;
	lathe::rig_3d rig;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	made.at.animation = &view;
	made.at.layout = &layout;

	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );

	figures_act ( made, stock::writer ( ).add ( "character_create" ).add ( hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "rig_create_3d path=hero.rig" ).add ( hero ).get ( ) );
	figures_act ( made, "rig_control_add path=hero.rig name=crouch" );

	workshop::action_result clip = figures_act ( made, stock::writer ( ).add ( "animation_clip_create" ).add ( hero ).add ( " name=Duck length=1" ).get ( ) );

	report.expect ( clip.fine, clip.message.get ( ) );
	figures_act ( made, stock::writer ( ).add ( "animation_edit id=" ).add ( clip.value ).get ( ) );
	figures_act ( made, "animation_record" );
	figures_act ( made, stock::writer ( ).add ( "rig_set" ).add ( hero ).add ( " name=crouch value=0" ).get ( ) );
	figures_act ( made, "animation_time time=1" );

	workshop::action_result set = figures_act ( made, stock::writer ( ).add ( "rig_set" ).add ( hero ).add ( " name=crouch value=1" ).get ( ) );

	report.expect ( set.fine && set.message == "keyed crouch", set.message.get ( ) );
	figures_act ( made, "animation_time time=0.5" );

	const world::world& in = *made.bench.doc.in;
	bool read = world::cells_read ( in, world::scenes_find ( in, made.hero ), in.types.rig_3d, rig );

	report.expect ( read && stock::abs ( rig.get ( "crouch" ) - 0.5f ) < 1.0e-5f, "a control recorded at two times is half way between them" );

	const char* edited = "{ \"controls\": [ { \"name\": \"kneel\" }, { \"name\": \"tilt\" } ], \"nodes\": [ ] }";
	const char* broken = "{ \"controls\": [ { \"name\": \"kneel\" }, { \"name\": \"kneel\" } ], \"nodes\": [ ] }";
	stock::text full = stock::path_join ( made.root, "hero.rig" );

	os::file_replace ( full, edited, stock::text ( edited ).size ( ) );
	animation::shelf_refresh ( "hero.rig" );
	report.expect ( wiring_kept ( ) && wiring_kept ( )->controls.count ( ) == 2, "a rig changed by hand is read again" );
	os::file_replace ( full, broken, stock::text ( broken ).size ( ) );
	animation::shelf_refresh ( "hero.rig" );
	report.expect ( !wiring_kept ( ) && !animation::shelf_wiring_find ( nullptr, "hero.rig" )->problem.empty ( ), "one that no longer reads says why" );
	figures_bench_close ( made );

}

void tests::wiring_drag ( workshop::shell& shell, const float* from, const float* to ) {

	machining_pointer ( shell, from [ 0 ], from [ 1 ], false, false );
	machining_pointer ( shell, from [ 0 ], from [ 1 ], true, false );
	machining_pointer ( shell, to [ 0 ], to [ 1 ], true, false );
	machining_pointer ( shell, to [ 0 ], to [ 1 ], false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

}

void tests::rig_view_connects_and_moves_nodes ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > plain_bytes;
	fonts::face font;
	fonts::face plain;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "rig_create_3d path=hero.rig id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "rig_control_add path=hero.rig name=crouch" );
	figures_act ( made, "rig_node_add path=hero.rig kind=joint name=hand joint=Hand.L" );
	figures_act ( made, "rig_node_add path=hero.rig kind=face name=head joint=Head" );
	figures_act ( made, "rig_node_add path=hero.rig kind=remap name=ease" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	workshop::shell_act ( shell, "rig_edit path=hero.rig node=ease" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* view = nullptr;

	for ( const gui::node& one : shell.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_wiring_draw )
			view = &one;

	if ( !report.expect ( view && wiring_kept ( ), "the Rig view shows the rig" ) ) {

		figures_bench_close ( made );

		return;

	}

	const float x = view->x;
	const float y = view->y;
	float from [ 2 ] = { };
	float to [ 2 ] = { };

	workshop::views_wiring_pin ( shell, *wiring_kept ( ), { animation::wiring_from::CONTROL, 0, -1, true }, x, y, from );
	workshop::views_wiring_pin ( shell, *wiring_kept ( ), { animation::wiring_from::NODE, 2, 0, false }, x, y, to );
	wiring_drag ( shell, from, to );
	report.expect ( wiring_kept ( )->nodes [ 2 ].inputs [ 0 ].from == animation::wiring_from::CONTROL, "dragging from a control to an input connects them" );
	workshop::views_wiring_pin ( shell, *wiring_kept ( ), { animation::wiring_from::NODE, 0, -1, true }, x, y, from );
	workshop::views_wiring_pin ( shell, *wiring_kept ( ), { animation::wiring_from::NODE, 1, 0, false }, x, y, to );
	wiring_drag ( shell, from, to );
	report.expect ( wiring_kept ( )->nodes [ 1 ].inputs [ 0 ].part == animation::wiring_part::TURN, "a joint connected to an input that takes a turn gives its turn" );

	float box [ 4 ] = { };

	workshop::views_wiring_box ( shell, *wiring_kept ( ), animation::wiring_from::NODE, 1, x, y, box );
	from [ 0 ] = box [ 0 ] + box [ 2 ] * 0.5f;
	from [ 1 ] = box [ 1 ] + RIG_BOX_TITLE * 0.5f;
	to [ 0 ] = from [ 0 ] + 50.0f;
	to [ 1 ] = from [ 1 ] + 80.0f;

	float across = wiring_kept ( )->nodes [ 1 ].place [ 0 ];

	wiring_drag ( shell, from, to );
	report.expect ( wiring_kept ( )->nodes [ 1 ].place [ 0 ] == across + 50.0f && shell.wiring.node == 1, "dragging a box moves it and picks it" );
	report.expect ( shell_node ( shell, gui::node_kind::FIELD, "hand.turn" ) && shell_node ( shell, gui::node_kind::BUTTON, "Remove" ), "the side shows what each of its inputs takes" );
	workshop::shell_act ( shell, "rig_edit path=hero.rig node=ease" );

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

	figures_bench_close ( made );

}

void tests::wiring_tests ( suite& into ) {

	into.add ( "rig_graphs_read_write_and_refuse", rig_graphs_read_write_and_refuse );
	into.add ( "rig_graphs_work_out_values_in_order", rig_graphs_work_out_values_in_order );
	into.add ( "rig_graphs_pose_joints_from_their_controls", rig_graphs_pose_joints_from_their_controls );
	into.add ( "rig_graphs_put_what_is_read_first", rig_graphs_put_what_is_read_first );
	into.add ( "rigs_pose_characters_on_the_tick_and_rewind", rigs_pose_characters_on_the_tick_and_rewind );
	into.add ( "rig_actions_edit_the_file_and_undo", rig_actions_edit_the_file_and_undo );
	into.add ( "rig_controls_pose_a_stopped_character", rig_controls_pose_a_stopped_character );
	into.add ( "rig_controls_are_keyed_and_files_read_again", rig_controls_are_keyed_and_files_read_again );
	into.add ( "rig_view_connects_and_moves_nodes", rig_view_connects_and_moves_nodes );

}