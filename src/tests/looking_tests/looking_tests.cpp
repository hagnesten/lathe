#include "tests/looking_tests/looking_tests.h"
#include "content/cooking/noting/noting.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/viewer/viewer.h"

void tests::looking_shows_pictures_and_fonts ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;
	stock::list < uint8_t > letters;
	fonts::face font;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	shell_bench bench;
	workshop::shell& made = bench.made;

	fonts::pixel_font_open ( letters, font );
	os::file_save ( stock::path_join ( game, "art/plain.ttf" ), letters.data ( ), letters.count ( ) );
	build_write ( game, "art/read me.txt", "words" );
	shell_bench_start ( bench );
	bench.at.game = &opened;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=content" );
	workshop::shell_act ( made, workshop::action_line ( "content_show" ).text ( "folder", stock::path_join ( game, "art" ) ).take ( ).get ( ) );

	report.expect ( content_open_tile ( made, "hero." ), "the Content view shows the picture" );
	report.expect ( !made.status_wrong && made.looking.path == "art/hero.png" && !made.looking.letters, made.log.back ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.size == 20 && workshop::looking_facts ( made.looking ).ends ( "art/hero.png" ), workshop::looking_facts ( made.looking ).get ( ) );

	workshop::shell_act ( made, "view_show view=content" );
	report.expect ( content_open_tile ( made, "plain." ), "and the font" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.letters && made.looking.font.open && workshop::looking_facts ( made.looking ).starts ( "Lathe Pixel" ), workshop::looking_facts ( made.looking ).get ( ) );

	uint32_t face = made.looking.font.id;

	build_write ( game, "art/plain.ttf", "no longer a font" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.looking.font.open && made.looking.problem == "This is not a font Lathe reads" && made.looking.font.id != face, "a changed file is read again, and a bad one says so" );
	os::file_remove ( stock::path_join ( game, "art/plain.ttf" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.problem == "The file is missing", made.looking.problem.get ( ) );

	workshop::shell_act ( made, "content_look path=\"art/read me.txt\"" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "is not a picture, a film or a font" ) > 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "content_look path=art/gone.png" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "there is no file art/gone.png" ) > 0, made.log.back ( ).get ( ) );

	workshop::shell_act ( made, "view_show view=content" );
	report.expect ( content_open_tile ( made, "read me." ) && !made.status_wrong && made.log.back ( ).starts ( "code_edit" ), made.log.back ( ).get ( ) );
	os::folder_remove_tree ( root );

}

void tests::looking_plays_a_film ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;
	stock::writer film;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	shell_bench bench;
	workshop::shell& made = bench.made;

	film.add ( "YUV4MPEG2 W16 H8 F10:1 Ip A1:1 C420\n" );

	for ( int32_t i = 0; i < 20; i++ )
		film.add ( "FRAME\n" ).repeat ( static_cast < char > ( 'a' + i ), 16 * 8 * 3 / 2 );

	build_write ( game, "art/intro.y4m", film.get ( ) );
	shell_bench_start ( bench );
	bench.at.game = &opened;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "content_watch" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "the File Viewer shows no film" ) >= 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "view_show view=content" );
	workshop::shell_act ( made, workshop::action_line ( "content_show" ).text ( "folder", stock::path_join ( game, "art" ) ).take ( ).get ( ) );
	report.expect ( content_open_tile ( made, "intro." ) && made.looking.path == "art/intro.y4m", made.log.back ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.film && made.looking.reel.length == 2.0 && !made.looking.reel.playing && workshop::looking_facts ( made.looking ).starts ( "16 x 8, 2.00 s" ), workshop::looking_facts ( made.looking ).get ( ) );

	workshop::shell_act ( made, "content_watch time=1.5" );
	report.expect ( made.looking.reel.time == 1.5 && !made.looking.reel.playing, "a time moves it and leaves it paused" );
	workshop::shell_act ( made, "content_watch playing=true" );

	for ( int32_t i = 0; i < 4; i++ ) {

		os::clock_rest ( 10000000 );
		shell_frame_point ( made, 0.0f, 0.0f, false );

	}

	report.expect ( made.looking.reel.time > 1.5 && made.looking.reel.playing, "it plays from there" );
	made.looking.reel.time = 1.999;
	os::clock_rest ( 10000000 );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.reel.time == 2.0 && !made.looking.reel.playing && made.looking.reel.ended, "and stops at its end" );
	workshop::shell_act ( made, "content_watch loop=true" );
	workshop::shell_act ( made, "content_watch" );
	report.expect ( made.looking.reel.time == 0.0 && made.looking.reel.playing && made.looking.reel.loop, "from where it starts again" );
	workshop::shell_act ( made, "view_show view=scene" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.looking.reel.playing, "another view in front of it pauses it" );
	workshop::shell_act ( made, "content_look path=art/intro.y4m" );
	build_write ( game, "art/intro.y4m", "no longer a film" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.problem.starts ( "The film cannot play: " ), made.looking.problem.get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "The film cannot play: " ), "the view says so in place of the picture" );
	content::noting_clear ( );
	os::folder_remove_tree ( root );

}

