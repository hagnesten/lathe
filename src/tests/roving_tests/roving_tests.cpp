#include "tests/roving_tests/roving_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/wiring_tests/wiring_tests.h"
#include "workshop/journal/journal.h"
#include "workshop/views/roving/roving.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "animation/skeletal/animators/animators.h"
#include "play/characters/characters.h"
#include "play/roving/roving.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::roving_test_file = "{ \"clips\": [ { \"clip\": \"Idle\" }, { \"clip\": \"Walk\" }, { \"clip\": \"Run\" }, { \"clip\": \"Strafe Left\" }, { \"clip\": \"Strafe Right\" }, { \"clip\": \"Back\" } ] }";

bool tests::roving_open ( check& report, const char* letters, animation::roving& made ) {

	stock::text why;
	bool fine = animation::roving_read ( letters, stock::length ( letters ), made, why );

	return report.expect ( fine, fine ? "the rove file is read" : why.get ( ) );

}

void tests::roving_refused ( check& report, const char* letters, const char* wanted ) {

	animation::roving made;
	stock::text why;
	bool fine = animation::roving_read ( letters, stock::length ( letters ), made, why );

	report.expect ( !fine && why == wanted, stock::writer ( ).add ( "refused with: " ).add ( wanted ).add ( ", got: " ).add ( why ).get ( ) );

}

void tests::rove_files_read_write_and_refuse ( check& report ) {

	animation::roving made;
	animation::roving again;
	stock::text first;
	stock::text second;

	if ( !roving_open ( report, "{ \"every\": 0.2, \"keep\": 0.5, \"travel\": 2, \"joints\": [ \"Foot L\" ], \"clips\": [ { \"clip\": \"Walk\" }, { \"clip\": \"Stop\", \"loop\": false, \"bias\": 0.25, \"going\": [ 0, 1.5 ] } ] }", made ) )
		return;

	animation::roving_write ( made, first );

	if ( !roving_open ( report, first.get ( ), again ) )
		return;

	animation::roving_write ( again, second );
	report.expect ( first == second && again.every == 0.2f && again.keep == 0.5f && again.travel == 2.0f && again.pose == 0.35f && again.joints.count ( ) == 1 && again.clips.count ( ) == 2, "a rove file reads back as it was written" );
	report.expect ( again.clips [ 0 ].loop && !again.clips [ 1 ].loop && again.clips [ 1 ].bias == 0.25f && again.clips [ 1 ].going [ 1 ] == 1.5f, "with what each clip was given" );
	roving_refused ( report, "[", "the rove file is not JSON" );
	roving_refused ( report, "{ \"clips\": [ { } ] }", "a clip of a rove file needs a name" );
	roving_refused ( report, "{ \"clips\": [ { \"clip\": \"Walk\" }, { \"clip\": \"Walk\" } ] }", "the rove file already lists the clip Walk" );
	roving_refused ( report, "{ \"clips\": [ { \"clip\": \"Walk\", \"bias\": -1 } ] }", "clip Walk needs a bias of at least 0" );
	roving_refused ( report, "{ \"clips\": [ { \"clip\": \"Walk\", \"going\": [ 1 ] } ] }", "going of clip Walk is two numbers, sideways and forward" );
	roving_refused ( report, "{ \"response\": 0 }", "every and fade are 0 to 10 seconds, and response is above 0 and at most 10" );
	roving_refused ( report, "{ \"keep\": 1 }", "keep is at least 0 and below 1, and travel and pose are 0 to 100" );

}

bool tests::roving_stage_open ( check& report, animator_stage& stage, const char* letters ) {

	world::store_handle path;
	lathe::rove_3d rove;

	if ( !animator_stage_open ( report, stage, nullptr, "Idle" ) )
		return false;

	os::file_replace ( stock::path_join ( stage.root, "hero.rove" ), reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ) );
	world::store_text_set ( stage.game.data, path, "hero.rove" );
	world::cells_hold ( rove.rove, path );
	world::cells_put ( stage.game, stage.hero, stage.game.types.rove_3d, rove );
	world::cells_edit < lathe::animator_3d > ( stage.game, stage.hero, stage.game.types.animator_3d )->root_motion = true;

	const animation::shelf_roving* kept = roving_kept ( stage );

	return report.expect ( kept && !kept->failed, kept && kept->failed ? kept->problem.get ( ) : "the rove file is built for the character's model" );

}

const animation::shelf_roving* tests::roving_kept ( const animator_stage& stage ) {

	return play::roving_of ( stage.game, stage.hero );

}

