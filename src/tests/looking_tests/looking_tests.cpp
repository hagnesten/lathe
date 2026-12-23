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

void tests::looking_compares_two ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;
	stock::writer film;
	stock::writer said;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	shell_bench bench;
	workshop::shell& made = bench.made;

	film.add ( "YUV4MPEG2 W16 H8 F10:1 Ip A1:1 C420\n" );

	for ( int32_t i = 0; i < 20; i++ )
		film.add ( "FRAME\n" ).repeat ( static_cast < char > ( 'a' + i ), 16 * 8 * 3 / 2 );

	build_write ( game, "art/first.y4m", film.get ( ) );
	build_write ( game, "art/second.y4m", film.get ( ) );
	build_write ( game, "art/sketch.png", "a picture" );
	shell_bench_start ( bench );
	bench.at.game = &opened;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "content_compare path=art/sketch.png" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "shows no picture or film to compare with" ) > 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "content_look path=art/hero.png" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.same ( shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said ), 0, said.get ( ) );
	made.content.picked = stock::path_join ( game, "art/hero.png" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Compare" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "art/hero.png is the one shown" ) > 0, made.log.back ( ).get ( ) );
	made.content.picked = stock::path_join ( game, "art/sketch.png" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Compare" );
	report.expect ( !made.status_wrong && made.looking.beside.path == "art/sketch.png" && !made.looking.slider, made.log.back ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.beside.size == 9 && shell_node ( made, gui::node_kind::TEXT, "9 B, art/sketch.png" ), "both are named below" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Slider" );
	report.expect ( made.looking.slider, "a slider in place of side by side" );
	report.same ( shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said ), 0, said.get ( ) );

	workshop::shell_act ( made, "content_look path=art/first.y4m" );
	report.expect ( made.looking.path == "art/first.y4m" && made.looking.beside.path == "art/sketch.png" && made.looking.slider, "the other stays while the first changes" );
	workshop::shell_act ( made, "content_look path=art/hero.png" );
	workshop::shell_act ( made, "content_compare path=art/second.y4m by=side" );
	report.expect ( made.looking.path == "art/second.y4m" && made.looking.beside.path == "art/hero.png" && !made.looking.slider, "a film goes first, where its time is" );
	workshop::shell_act ( made, "content_compare path=art/first.y4m" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.looking.film && made.looking.beside.film && made.looking.beside.length == 2.0 && made.looking.beside.width == 16, "two films" );
	build_write ( game, "art/first.y4m", "no longer a film" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.looking.beside.problem.empty ( ) && made.looking.problem.empty ( ), "one that cannot be read leaves the other" );
	workshop::shell_act ( made, "content_compare stop=true" );
	report.expect ( made.looking.beside.path.empty ( ) && made.looking.path == "art/second.y4m", made.log.back ( ).get ( ) );
	made.carrying.path = stock::text ( "art/sketch.png" );

	float over_x = made.viewer_drop.x + made.viewer_drop.width * 0.5f;
	float over_y = made.viewer_drop.y + made.viewer_drop.height * 0.5f;

	made.ui.pointer.x = over_x;
	made.ui.pointer.y = over_y;
	made.ui.pointer.inside = true;
	report.expect ( made.viewer_drop.seen && workshop::shell_carry_drop ( made, over_x, over_y ) && made.looking.beside.path == "art/sketch.png", "a picture dropped on the first is compared with it" );
	workshop::shell_act ( made, "content_compare stop=true" );
	workshop::shell_act ( made, "content_compare by=slider" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "pick another picture or film" ) > 0, made.log.back ( ).get ( ) );
	content::noting_clear ( );
	os::folder_remove_tree ( root );

}

void tests::looking_keeps_two_in_step ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::looking_sheet& sheet = made.looking;
	const float room [ 4 ] = { 0.0f, 0.0f, 1008.0f, 400.0f };
	float first [ 4 ];
	float second [ 4 ];

	sheet.path = stock::text ( "one.png" );
	sheet.width = 100;
	sheet.height = 100;
	sheet.beside.path = stock::text ( "two.png" );
	sheet.beside.width = 400;
	sheet.beside.height = 800;
	workshop::views_viewer_rooms ( sheet, room, first, second );
	report.expect ( first [ 2 ] == 500.0f && second [ 0 ] == 508.0f && second [ 2 ] == 500.0f, "two rooms of one size" );

	workshop::viewer_box one = workshop::views_viewer_box ( sheet, first [ 0 ], first [ 1 ], first [ 2 ], first [ 3 ] );
	workshop::viewer_box two = workshop::views_viewer_box_beside ( sheet, second );

	report.expect ( one.width == two.width && two.height == 400.0f && two.y == 0.0f, "both as wide, and the taller one fits" );
	report.expect ( one.x - first [ 0 ] == two.x - second [ 0 ] && one.y + one.height * 0.5f == two.y + two.height * 0.5f, "and at the same place in their rooms" );
	made.ui.pointer.x = 758.0f + 40.0f;
	made.ui.pointer.y = 210.0f;
	made.ui.pointer.inside = true;
	made.ui.pointer.wheel = 1.0f;
	workshop::views_viewer_pointer ( made, room );
	made.ui.pointer.wheel = 0.0f;

	workshop::viewer_box grown = workshop::views_viewer_box_beside ( sheet, second );
	float under = ( 798.0f - two.x ) / two.width - ( 798.0f - grown.x ) / grown.width;

	report.expect ( grown.width > two.width && stock::abs ( under ) < 0.01f, "the wheel over the second zooms about the pointer there" );

	sheet.slider = true;
	made.ui.pointer.x = 506.0f;
	made.ui.pointer.down = true;
	workshop::views_viewer_pointer ( made, room );
	made.ui.was_down = true;
	made.ui.pointer.x = 252.0f;

	float moved = sheet.moved [ 0 ];

	workshop::views_viewer_pointer ( made, room );
	report.expect ( sheet.split == 0.25f && sheet.moved [ 0 ] == moved && made.cursor == SHELL_CURSOR_ACROSS, "dragging the line moves it and not the pictures" );
	made.ui.pointer.x = -50.0f;
	workshop::views_viewer_pointer ( made, room );
	report.expect ( sheet.split == 0.0f, "no further than the edge" );

}

void tests::looking_tests ( suite& into ) {

	into.add ( "looking_shows_pictures_and_fonts", looking_shows_pictures_and_fonts );
	into.add ( "looking_plays_a_film", looking_plays_a_film );
	into.add ( "looking_moves_a_picture_under_the_pointer", looking_moves_a_picture_under_the_pointer );
	into.add ( "looking_compares_two", looking_compares_two );
	into.add ( "looking_keeps_two_in_step", looking_keeps_two_in_step );

}