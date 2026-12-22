#include "tests/fits_tests/fits_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/retarget_tests/retarget_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/stances_tests/stances_tests.h"
#include "animation/skeletal/limbs/limbs.h"
#include "animation/skeletal/sampling/sampling.h"
#include "fonts/builtin/pixel/pixel.h"
#include "workshop/journal/journal.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::fits_alike ( check& report, fits_pair& into ) {

	stock::text why;

	if ( !limbs_humanoid ( report, into.made, into.from ) || !report.expect ( animation::skeletons_make ( into.made, into.to, why ), why.get ( ) ) )
		return false;

	animation::anatomy_make ( into.from, into.from_body );
	animation::anatomy_make ( into.to, into.to_body );

	if ( !report.expect ( animation::retargeting_plan ( into.from, into.from_body, into.to, into.to_body, into.plan, why ), why.get ( ) ) )
		return false;

	animation::touching_shape ( into.made, into.from, into.from_body, into.plan.facing, into.plan.from_shape );
	animation::touching_shape ( into.made, into.to, into.to_body, stock::quaternion ( ), into.plan.to_shape );

	return true;

}

void tests::fits_put_palm ( const fits_pair& in, int32_t side, stock::vector3 at, animation::pose& posed ) {

	const animation::touch_side own = { .bones = &in.from, .body = &in.from_body, .shape = &in.plan.from_shape, .rest = &in.plan.from.rest };
	stock::list < stock::transform > places;

	animation::skeletons_places ( in.from, posed, places );
	animation::touching_reach ( own, side, at - animation::touching_palm ( own, places, side ), posed );

}

stock::vector3 tests::fits_palm ( const fits_pair& in, const animation::pose& posed, int32_t side ) {

	const animation::touch_side own = { .bones = &in.to, .body = &in.to_body, .shape = &in.plan.to_shape, .rest = &in.plan.to.rest };
	stock::list < stock::transform > places;

	animation::skeletons_places ( in.to, posed, places );

	return animation::touching_palm ( own, places, side );

}

float tests::fits_feet_apart ( const fits_pair& in, const animation::pose& posed ) {

	return ( limbs_place ( in.to, posed, in.to_body.parts [ animation::anatomy_part ( 0, ANATOMY_FOOT ) ] ) - limbs_place ( in.to, posed, in.to_body.parts [ animation::anatomy_part ( 1, ANATOMY_FOOT ) ] ) ).x;

}

void tests::hands_touch_a_thicker_body_where_they_touched ( check& report ) {

	fits_pair pair;

	if ( !fits_alike ( report, pair ) )
		return;

	animation::touch_box& trunk = pair.plan.to_shape.boxes [ TOUCHING_TRUNK ];
	animation::pose given;
	animation::pose posed;

	if ( !report.expect ( trunk.points > 0 && pair.plan.to_shape.boxes [ TOUCHING_HEAD ].points > 0 && pair.plan.to_shape.boxes [ TOUCHING_THIGHS + 1 ].points > 0, "the skin gives the trunk, the head and the thighs a size" ) )
		return;

	stock::vector3 chest = pair.plan.to.rest [ trunk.lead ].position + stock::vector3 { trunk.high.x * 0.5f, ( trunk.low.y + trunk.high.y ) * 0.5f, trunk.high.z };

	animation::skeletons_rest ( pair.from, given );
	fits_put_palm ( pair, 0, chest, given );
	animation::retargeting_pose ( pair.plan, given, posed );

	float alike = stock::length ( fits_palm ( pair, posed, 0 ) - chest );

	report.expect ( alike < 0.002f, stock::writer ( ).add ( "a palm on the chest is on the chest of the same body: off by " ).fixed ( alike, 5 ).get ( ) );
	trunk.high.z += 0.1f;
	animation::retargeting_pose ( pair.plan, given, posed );

	float thicker = stock::length ( fits_palm ( pair, posed, 0 ) - chest - stock::vector3 { 0.0f, 0.0f, 0.1f } );

	report.expect ( thicker < 0.002f, stock::writer ( ).add ( "on a chest 0.1 thicker it rests 0.1 farther out: off by " ).fixed ( thicker, 5 ).get ( ) );
	pair.plan.fit.touch = 0.0f;
	animation::retargeting_pose ( pair.plan, given, posed );
	report.expect ( stock::length ( fits_palm ( pair, posed, 0 ) - chest ) < 0.002f, "and with touch at 0 it is left inside" );
	pair.plan.fit.touch = 1.0f;
	animation::skeletons_rest ( pair.from, given );
	animation::retargeting_pose ( pair.plan, given, posed );
	report.expect ( stock::length ( fits_palm ( pair, posed, 0 ) - fits_palm ( pair, given, 0 ) ) < 0.0001f, "a hand far from the body is not moved" );

}

