#include "tests/intros_tests/intros_tests.h"
#include "tests/filming_tests/filming_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/cooking/noting/noting.h"
#include "content/intros/intros.h"
#include "content/packs/mounting/mounting.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "ship/bundle/bundle.h"
#include "ship/manifest/manifest.h"
#include "ship/player/player.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/configuring/configuring.h"
#include "workshop/introducing/introducing.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/settings/settings.h"

void tests::intros_are_kept_by_projects_and_games ( check& report ) {

	stock::list < content::intro_film > all;
	stock::text why;
	const char* wrong [ ] = { "", ".", "../logo.film", "C:/logo.film" };

	report.expect ( content::intros_add ( all, stock::text ( "art/maker.film" ), true, why ) && content::intros_add ( all, stock::text ( "art//logo.webm" ), false, why ) && all [ 1 ].path == "art/logo.webm", why.get ( ) );

	for ( const char* one : wrong )
		report.expect ( !content::intros_add ( all, stock::text ( one ), false, why ) && all.count ( ) == 2, why.get ( ) );

	workshop::project game;
	workshop::project game_again;
	stock::lines_writer written;

	game.name = stock::text ( "Intros" );
	game.scene = stock::text ( "intros.scene" );
	game.module = stock::text ( "../module" );
	game.intros = all;
	workshop::project_write ( game, written );
	report.expect ( workshop::project_read ( written.out.get ( ), written.out.size ( ), game_again, why ) && game_again.intros.count ( ) == 2 && game_again.intros [ 0 ].path == "art/maker.film" && game_again.intros [ 0 ].held && !game_again.intros [ 1 ].held, why.empty ( ) ? "a project keeps its intro films in order" : why.get ( ) );

	ship::game_manifest shipped;
	ship::game_manifest shipped_again;
	stock::lines_writer listed;

	shipped.scene = stock::text ( "intros.scene" );
	shipped.module = stock::text ( "game.dll" );
	shipped.intros = all;
	ship::manifest_write ( shipped, listed );
	report.expect ( ship::manifest_read ( listed.out.get ( ), listed.out.size ( ), shipped_again, why ) && shipped_again.intros.count ( ) == 2 && shipped_again.intros [ 0 ].held && shipped_again.intros [ 1 ].path == "art/logo.webm", why.empty ( ) ? "and so does a shipped game" : why.get ( ) );

	const char* bad = "lathe project 1\nname \"P\"\nscene \"p.scene\"\nmodule \"m\"\nintro \"logo.film\" twice\n";

	report.expect ( !workshop::project_read ( bad, stock::length ( bad ), game_again, why ) && why.find ( "the word hold" ) >= 0, why.get ( ) );

	while ( all.count ( ) < INTROS_MOST )
		content::intros_add ( all, stock::text ( "more.film" ), false, why );

	report.expect ( !content::intros_add ( all, stock::text ( "more.film" ), false, why ) && all.count ( ) == INTROS_MOST, why.get ( ) );

}

void tests::intros_play_before_the_game ( check& report ) {

	filming_bench bench;
	input::device_frame idle;
	input::device_frame pressed;
	stock::list < content::intro_film > all;
	const char* scene = "lathe scene 1\n@1 entity\n@1 name.value \"hero\"\n";

	if ( !films_bench_start ( bench.folder, report ) || !filming_film ( bench.folder.root, "maker.film", 5, 10.0, false, report ) || !filming_film ( bench.folder.root, "logo.film", 10, 10.0, true, report ) || !filming_start ( bench, scene, report ) )
		return;

	play::play_state& game = bench.play;
	play::prelude_state& intro = game.prelude;

	pressed.keys [ static_cast < int32_t > ( os::key::SPACE ) ] = true;
	all.push ( content::intro_film { stock::text ( "maker.film" ), true } );
	all.push ( content::intro_film { stock::text ( "lost.film" ), false } );
	all.push ( content::intro_film { stock::text ( "logo.film" ), false } );
	play::prelude_start ( intro, bench.folder.root, all );

	for ( int32_t i = 0; i < 30; i++ )
		play::play_tick ( game, &pressed );

	report.expect ( play::prelude_running ( intro ) && intro.now.time == 0.0 && game.ticks == 0, "time waits for the first picture, and the game for the films" );
	report.same ( filming_frame ( bench, report ), 0, "the first film starts at its first frame" );

	for ( int32_t i = 0; i < 15; i++ )
		play::play_tick ( game, &idle );

	report.same ( filming_frame ( bench, report ), 2, "a quarter of a second in it shows its third" );
	play::play_tick ( game, &pressed );
	report.expect ( intro.which == 0, "a film that is held cannot be skipped" );

	for ( int32_t i = 0; i < 20; i++ )
		play::play_tick ( game, &pressed );

	report.expect ( intro.which == 2 && intro.problem.find ( "lost.film" ) >= 0 && game.ticks == 0, intro.problem.empty ( ) ? "a film that is missing is passed over" : intro.problem.get ( ) );
	report.same ( filming_frame ( bench, report ), 0, "the next one starts at its first frame" );
	play::play_tick ( game, &pressed );
	report.expect ( intro.which == 2, "a key held since the last film skips nothing" );
	play::play_tick ( game, &idle );
	play::play_tick ( game, &pressed );
	report.expect ( !play::prelude_running ( intro ) && game.ticks == 0, "pressing it again goes on to the game" );

	for ( int32_t i = 0; i < 5; i++ )
		play::play_tick ( game, &idle );

	report.expect ( game.ticks == 5 && game.playing && game.problem.empty ( ), "which starts at its first tick" );
	play::prelude_start ( intro, bench.folder.root, stock::list < content::intro_film > ( ) );
	report.expect ( !play::prelude_running ( intro ), "a game without intro films starts at once" );

	input::device_change quick;

	all.remove ( 0 );
	play::prelude_start ( intro, bench.folder.root, all );
	play::play_tick ( game, &idle );
	quick.time = 1000;
	quick.down = true;
	idle.changes.changes [ 0 ] = quick;
	idle.changes.count = 1;
	idle.changes.window_start = 500;
	idle.changes.window_length = 1000;
	play::play_tick ( game, &idle );
	report.expect ( !play::prelude_running ( intro ), "a key pressed and let go within one tick counts" );
	content::noting_clear ( );

}

