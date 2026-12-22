#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::borrowing_donor ( const figures_bench& made ) {

	stock::list < uint8_t > file;

	figure_humanoid ( file );

	for ( int32_t i = 0; i + 6 < file.count ( ); i++ )
		if ( stock::bytes_equal ( file.data ( ) + i, "\"Walk\"", 6 ) )
			stock::bytes_copy ( file.data ( ) + i, "\"Trot\"", 6 );

	os::file_replace ( stock::path_join ( made.root, "donor.glb" ), file.data ( ), file.count ( ) );

}

stock::text tests::borrowing_line ( const figures_bench& made, const char* action, const char* rest ) {

	return stock::writer ( ).add ( action ).add ( " id=@" ).natural ( made.hero ).add ( " " ).add ( rest ).take ( );

}

bool tests::borrowing_file_there ( const figures_bench& made ) {

	stock::list < uint8_t > bytes;

	return os::file_load ( stock::path_join ( made.root, "hero.body" ), bytes ) == os::file_error::NONE;

}

void tests::borrowed_clips_play_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	borrowing_donor ( made );

	workshop::action_result borrowed = figures_act ( made, borrowing_line ( made, "body_borrow", "path=donor.glb" ).get ( ) );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( borrowed.fine && borrowed.message == "borrowed 8 clips of donor.glb", borrowed.message.get ( ) );

	int32_t trot = model ? animation::shelf_clip_find ( *model, "Trot" ) : -1;

	if ( report.expect ( trot == 8 && model->clips.count ( ) == 9 && model->body_problem.empty ( ), "the one clip the hero lacks joins its eight; those it has under the same name stay its own" ) ) {

		const int32_t walk = animation::shelf_clip_find ( *model, "Walk" );
		const float times [ 4 ] = { 0.0f, 0.25f, 0.6f, 0.9f };
		float gap = 0.0f;

		for ( float time : times ) {

			animation::pose own;
			animation::pose fitted;

			animation::skeletons_rest ( model->bones, own );
			animation::skeletons_rest ( model->bones, fitted );
			animation::sampling_clip ( model->bones, model->clips [ walk ], time, own );
			animation::sampling_clip ( model->bones, model->clips [ trot ], time, fitted );
			gap = stock::max ( gap, figures_pose_gap ( own, fitted ) );

		}

		report.expect ( gap < 0.001f, stock::writer ( ).add ( "between two bodies alike the borrowed walk is the walk itself: off by at most " ).fixed ( gap, 6 ).get ( ) );

	}

	report.expect ( !figures_act ( made, borrowing_line ( made, "body_borrow", "path=donor.glb" ).get ( ) ).fine && !figures_act ( made, borrowing_line ( made, "body_borrow", "path=hero.glb" ).get ( ) ).fine, "a model is borrowed from once and never from itself" );

	workshop::action_result absent = figures_act ( made, borrowing_line ( made, "body_borrow", "path=nobody.glb" ).get ( ) );

	report.expect ( !absent.fine && absent.message.starts ( "cannot borrow clips from nobody.glb: " ), absent.message.get ( ) );
	report.expect ( figures_act ( made, "edit_undo" ).fine && !borrowing_file_there ( made ), "undoing the first borrowing takes the body file away again" );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && model->clips.count ( ) == 8, "and the clips with it" );
	report.expect ( figures_act ( made, "edit_redo" ).fine && borrowing_file_there ( made ) && figures_act ( made, borrowing_line ( made, "body_borrow_stop", "path=donor.glb" ).get ( ) ).fine, "it can be done again and then stopped" );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && model->clips.count ( ) == 8 && model->body.borrowed.empty ( ), "which leaves the hero its own eight clips" );
	figures_bench_close ( made );

}

void tests::body_parts_set_by_hand_are_kept_and_undone ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	workshop::action_result set = figures_act ( made, borrowing_line ( made, "body_part_set", "part=head joint=Spine" ).get ( ) );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( set.fine && set.message == "the head is Spine", set.message.get ( ) );
	report.expect ( model && model->body.parts [ ANATOMY_HEAD ] == FIGURE_SPINE, "the model on the shelf has the head where it was put" );

	workshop::action_result read = figures_act ( made, borrowing_line ( made, "body_read", "" ).get ( ) );

	report.expect ( read.fine && read.value.find ( "\"left hand\"" ) >= 0 && read.value.find ( "\"borrow\"" ) >= 0, "the body is read as JSON with its parts and what it borrows" );
	report.expect ( !figures_act ( made, borrowing_line ( made, "body_part_set", "part=tail joint=Spine" ).get ( ) ).fine && !figures_act ( made, borrowing_line ( made, "body_part_set", "part=head joint=Horn" ).get ( ) ).fine, "a part no body has and a joint the model lacks are refused" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && !borrowing_file_there ( made ), "undone, there is no body file" );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && model->body.parts [ ANATOMY_HEAD ] == FIGURE_HEAD, "and the head is the joint named Head again" );
	figures_bench_close ( made );

}

void tests::bodies_edited_outside_are_read_again ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	borrowing_donor ( made );

	stock::text path = stock::path_join ( made.root, "hero.body" );
	const stock::text borrowing ( "{ \"borrow\": [ \"donor.glb\" ] }" );
	const stock::text broken ( "{ \"borrow\": " );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( model && model->clips.count ( ) == 8, "the hero starts with its own eight clips" );
	os::file_replace ( path, borrowing.get ( ), borrowing.size ( ) );
	report.expect ( animation::shelf_refresh ( path.get ( ) ), "a body file written beside the model is noticed" );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && model->clips.count ( ) == 9, "and the clips it names are borrowed" );
	report.expect ( !animation::shelf_refresh ( path.get ( ) ), "the same file again changes nothing" );

	const stock::text handless ( "{ \"parts\": { \"left hand\": \"\" } }" );
	stock::text donor = stock::path_join ( made.root, "donor.body" );

	os::file_replace ( donor, handless.get ( ), handless.size ( ) );
	report.expect ( animation::shelf_refresh ( donor.get ( ) ), "so is a body file beside the model borrowed from" );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && model->clips.count ( ) == 8 && model->body_problem == "cannot borrow clips from donor.glb: the model the clips come from has no joint marked as the left hand", model ? model->body_problem.get ( ) : "the hero is gone" );
	os::file_remove ( donor );
	animation::shelf_forget ( "donor.glb" );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && model->clips.count ( ) == 9, "told the model borrowed from has changed, the shelf fits its clips again" );
	os::file_replace ( path, broken.get ( ), broken.size ( ) );
	animation::shelf_refresh ( path.get ( ) );
	model = animation::shelf_model_find ( "hero.glb" );
	report.expect ( model && !model->failed && model->clips.count ( ) == 8 && !model->body_problem.empty ( ), "a broken body file leaves the model its own clips and says what is wrong" );
	figures_bench_close ( made );

}

void tests::borrowing_tests ( suite& into ) {

	into.add ( "borrowed_clips_play_and_undo", borrowed_clips_play_and_undo );
	into.add ( "body_parts_set_by_hand_are_kept_and_undone", body_parts_set_by_hand_are_kept_and_undone );
	into.add ( "bodies_edited_outside_are_read_again", bodies_edited_outside_are_read_again );

}