void tests::hands_held_together_stay_together ( check& report ) {

	fits_pair pair;
	stock::text why;

	if ( !fits_alike ( report, pair ) || !report.expect ( retarget_other_body ( RETARGET_TEST_SIZE, pair.to, why ), why.get ( ) ) )
		return;

	animation::touch_shape own = pair.plan.from_shape;
	animation::pose given;
	animation::pose posed;

	animation::anatomy_make ( pair.to, pair.to_body );

	if ( !report.expect ( animation::retargeting_plan ( pair.from, pair.from_body, pair.to, pair.to_body, pair.plan, why ), why.get ( ) ) )
		return;

	pair.plan.from_shape = own;
	animation::touching_shape ( models::model ( ), pair.to, pair.to_body, stock::quaternion ( ), pair.plan.to_shape );
	pair.plan.size *= 1.2f;
	animation::skeletons_rest ( pair.from, given );
	fits_put_palm ( pair, 0, { 0.02f, 1.3f, 0.35f }, given );
	fits_put_palm ( pair, 1, { -0.02f, 1.3f, 0.35f }, given );
	animation::retargeting_pose ( pair.plan, given, posed );

	float gap = stock::length ( fits_palm ( pair, posed, 0 ) - fits_palm ( pair, posed, 1 ) );

	report.expect ( stock::abs ( gap - 0.04f * pair.plan.size ) < 0.003f, stock::writer ( ).add ( "palms 0.04 apart are " ).fixed ( gap, 4 ).add ( " apart on a body with longer arms, where its size asks for " ).fixed ( 0.04f * pair.plan.size, 4 ).get ( ) );

}

void tests::fits_change_the_whole_body_and_its_parts ( check& report ) {

	fits_pair pair;
	animation::body_fit fit;
	animation::pose given;
	animation::pose plain;
	animation::pose posed;

	if ( !fits_alike ( report, pair ) )
		return;

	int32_t hips = pair.to_body.parts [ ANATOMY_HIPS ];
	int32_t foot = pair.to_body.parts [ animation::anatomy_part ( 0, ANATOMY_FOOT ) ];

	animation::skeletons_rest ( pair.from, given );
	animation::sampling_clip ( pair.from, pair.made.clips [ 1 ], 0.3f, given );
	animation::retargeting_pose ( pair.plan, given, plain );
	fit.rise = -0.1f;
	fit.apart = 0.2f;
	animation::retargeting_fit ( fit, pair.plan );
	animation::retargeting_pose ( pair.plan, given, posed );

	stock::vector3 sunk = limbs_place ( pair.to, posed, hips ) - limbs_place ( pair.to, plain, hips );
	stock::vector3 stepped = limbs_place ( pair.to, posed, foot ) - limbs_place ( pair.to, plain, foot );

	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.1f, 0.0f } ) < 0.0001f && stock::abs ( stepped.y ) < 0.002f, "hips 0.1 lower bend the knees and leave the feet at their height" );

	float wider = fits_feet_apart ( pair, posed ) - fits_feet_apart ( pair, plain );

	report.expect ( stock::abs ( wider - 0.2f ) < 0.01f, stock::writer ( ).add ( "feet asked to be 0.2 farther apart are " ).fixed ( wider, 4 ).get ( ) );

	fit = animation::body_fit ( );
	fit.parts.push ( { .part = animation::anatomy_part ( 0, ANATOMY_ARM ), .weight = 1.0f, .turn = { 0.0f, 0.0f, -30.0f } } );
	fit.parts.push ( { .part = ANATOMY_NECK, .weight = 0.0f } );
	animation::skeletons_rest ( pair.from, given );
	given.locals [ pair.from_body.parts [ ANATOMY_NECK ] ].rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 0.5f );
	animation::retargeting_fit ( fit, pair.plan );
	animation::retargeting_pose ( pair.plan, given, posed );

	int32_t arm = pair.to_body.parts [ animation::anatomy_part ( 0, ANATOMY_ARM ) ];
	int32_t hand = pair.to_body.parts [ animation::anatomy_part ( 0, ANATOMY_HAND ) ];
	stock::vector3 along = limbs_place ( pair.to, posed, hand ) - limbs_place ( pair.to, posed, arm );
	float lowered = stock::angle_between ( along, { 1.0f, 0.0f, 0.0f } ) * 180.0f / stock::pi_float;

	report.expect ( stock::abs ( lowered - 30.0f ) < 0.05f && along.y < 0.0f, stock::writer ( ).add ( "an arm turned 30 degrees down takes its forearm and hand along: " ).fixed ( lowered, 3 ).get ( ) );
	report.expect ( stock::angle_between ( posed.locals [ pair.to_body.parts [ ANATOMY_NECK ] ].rotation, stock::quaternion ( ) ) < 0.001f, "and a neck that follows by nothing stays as it rests" );

}

