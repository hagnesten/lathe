#include "tests/motioning_tests/motioning_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/keyframes/keyframes.h"
#include "os/files/files/files.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::motioning_open ( check& report, figures_bench& made, workshop::animation_state& view ) {

	if ( !figures_bench_open ( report, made ) )
		return false;

	made.at.animation = &view;

	return report.expect ( figures_act ( made, borrowing_line ( made, "character_create", "clip=Walk" ).get ( ) ).fine && figures_act ( made, borrowing_line ( made, "animation_preview_3d", "clip=Walk time=0.5" ).get ( ) ).fine, "the hero is posed half way through its walk" );

}

int32_t tests::motioning_keys ( const char* clip, const char* joint, int32_t channel ) {

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	int32_t found = model ? animation::shelf_clip_find ( *model, clip ) : -1;
	const models::model_channel* one = found >= 0 ? animation::motions_channel_of ( model->clips [ found ], animation::skeletons_find ( model->bones, joint ), channel ) : nullptr;

	return one ? one->times.count ( ) : 0;

}

bool tests::motioning_file_there ( const figures_bench& made ) {

	stock::list < uint8_t > bytes;

	return os::file_load ( stock::path_join ( made.root, "hero.motions" ), bytes ) == os::file_error::NONE;

}

void tests::joint_keys_are_set_moved_and_undone ( check& report ) {

	figures_bench made;
	workshop::animation_state view;
	animation::pose before;
	animation::pose after;

	if ( !motioning_open ( report, made, view ) ) {

		figures_bench_close ( made );

		return;

	}

	int32_t keys = motioning_keys ( "Walk", "Thigh L", MODEL_TURN );

	figures_pose ( made, before );

	workshop::action_result set = figures_act ( made, borrowing_line ( made, "motion_key_set", "joint=Head channel=turn time=0.5 value=\"0 40 0\"" ).get ( ) );

	report.expect ( set.fine && set.message == "keyed Head at 0.50 s", set.message.get ( ) );

	if ( report.expect ( figures_pose ( made, after ), "the hero has a pose" ) ) {

		stock::quaternion turned = after.locals [ FIGURE_HEAD ].rotation;
		float gap = 0.0f;

		for ( int32_t j = 0; j < after.locals.count ( ); j++ )
			if ( j != FIGURE_HEAD )
				gap = stock::max ( gap, stock::angle_between ( before.locals [ j ].rotation, after.locals [ j ].rotation ) );

		report.expect ( stock::abs ( stock::angle_between ( turned, stock::from_euler ( stock::radians ( 40.0f ), 0.0f, 0.0f ) ) ) < 0.002f, "and shows the head turned by 40 degrees at once" );
		report.expect ( gap < 0.002f, "with every other joint where the walk has it" );

	}

	report.expect ( motioning_file_there ( made ) && keys > 2 && motioning_keys ( "Walk", "Thigh L", MODEL_TURN ) == keys, "the key is in the file beside the model and the other joints keep their keys" );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_key_set", "joint=Head channel=turn time=0.25" ).get ( ) ).fine && motioning_keys ( "Walk", "Head", MODEL_TURN ) >= 2, "a key without a value takes the pose the clip has then" );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_keys_move", "joint=Head channel=turn times=0.25 by=0.1" ).get ( ) ).fine, "it moves" );

	workshop::action_result gone = figures_act ( made, borrowing_line ( made, "motion_key_delete", "joint=Head channel=turn times=0.25" ).get ( ) );

	report.expect ( !gone.fine && gone.message == "there are no keys at those times", gone.message.get ( ) );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_key_delete", "joint=Head channel=turn times=0.35" ).get ( ) ).fine, "and is deleted where it went" );
	report.expect ( !figures_act ( made, borrowing_line ( made, "motion_key_set", "joint=Tail channel=turn time=0" ).get ( ) ).fine && !figures_act ( made, borrowing_line ( made, "motion_key_set", "joint=Head channel=turn time=9" ).get ( ) ).fine && !figures_act ( made, borrowing_line ( made, "motion_key_set", "joint=Head channel=turn time=0 value=\"1 2\"" ).get ( ) ).fine, "a joint the model lacks, a time past the clip's end and half a value are refused" );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_track_reset", "joint=Head" ).get ( ) ).fine && !motioning_file_there ( made ), "reset, the head has the model's own keys and no file is left" );

	for ( int32_t i = 0; i < 5; i++ )
		figures_act ( made, "edit_undo" );

	report.expect ( !motioning_file_there ( made ), "undone to the start there is no file either" );
	report.expect ( figures_act ( made, "edit_redo" ).fine && motioning_file_there ( made ), "and doing it again writes it" );
	figures_bench_close ( made );

}