void tests::roving_wants ( animator_stage& stage, float x, float z ) {

	lathe::rove_3d* rove = world::cells_edit < lathe::rove_3d > ( stage.game, stage.hero, stage.game.types.rove_3d );

	rove->wanted.x = x;
	rove->wanted.y = 0.0f;
	rove->wanted.z = z;

}

stock::text tests::roving_playing ( animator_stage& stage ) {

	animation::animator_input input;

	play::characters_input_read ( stage.game, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ), input );

	return input.next.empty ( ) ? input.clip : input.next;

}

bool tests::roving_fading ( const animator_stage& stage ) {

	lathe::animator_3d animator;

	return world::cells_read ( stage.game, stage.hero, stage.game.types.animator_3d, animator ) && world::cells_text ( stage.game, animator.next ) [ 0 ];

}

void tests::rove_tables_measure_poses_and_travel ( check& report ) {

	animator_stage stage;

	if ( !roving_stage_open ( report, stage, roving_test_file ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::shelf_roving& kept = *roving_kept ( stage );
	const animation::rove_table& table = kept.table;
	int32_t walk = table.firsts [ 1 ];
	int32_t late = walk + 28;
	stock::vector3 going = animation::roving_led ( table, walk + 7, ROVING_AHEAD );
	stock::vector3 across = animation::roving_led ( table, table.firsts [ 3 ] + 4, ROVING_AHEAD );
	const float* row = table.values.data ( ) + late * table.width;
	float ahead = animation::roving_led ( table, late, ROVING_AHEAD - 1 ).z;
	animation::pose posed;

	report.expect ( table.width == ROVING_MOVES + 2 * ROVING_JOINT_PARTS && table.firsts.count ( ) == 7 && table.firsts [ 1 ] == 60 && table.firsts [ 2 ] - walk == 30, "each clip is measured 30 times a second, with both feet by default" );
	report.expect ( stock::abs ( going.z - FIGURE_WALK_SPEED ) < 0.01f && stock::abs ( going.x ) < 0.01f && stock::abs ( across.x + 1.0f ) < 0.01f, stock::writer ( ).add ( "the walk goes forward at its speed and the strafe to the side: " ).real ( going.z ).add ( ", " ).real ( across.x ).get ( ) );
	report.expect ( stock::abs ( ahead - FIGURE_WALK_SPEED * animation::roving_ahead [ ROVING_AHEAD - 1 ] ) < 0.01f, stock::writer ( ).add ( "near the end of the walk's cycle its path goes on into the next: " ).real ( ahead ).get ( ) );
	animation::animators_sample ( *stage.model, kept.made.clips [ 1 ].clip_at, table.frames [ late ].time, posed );
	animation::animators_root_take ( *stage.model, animation::animators_root ( *stage.model, nullptr ), posed );

	stock::vector3 foot = limbs_place ( stage.model->bones, posed, table.joints [ 0 ] );
	float height = row [ ROVING_PATH + 3 ] / table.scales [ ROVING_PATH + 3 ];

	report.expect ( stock::abs ( foot.y - height ) < 0.0001f, "and a foot is where the pose puts it" );
	report.expect ( animation::roving_frame ( kept.made, table, kept.made.clips [ 1 ].clip_at, table.frames [ late ].time + 0.01f ) == late, "a time in a clip is found again as its nearest frame" );
	animator_stage_close ( stage );

}

void tests::roving_finds_what_a_full_look_finds ( check& report ) {

	animator_stage stage;

	if ( !roving_stage_open ( report, stage, roving_test_file ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::shelf_roving& kept = *roving_kept ( stage );
	int32_t frames = kept.table.frames.count ( );
	int64_t compared = 0;
	int64_t asked = 0;
	int32_t wrong = 0;
	int64_t found = 0;

	for ( int32_t now = -1; now < frames; now += 7 ) {

		for ( int32_t w = 0; w < 9; w++ ) {

			animation::rove_ask ask;
			float question [ ROVING_WIDTH_MOST ] = { };
			int32_t best = -1;

			ask.now = now;
			ask.must = now % 2 == 0;
			ask.wanted = { static_cast < float > ( w % 3 - 1 ) * 1.1f, 0.0f, static_cast < float > ( w / 3 - 1 ) * 2.3f };

			animation::rove_pick picked = animation::roving_search ( kept.made, kept.table, ask );
			int32_t width = animation::roving_question ( kept.made, kept.table, ask, question );

			float least = animation::roving_limit ( kept.made, ask, picked.staying );

			for ( int32_t f = 0; f < frames; f++ ) {

				float cost = animation::roving_cost ( kept.made, kept.table, question, width, f );

				if ( ( now >= 0 && animation::roving_beside ( kept.made, kept.table, now, f ) ) || cost >= least )
					continue;

				best = f;
				least = cost;

			}

			found += best >= 0 ? 1 : 0;
			wrong += picked.frame == best && picked.cost == least ? 0 : 1;
			compared += picked.compared;
			asked += frames;

		}

	}

	report.expect ( found > 0 && found < asked / frames, "some searches find a better frame and some stay" );
	report.expect ( wrong == 0, stock::writer ( ).add ( "every search finds the frame a look at all of them finds, " ).number ( wrong ).add ( " did not" ).get ( ) );
	report.expect ( compared * 2 < asked, stock::writer ( ).add ( "and compares less than half of them: " ).number ( compared ).add ( " of " ).number ( asked ).get ( ) );
	animator_stage_close ( stage );

}

void tests::roving_goes_as_it_is_asked ( check& report ) {

	animator_stage stage;

	if ( !roving_stage_open ( report, stage, roving_test_file ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::skeleton& bones = stage.model->bones;
	const float asked [ 7 ] [ 2 ] = { { 0.0f, 0.0f }, { 0.0f, FIGURE_WALK_SPEED }, { 0.0f, FIGURE_RUN_SPEED }, { 0.0f, FIGURE_WALK_SPEED }, { -1.0f, 0.0f }, { 0.0f, -FIGURE_WALK_SPEED }, { 0.0f, 0.0f } };
	const int32_t feet [ 2 ] = { FIGURE_FOOT_L, FIGURE_FOOT_R };
	const char* clips [ 7 ] = { "Idle", "Walk", "Run", "Walk", "Strafe Left", "Back", "Idle" };
	animation::pose before;
	animation::pose posed;
	float jumped = 0.0f;
	int32_t fading = 0;

	animator_ticks ( stage, 1 );
	animator_pose ( stage, before );

	for ( int32_t a = 0; a < 7; a++ ) {

		roving_wants ( stage, asked [ a ] [ 0 ], asked [ a ] [ 1 ] );

		for ( int32_t t = 0; t < 90; t++ ) {

			animator_ticks ( stage, 1 );
			animator_pose ( stage, posed );

			for ( int32_t foot : feet )
				jumped = stock::max ( jumped, stock::length ( limbs_place ( bones, posed, foot ) - limbs_place ( bones, before, foot ) ) );

			before = posed;
			fading += t >= 45 && roving_fading ( stage ) ? 1 : 0;

		}

		stock::text playing = roving_playing ( stage );

		report.expect ( playing == clips [ a ], stock::writer ( ).add ( "asked for " ).real ( asked [ a ] [ 0 ] ).add ( " " ).real ( asked [ a ] [ 1 ] ).add ( " it plays " ).add ( playing ).get ( ) );

	}

	report.expect ( fading == 0, stock::writer ( ).add ( "and once it goes as it was asked it stays in its clip: " ).number ( fading ).add ( " ticks of fading" ).get ( ) );
	report.expect ( jumped < 0.15f, stock::writer ( ).add ( "no foot jumps from one tick to the next: at most " ).real ( jumped ).add ( " m" ).get ( ) );

	const float quarter [ 4 ] = { 0.0f, 0.70710678f, 0.0f, 0.70710678f };

	stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.rotation ), quarter, 16 );
	roving_wants ( stage, FIGURE_WALK_SPEED, 0.0f );
	animator_ticks ( stage, 90 );
	report.expect ( roving_playing ( stage ) == "Walk", "a character facing along x walks forward when asked to go along x" );
	roving_wants ( stage, stock::float_infinity, 0.0f );
	animator_ticks ( stage, 90 );
	report.expect ( roving_playing ( stage ) == "Idle", "and stands when what it is asked is no number" );
	animator_stage_close ( stage );

}

void tests::roving_leaves_clips_that_play_once ( check& report ) {

	animator_stage stage;

	if ( !roving_stage_open ( report, stage, "{ \"clips\": [ { \"clip\": \"Idle\" }, { \"clip\": \"Walk\", \"loop\": false } ] }" ) ) {

		animator_stage_close ( stage );

		return;

	}

	int32_t changes = 0;
	float latest = 0.0f;
	animation::animator_input input;
	bool faded = false;

	roving_wants ( stage, 0.0f, FIGURE_WALK_SPEED );

	for ( int32_t t = 0; t < 300; t++ ) {

		animator_ticks ( stage, 1 );
		play::characters_input_read ( stage.game, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ), input );
		changes += !input.next.empty ( ) && !faded ? 1 : 0;
		faded = !input.next.empty ( );

		if ( input.clip == "Walk" )
			latest = stock::max ( latest, input.time );

	}

	report.expect ( latest > 0.6f && latest < FIGURE_WALK_LENGTH, stock::writer ( ).add ( "a clip that plays once is left before its end: it got to " ).real ( latest ).get ( ) );
	report.expect ( changes >= 5 && changes <= 14, stock::writer ( ).add ( "and entered again where there is a fade's length left to play, " ).number ( changes ).add ( " times in five seconds" ).get ( ) );
	animator_stage_close ( stage );

}

void tests::roving_rewinds_with_the_world ( check& report ) {

	animator_stage stage;

	if ( !roving_stage_open ( report, stage, roving_test_file ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::snapshot start;

	roving_wants ( stage, 0.0f, FIGURE_WALK_SPEED );
	animator_ticks ( stage, 20 );
	world::snapshot_take ( stage.game, start );
	roving_wants ( stage, 0.0f, FIGURE_RUN_SPEED );
	animator_ticks ( stage, 60 );

	uint64_t first = world::snapshot_hash ( stage.game );

	world::snapshot_restore ( stage.game, start );
	roving_wants ( stage, 0.0f, FIGURE_RUN_SPEED );
	animator_ticks ( stage, 60 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "going back 60 ticks and on again gives the same bits" );
	animator_stage_close ( stage );

}

bool tests::roving_bench_open ( check& report, figures_bench& made ) {

	if ( !figures_bench_open ( report, made ) )
		return false;

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );

	workshop::action_result created = figures_act ( made, stock::writer ( ).add ( "rove_create path=hero.rove id=@" ).natural ( made.hero ).get ( ) );

	return report.expect ( created.fine, created.message.get ( ) );

}

bool tests::roving_plays ( const animation::shelf_roving& kept, int32_t frame, const char* clip ) {

	return frame >= 0 && kept.made.clips [ kept.table.frames [ frame ].from ].clip == clip;

}

stock::text tests::roving_file ( const figures_bench& made ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::path_join ( made.root, "hero.rove" ), bytes ) != os::file_error::NONE )
		return stock::text ( );

	return stock::writer ( ).add ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ).take ( );

}

void tests::rove_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !roving_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	const world::world& in = *made.bench.doc.in;
	stock::text start = roving_file ( made );
	animation::roving kept;
	stock::text why;

	animation::roving_read ( start.get ( ), start.size ( ), kept, why );
	report.expect ( animation::roving_clip_find ( kept, "Walk" ) >= 0 && animation::roving_clip_find ( kept, "Run" ) >= 0 && animation::roving_clip_find ( kept, "Aim" ) < 0 && kept.clips [ animation::roving_clip_find ( kept, "Walk" ) ].loop, "a new rove file lists the clips that move the hips, and which of them loop" );

	const animation::shelf_roving* used = play::roving_of ( in, world::scenes_find ( in, made.hero ) );

	report.expect ( used && !used->failed && used->table.frames.count ( ) > 0, used && used->failed ? used->problem.get ( ) : "and the character uses it" );
	report.expect ( figures_act ( made, "rove_set path=hero.rove fade=0.4 joints=\"Hips, Head\"" ).fine, "settings and joints are changed in one step" );
	stock::text changed = roving_file ( made );

	animation::roving_read ( changed.get ( ), changed.size ( ), kept, why );
	report.expect ( kept.fade == 0.4f && kept.every == 0.1f && kept.joints.count ( ) == 2 && kept.joints [ 1 ] == "Head", "and what was left out stays" );
	report.expect ( figures_act ( made, "rove_clip_set path=hero.rove clip=Run bias=0.5" ).fine && figures_act ( made, "rove_clip_remove path=hero.rove clip=Back" ).fine && figures_act ( made, "rove_clip_add path=hero.rove clip=Back forward=-1" ).fine, "clips are changed, removed and added" );
	report.expect ( !figures_act ( made, "rove_clip_add path=hero.rove clip=Walk" ).fine && !figures_act ( made, "rove_clip_set path=hero.rove clip=Fly bias=1" ).fine && !figures_act ( made, "rove_set path=hero.rove keep=2" ).fine, "a clip listed twice, one that is not listed and a setting out of range are refused" );

	for ( int32_t i = 0; i < 4; i++ )
		workshop::journal_undo ( made.bench.doc );

	report.expect ( roving_file ( made ) == start, "undoing the four steps writes the file back byte for byte" );
	report.expect ( !figures_act ( made, stock::writer ( ).add ( "rove_create path=hero.rove id=@" ).natural ( made.hero ).get ( ) ).fine, "a file that is there is not written over" );
	figures_bench_close ( made );

}