void tests::fits_are_kept_in_body_files ( check& report ) {

	fits_pair pair;
	animation::anatomy again;
	animation::body_fit fit;
	stock::text written;
	stock::text why;

	if ( !fits_alike ( report, pair ) )
		return;

	fit.path = stock::text ( "art/walks.glb" );
	fit.travel = 1.25f;
	fit.touch = 0.5f;
	fit.parts.push ( { .part = ANATOMY_HEAD, .weight = 0.75f, .turn = { 5.0f, 0.0f, -10.0f } } );
	pair.to_body.fits.push ( fit );
	animation::anatomy_write ( pair.to_body, pair.to, written );
	report.expect ( written.find ( "\"rise\"" ) < 0, "what is not changed is not written" );
	animation::anatomy_make ( pair.to, again );

	bool read = animation::anatomy_read ( written.get ( ), written.size ( ), pair.to, again, why );

	report.expect ( read && again.fits.count ( ) == 1 && again.fits [ 0 ].path == fit.path && again.fits [ 0 ].travel == 1.25f && again.fits [ 0 ].rise == 0.0f && again.fits [ 0 ].touch == 0.5f && again.fits [ 0 ].parts.count ( ) == 1 && again.fits [ 0 ].parts [ 0 ].part == ANATOMY_HEAD && again.fits [ 0 ].parts [ 0 ].weight == 0.75f && again.fits [ 0 ].parts [ 0 ].turn == fit.parts [ 0 ].turn, read ? "a fit comes back from the body file as it was" : why.get ( ) );

	const char* wrong [ 4 ] = {
		"{ \"fits\": [ { \"travel\": 2 } ] }",
		"{ \"fits\": [ { \"of\": \"a.glb\", \"touch\": 2 } ] }",
		"{ \"fits\": [ { \"of\": \"a.glb\", \"parts\": [ { \"part\": \"tail\" } ] } ] }",
		"{ \"fits\": [ { \"of\": \"a.glb\" }, { \"of\": \"a.glb\" } ] }"
	};

	for ( const char* one : wrong )
		report.expect ( !animation::anatomy_read ( one, stock::text ( one ).size ( ), pair.to, again, why ) && !why.empty ( ), stock::writer ( ).add ( "refused: " ).add ( why ).get ( ) );

}