void tests::joint_keys_copy_and_take_curves ( check& report ) {

	figures_bench made;
	workshop::animation_state view;

	if ( !motioning_open ( report, made, view ) ) {

		figures_bench_close ( made );

		return;

	}

	report.expect ( figures_act ( made, borrowing_line ( made, "motion_clip_create", "name=Nod length=2" ).get ( ) ).fine, "an empty clip of two seconds is made" );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_key_set", "clip=Nod joint=Head channel=turn time=0 value=\"0 0 0\"" ).get ( ) ).fine && figures_act ( made, borrowing_line ( made, "motion_key_set", "clip=Nod joint=Head channel=turn time=0.5 value=\"30 0 0\"" ).get ( ) ).fine, "and keyed twice" );

	workshop::action_result copied = figures_act ( made, borrowing_line ( made, "motion_keys_copy", "clip=Nod times=\"0 0.5\" to=1" ).get ( ) );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( copied.fine && copied.message == "copied 2 keys" && motioning_keys ( "Nod", "Head", MODEL_TURN ) == 4, copied.message.get ( ) );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_keys_copy", "clip=Nod joint=Head times=0.5 to=0.5 into_joint=Spine" ).get ( ) ).fine && motioning_keys ( "Nod", "Spine", MODEL_TURN ) == 2, "keys go to another joint, which starts from its rest" );

	workshop::action_result both = figures_act ( made, borrowing_line ( made, "motion_keys_move", "clip=Nod joint=\"Head,Spine\" times=0.5 by=0.1" ).get ( ) );

	report.expect ( both.fine && both.message == "moved 2 keys", both.message.get ( ) );
	report.expect ( figures_act ( made, "edit_undo" ).fine && !figures_act ( made, borrowing_line ( made, "motion_keys_move", "clip=Nod joint=\"Head,Tail\" times=0.5 by=0.1" ).get ( ) ).fine, "keys of several joints move in one step, unless one of them is not there" );

	workshop::action_result late =figures_act ( made, borrowing_line ( made, "motion_keys_copy", "clip=Nod joint=Head times=\"0 0.5\" to=1.8" ).get ( ) );

	report.expect ( !late.fine && late.message == "the last key would land at 2.30 s, past the end of Nod", late.message.get ( ) );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_curve_set", "clip=Nod joint=Head times=0 curve=bezier handles=\"0.5 0 0.5 1\"" ).get ( ) ).fine, "a key takes a bezier curve" );
	model = animation::shelf_model_find ( "hero.glb" );

	if ( report.expect ( model && model->motions.clips.count ( ) == 1 && model->motions.clips [ 0 ].tracks.count ( ) == 2, "both joints are in the file" ) )
		report.expect ( model->motions.clips [ 0 ].tracks [ 0 ].keys [ 0 ].curve == CLIPS_BEZIER && model->motions.clips [ 0 ].tracks [ 0 ].keys [ 0 ].handles [ 0 ] == 0.5f && model->motions.clips [ 0 ].tracks [ 0 ].keys [ 2 ].curve == CLIPS_LINEAR, "with the handles on that key alone" );

	report.expect ( !figures_act ( made, borrowing_line ( made, "motion_curve_set", "clip=Nod times=0 curve=bezier handles=\"0.5 0\"" ).get ( ) ).fine, "half the handles are refused" );
	figures_bench_close ( made );

}