void tests::intros_ship_with_the_game ( check& report ) {

	films_bench bench;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	stock::text game = stock::path_join ( bench.root, "game" );
	stock::text scene ( "lathe scene 1\n@1 entity\n" );

	os::folder_ready ( stock::path_join ( game, "art" ) );

	if ( !filming_film ( stock::path_join ( game, "art" ), "logo.film", 3, 10.0, false, report ) )
		return;

	asked.name = stock::text ( "Walk" );
	asked.content = game;
	asked.out = stock::path_join ( bench.root, "out" );
	content::intros_add ( asked.intros, stock::text ( "art/logo.film" ), false, why );

	bool fine = ship::ship_files ( asked, scene, made ) && ship::ship_intro_files ( asked, made ) && ship::ship_pack ( asked, made );

	report.expect ( fine && ship::player_mount ( asked.out, asked.name, why ) && content::mounting_exists ( stock::path_join ( asked.out, "art/logo.film" ) ), fine ? "a film only the project names is in the pack" : made.problem.get ( ) );

	play::prelude_state intro;

	play::prelude_start ( intro, asked.out, asked.intros );
	report.expect ( play::prelude_running ( intro ) && intro.now.length > 0.29, intro.problem.empty ( ) ? "and plays from there" : intro.problem.get ( ) );
	play::prelude_stop ( intro );
	content::mounting_drop ( asked.out );
	content::intros_add ( asked.intros, stock::text ( "art/lost.film" ), false, why );
	made = ship::ship_result ( );
	report.expect ( !ship::ship_intro_files ( asked, made ) && made.problem.starts ( "an intro film cannot be shipped: " ) && made.problem.find ( "lost.film" ) > 0, made.problem.get ( ) );
	asked.server = true;
	made = ship::ship_result ( );
	report.expect ( ship::ship_intro_files ( asked, made ), "a server has none" );

}

void tests::intros_are_set_in_the_settings ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::project again;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), "the project opens" ) || !filming_film ( stock::path_join ( bench.game, "art" ), "logo.film", 3, 10.0, false, report ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );

	workshop::action_result set = workshop::actions_command ( registry, at, "intro_set path=art/logo.film" );
	workshop::action_result twice = workshop::actions_command ( registry, at, "intro_set path=art/logo.film hold=true" );
	workshop::action_result lost = workshop::actions_command ( registry, at, "intro_set path=art/none.film" );
	workshop::action_result far = workshop::actions_command ( registry, at, "intro_set path=art/logo.film at=3" );
	workshop::action_result listed = workshop::actions_command ( registry, at, "intro_list" );

	report.expect ( set.fine && twice.fine && listed.value == "1\tart/logo.film\n2\tart/logo.film\thold\n", set.fine ? listed.value.get ( ) : set.message.get ( ) );
	report.expect ( !lost.fine && lost.message.find ( "none.film" ) >= 0 && opened.intros.count ( ) == 2, lost.message.get ( ) );
	report.expect ( !far.fine && far.message == "the game has 2 intro films, not one at 3", far.message.get ( ) );

	workshop::action_result freed = workshop::actions_command ( registry, at, "intro_set path=art/logo.film at=2" );

	report.expect ( freed.fine && opened.intros.count ( ) == 2 && !opened.intros [ 1 ].held, freed.message.get ( ) );
	made.settings_page = SETTINGS_PROJECT;
	workshop::shell_show ( made, workshop::dock_view::SETTINGS );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	int32_t uneven = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( uneven, 0, said.get ( ) );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Film 2" ) && shell_node ( made, gui::node_kind::TEXT, "Add a film" ), "each film has a row, and there is one to add another" );

	workshop::action_result dropped = workshop::actions_command ( registry, at, "intro_drop at=1" );

	report.expect ( dropped.fine && workshop::project_open ( bench.project_file, again, why ) && again.intros.count ( ) == 1, dropped.message.get ( ) );

}

void tests::intros_tests ( suite& into ) {

	into.add ( "intros_are_kept_by_projects_and_games", intros_are_kept_by_projects_and_games );
	into.add ( "intros_play_before_the_game", intros_play_before_the_game );
	into.add ( "intros_ship_with_the_game", intros_ship_with_the_game );
	into.add ( "intros_are_set_in_the_settings", intros_are_set_in_the_settings );

}