void tests::fits_are_edited_and_undone ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	auto fit = [ & ] ( ) -> const animation::body_fit* {

		const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

		return model && !model->body.fits.empty ( ) ? &model->body.fits [ 0 ] : nullptr;

	};

	auto act = [ & ] ( const char* action, const char* rest ) { return figures_act ( made, borrowing_line ( made, action, rest ).get ( ) ).fine; };

	borrowing_donor ( made );
	report.expect ( !act ( "body_fit_set", "path=donor.glb rise=0.1" ), "a model that is not borrowed from has no fit" );
	report.expect ( act ( "body_borrow", "path=donor.glb" ) && act ( "body_fit_set", "path=donor.glb rise=-0.1" ) && act ( "body_fit_set", "path=donor.glb travel=1.5" ), "the hips are lowered and the travel lengthened" );
	report.expect ( fit ( ) && fit ( )->rise == -0.1f && fit ( )->travel == 1.5f, "each keeps what the other set" );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	int32_t trot = model ? animation::shelf_clip_find ( *model, "Trot" ) : -1;
	int32_t walk = model ? animation::shelf_clip_find ( *model, "Walk" ) : -1;

	if ( report.expect ( trot >= 0 && walk >= 0, "the borrowed clip is there" ) ) {

		animation::pose own;
		animation::pose fitted;

		animation::skeletons_rest ( model->bones, own );
		animation::skeletons_rest ( model->bones, fitted );
		animation::sampling_clip ( model->bones, model->clips [ walk ], 0.5f, own );
		animation::sampling_clip ( model->bones, model->clips [ trot ], 0.5f, fitted );

		float lower = ( limbs_place ( model->bones, fitted, FIGURE_HIPS ) - limbs_place ( model->bones, own, FIGURE_HIPS ) ).y;

		report.expect ( stock::abs ( lower + 0.1f ) < 0.001f, stock::writer ( ).add ( "and the clip is fitted anew with the hips " ).fixed ( lower, 4 ).add ( " higher" ).get ( ) );

	}

	report.expect ( act ( "body_fit_part_set", "part=\"left arm\" path=donor.glb z=-20" ) && fit ( ) && fit ( )->parts.count ( ) == 1, "a part is turned" );
	report.expect ( act ( "body_fit_part_set", "part=\"left arm\" path=donor.glb z=0" ) && fit ( ) && fit ( )->parts.empty ( ), "and forgotten once nothing about it is changed" );
	report.expect ( !act ( "body_fit_set", "path=donor.glb touch=3" ) && !act ( "body_fit_set", "path=donor.glb" ) && !act ( "body_fit_part_set", "part=tail path=donor.glb z=1" ), "values out of range, no values and parts no body has are refused" );
	report.expect ( act ( "body_fit_reset", "path=donor.glb" ) && !fit ( ) && !act ( "body_fit_reset", "path=donor.glb" ), "the fit is reset once" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && fit ( ) && fit ( )->travel == 1.5f, "and one undo brings it back" );
	report.expect ( act ( "body_borrow_stop", "path=donor.glb" ) && !fit ( ), "it goes with the clips it was for" );
	figures_bench_close ( made );

}

void tests::fit_view_changes_and_resets ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	borrowing_donor ( made );
	fonts::pixel_font_open ( bytes, font );
	figures_act ( made, borrowing_line ( made, "character_create", "" ).get ( ) );
	figures_act ( made, borrowing_line ( made, "body_borrow", "path=donor.glb" ).get ( ) );
	figures_act ( made, borrowing_line ( made, "body_fit_set", "path=donor.glb apart=0.25" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	workshop::shell_act ( shell, "body_edit" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	stances_press ( shell, "Fit" );
	report.expect ( shell.animation.fit == "donor.glb" && shell_node ( shell, gui::node_kind::TEXT, "Feet apart" ) && shell_node ( shell, gui::node_kind::FIELD, "0.25" ) && shell_node ( shell, gui::node_kind::TEXT, "Turn z" ), "Fit beside the borrowed model shows how its clips are fitted, whole and by part" );

	stock::writer cut;
	int32_t notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, cut );

	report.expect ( notes == 0, notes == 0 ? "at 1920 by 1080 nothing it shows is cut off, even in the widest font" : cut.get ( ) );
	stances_press ( shell, "Reset fit" );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	report.expect ( model && model->body.fits.empty ( ), "Reset fit drops the changes" );
	stances_press ( shell, "Fit" );
	report.expect ( shell.animation.fit.empty ( ) && !shell_node ( shell, gui::node_kind::TEXT, "Feet apart" ), "and Fit again goes back to the joints" );
	figures_bench_close ( made );

}

void tests::fits_tests ( suite& into ) {

	into.add ( "hands_touch_a_thicker_body_where_they_touched", hands_touch_a_thicker_body_where_they_touched );
	into.add ( "hands_held_together_stay_together", hands_held_together_stay_together );
	into.add ( "fits_change_the_whole_body_and_its_parts", fits_change_the_whole_body_and_its_parts );
	into.add ( "fits_are_kept_in_body_files", fits_are_kept_in_body_files );
	into.add ( "fits_are_edited_and_undone", fits_are_edited_and_undone );
	into.add ( "fit_view_changes_and_resets", fit_view_changes_and_resets );

}