void tests::joint_clips_are_made_and_dropped ( check& report ) {

	figures_bench made;
	workshop::animation_state view;

	if ( !motioning_open ( report, made, view ) ) {

		figures_bench_close ( made );

		return;

	}

	int32_t keys = motioning_keys ( "Walk", "Thigh L", MODEL_TURN );

	report.expect ( figures_act ( made, borrowing_line ( made, "motion_clip_create", "name=\"Walk Tired\" from=Walk" ).get ( ) ).fine && keys > 2 && motioning_keys ( "Walk Tired", "Thigh L", MODEL_TURN ) == keys, "a copy of the walk has its keys" );

	workshop::action_result thinned = figures_act ( made, borrowing_line ( made, "motion_keys_thin", "clip=\"Walk Tired\" joint=\"Thigh L\" channel=turn within=5" ).get ( ) );

	report.expect ( thinned.fine, thinned.message.get ( ) );
	report.expect ( motioning_keys ( "Walk Tired", "Thigh L", MODEL_TURN ) < keys && motioning_keys ( "Walk", "Thigh L", MODEL_TURN ) == keys, "thinned within a wide error it has fewer, and the walk as many as before" );
	report.expect ( !figures_act ( made, borrowing_line ( made, "motion_keys_thin", "clip=\"Walk Tired\" joint=\"Thigh L\" channel=turn within=5" ).get ( ) ).fine && figures_act ( made, "edit_undo" ).fine && motioning_keys ( "Walk Tired", "Thigh L", MODEL_TURN ) == keys, "again there is nothing to drop, and undo brings them back" );
	report.expect ( !figures_act ( made, borrowing_line ( made, "motion_clip_create", "name=Walk" ).get ( ) ).fine && !figures_act ( made, borrowing_line ( made, "motion_clip_create", "name=New from=Nothing" ).get ( ) ).fine, "a name taken and a clip that is not there are refused" );
	report.expect ( figures_act ( made, borrowing_line ( made, "animation_preview_3d", "clip=\"Walk Tired\" time=0.2" ).get ( ) ).fine && view.figure.clip == "Walk Tired", "the copy is shown" );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_clip_delete", "" ).get ( ) ).fine && view.figure.clip != "Walk Tired", "deleted, the view shows another" );

	workshop::action_result own = figures_act ( made, borrowing_line ( made, "motion_clip_delete", "clip=Walk" ).get ( ) );

	report.expect ( !own.fine && own.message == "Walk comes with the model and has no changes to drop", own.message.get ( ) );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_clip_length", "clip=Walk length=1.5" ).get ( ) ).fine && motioning_file_there ( made ), "the model's own clip is made longer" );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( model && model->clips [ animation::shelf_clip_find ( *model, "Walk" ) ].length == 1.5f, "and is that long" );
	report.expect ( figures_act ( made, borrowing_line ( made, "motion_clip_delete", "clip=Walk" ).get ( ) ).fine && !motioning_file_there ( made ), "dropping its changes leaves no file" );
	figures_bench_close ( made );

}

void tests::motion_files_edited_outside_are_read_again ( check& report ) {

	figures_bench made;
	workshop::animation_state view;

	if ( !motioning_open ( report, made, view ) ) {

		figures_bench_close ( made );

		return;

	}

	const stock::text fine ( "{ \"clips\": [ { \"name\": \"Added\", \"length\": 1, \"tracks\": [ { \"joint\": \"Head\", \"channel\": \"turn\", \"keys\": [ { \"time\": 0, \"value\": [ 0, 0, 0, 1 ] } ] } ] } ] }" );
	const stock::text broken ( "{ \"clips\": [ { \"name\": \"\" } ] }" );
	stock::text path = stock::path_join ( made.root, "hero.motions" );

	os::file_replace ( path, fine.get ( ), fine.size ( ) );
	report.expect ( animation::shelf_refresh ( path.get ( ) ) && motioning_keys ( "Added", "Head", MODEL_TURN ) == 1, "a clip file written beside the model is noticed and its clip is there" );
	report.expect ( !animation::shelf_refresh ( path.get ( ) ), "the same file again changes nothing" );
	os::file_replace ( path, broken.get ( ), broken.size ( ) );
	animation::shelf_refresh ( path.get ( ) );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( model && !model->failed && model->clips.count ( ) == 8 && !model->motions_problem.empty ( ), "a broken one leaves the model its own clips and says what is wrong" );

	workshop::action_result set = figures_act ( made, borrowing_line ( made, "motion_key_set", "clip=Walk joint=Head channel=turn time=0" ).get ( ) );

	report.expect ( !set.fine && model && set.message == model->motions_problem, "and is not written over by the next key" );
	figures_bench_close ( made );

}

void tests::motioning_tests ( suite& into ) {

	into.add ( "joint_keys_are_set_moved_and_undone", joint_keys_are_set_moved_and_undone );
	into.add ( "joint_keys_copy_and_take_curves", joint_keys_copy_and_take_curves );
	into.add ( "joint_clips_are_made_and_dropped", joint_clips_are_made_and_dropped );
	into.add ( "motion_files_edited_outside_are_read_again", motion_files_edited_outside_are_read_again );

}