void tests::looking_moves_a_picture_under_the_pointer ( check& report ) {

	workshop::looking_sheet sheet;

	sheet.width = 100;
	sheet.height = 50;

	workshop::viewer_box fit = workshop::views_viewer_box ( sheet, 10.0f, 20.0f, 650.0f, 400.0f );

	report.expect ( fit.zoom == 6.0f && fit.width == 600.0f && fit.x == 35.0f && fit.y == 70.0f, "a small picture is shown at the most whole times that fit" );
	sheet.width = 4000;

	fit = workshop::views_viewer_box ( sheet, 0.0f, 0.0f, 1000.0f, 400.0f );
	report.expect ( stock::abs ( fit.zoom - 0.25f ) < 0.0001f && fit.x == 0.0f, "a large one is made to fit" );

	shell_bench bench;
	workshop::shell& made = bench.made;
	const float room [ 4 ] = { 0.0f, 0.0f, 1000.0f, 400.0f };

	made.looking.width = 100;
	made.looking.height = 50;
	made.looking.zoom = 2.0f;
	made.ui.pointer.x = 560.0f;
	made.ui.pointer.y = 230.0f;
	made.ui.pointer.inside = true;
	made.ui.pointer.wheel = 2.0f;

	workshop::viewer_box before = workshop::views_viewer_box ( made.looking, 0.0f, 0.0f, 1000.0f, 400.0f );

	workshop::views_viewer_pointer ( made, room );

	workshop::viewer_box after = workshop::views_viewer_box ( made.looking, 0.0f, 0.0f, 1000.0f, 400.0f );
	float under = ( 560.0f - before.x ) / before.zoom - ( 560.0f - after.x ) / after.zoom;

	report.expect ( after.zoom > before.zoom && stock::abs ( under ) < 0.5f, stock::writer ( ).add ( "the wheel zooms about the pointer, off by " ).fixed ( static_cast < double > ( under ), 3 ).add ( " pixels" ).take ( ).get ( ) );

	made.ui.pointer.wheel = 0.0f;
	made.ui.pointer.down = true;
	workshop::views_viewer_pointer ( made, room );
	made.ui.was_down = true;
	made.ui.pointer.x = 600.0f;
	workshop::views_viewer_pointer ( made, room );
	report.expect ( workshop::views_viewer_box ( made.looking, 0.0f, 0.0f, 1000.0f, 400.0f ).x == after.x + 40.0f, "and a drag moves the picture" );

}

void tests::looking_tests ( suite& into ) {

	into.add ( "looking_shows_pictures_and_fonts", looking_shows_pictures_and_fonts );
	into.add ( "looking_plays_a_film", looking_plays_a_film );
	into.add ( "looking_moves_a_picture_under_the_pointer", looking_moves_a_picture_under_the_pointer );

}