void tests::rove_view_tries_speeds_on_the_clips ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > plain_bytes;
	fonts::face font;
	fonts::face plain;

	if ( !roving_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	workshop::shell_act ( shell, "rove_edit path=hero.rove clip=Walk forward=1.4" );

	for ( int32_t i = 0; i < 3; i++ )
		machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* found = nullptr;
	stock::text why;
	const animation::shelf_roving* kept = workshop::views_roving_kept ( shell, why );

	for ( const gui::node& each : shell.ui.nodes )
		if ( each.kind == gui::node_kind::VIEWPORT && each.draw == workshop::views_roving_draw )
			found = &each;

	if ( !report.expect ( found && kept, kept ? "the Rove view is open" : why.get ( ) ) ) {

		figures_bench_close ( made );

		return;

	}

	workshop::rove_plot plot = workshop::views_roving_plot ( *kept, found->x, found->y, found->width, found->height );
	workshop::rove_look look = workshop::views_roving_look ( shell, *kept );
	float last = animation::roving_ahead [ ROVING_AHEAD - 1 ];
	float from [ 2 ] = { };
	float to [ 2 ] = { };

	report.expect ( roving_plays ( *kept, look.picked.frame, "Walk" ) && shell_node ( shell, gui::node_kind::TEXT, "Goes to" ) && shell_node ( shell, gui::node_kind::TEXT, "Response" ), "asked for a walk it shows that it would walk" );
	shell.roving.tried [ 1 ] = 3.0f;
	look = workshop::views_roving_look ( shell, *kept );
	report.expect ( roving_plays ( *kept, look.picked.frame, "Run" ), "a speed between two clips from any pose takes the one closer to it, without a start from standing" );
	shell.roving.tried [ 1 ] = 1.4f;
	workshop::views_roving_spot ( plot, 0.0f, 1.4f * last, from );
	workshop::views_roving_spot ( plot, 0.0f, FIGURE_RUN_SPEED * last, to );
	wiring_drag ( shell, from, to );
	look = workshop::views_roving_look ( shell, *kept );
	report.expect ( stock::abs ( shell.roving.tried [ 1 ] - FIGURE_RUN_SPEED ) < 0.06f && roving_plays ( *kept, look.picked.frame, "Run" ), stock::writer ( ).add ( "dragging the square forward asks for a run: " ).real ( shell.roving.tried [ 1 ] ).get ( ) );

	stock::vector3 led = animation::roving_led ( kept->table, kept->table.firsts [ animation::roving_clip_find ( kept->made, "Back" ) ], ROVING_AHEAD - 1 );

	workshop::views_roving_spot ( plot, led.x, led.z, from );
	wiring_drag ( shell, from, from );
	report.expect ( roving_plays ( *kept, shell.roving.frame, "Back" ), "clicking a dot stands the character at that place" );
	shell.selected = 0;
	shell.roving.character = 0;
	shell.roving.tried [ 0 ] = -1.2f;
	shell.roving.tried [ 1 ] = 0.0f;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell.roving.character == made.hero, "with nothing selected it measures on a character that uses the file" );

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

void tests::roving_tests ( suite& into ) {

	into.add ( "rove_files_read_write_and_refuse", rove_files_read_write_and_refuse );
	into.add ( "rove_tables_measure_poses_and_travel", rove_tables_measure_poses_and_travel );
	into.add ( "roving_finds_what_a_full_look_finds", roving_finds_what_a_full_look_finds );
	into.add ( "roving_goes_as_it_is_asked", roving_goes_as_it_is_asked );
	into.add ( "roving_leaves_clips_that_play_once", roving_leaves_clips_that_play_once );
	into.add ( "roving_rewinds_with_the_world", roving_rewinds_with_the_world );
	into.add ( "rove_actions_edit_the_file_and_undo", rove_actions_edit_the_file_and_undo );
	into.add ( "rove_view_tries_speeds_on_the_clips", rove_view_tries_speeds_on_the_clips );

}