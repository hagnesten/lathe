#include "tests/swatches_tests/swatches_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "graphics/paints/paints.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/project/project.h"

void tests::swatches_names_say_what_a_picture_holds ( check& report ) {

	const swatches_said rows [ ] = {
		{ "art/wall_color.png", "wall", models::swatch_role::COLOR },
		{ "Bricks076_2K-JPG_Color.jpg", "Bricks076_2K-JPG", models::swatch_role::COLOR },
		{ "Bricks076_2K-JPG_NormalDX.jpg", "Bricks076_2K-JPG", models::swatch_role::BUMPS_DOWN },
		{ "red_brick_nor_gl_4k.exr", "red_brick_4k", models::swatch_role::BUMPS },
		{ "red_brick_diff_4k.jpg", "red_brick_4k", models::swatch_role::COLOR },
		{ "red_brick_arm_4k.jpg", "red_brick_4k", models::swatch_role::PACKED },
		{ "T Rock Base Color.png", "T Rock", models::swatch_role::COLOR },
		{ "Metal_Plate_Ambient_Occlusion.png", "Metal_Plate", models::swatch_role::SHADE },
		{ "metal.png", "metal", models::swatch_role::NONE },
		{ "hero_walk_01.png", "hero_walk_01", models::swatch_role::NONE },
		{ "_color.png", "_color", models::swatch_role::NONE },
		{ "", "", models::swatch_role::NONE }
	};

	for ( const swatches_said& row : rows ) {

		models::swatch_name name = models::swatches_name ( stock::text ( row.path ) );

		report.expect ( name.role == row.role && name.stem == row.stem, stock::writer ( ).add ( row.path ).add ( ": " ).add ( name.stem ).add ( ", " ).add ( models::swatch_role_names [ static_cast < int32_t > ( name.role ) ] ).take ( ).get ( ) );

	}

}

void tests::swatches_pictures_go_where_they_belong ( check& report ) {

	const char* names [ ] = { "a/wall_color.png", "a/wall_normal.png", "a/wall_orm.png", "a/wall_height.png", "a/gate_albedo.png", "a/gate_normal_dx.png", "a/gate_gloss.png", "a/gate_emissive.png", "a/gate_opacity.png", "a/lone_ao.png", "a/sky.png" };
	stock::list < stock::text > paths;
	stock::list < models::swatch_set > sets;
	models::mtlx_look wall;
	models::mtlx_look gate;
	graphics::paint_program painted;
	stock::text root;

	for ( const char* one : names )
		paths.push ( stock::text ( one ) );

	models::swatches_gather ( paths, sets );

	if ( !report.expect ( sets.count ( ) == 3 && models::swatches_whole ( sets [ 0 ] ) && models::swatches_whole ( sets [ 1 ] ) && !models::swatches_whole ( sets [ 2 ] ), "a surface needs a color or bumps" ) )
		return;

	report.expect ( models::swatches_said ( sets [ 0 ] ) == "color, bumps, shade, roughness and metal, height", models::swatches_said ( sets [ 0 ] ).get ( ) );
	models::swatches_make ( sets [ 0 ], wall );

	stock::text plain = models::material_text ( wall.made );

	report.expect ( wall.why.empty ( ) && wall.graph.nodes.empty ( ) && plain.find ( "a/wall_color.png" ) >= 0 && plain.find ( "a/wall_normal.png" ) >= 0 && plain.find ( "a/wall_orm.png" ) >= 0 && plain.find ( "height" ) < 0, plain.get ( ) );
	models::swatches_make ( sets [ 1 ], gate );
	report.expect ( gate.why.empty ( ) && !gate.graph.nodes.empty ( ) && models::material_text ( gate.made ).find ( "a/gate_emissive.png" ) >= 0, stock::writer ( ).add ( models::material_text ( gate.made ) ).add ( models::wires_text ( gate.graph ) ).take ( ).get ( ) );

	if ( !report.expect ( os::folder_temp_make ( "swatches", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	build_write ( root, "gate.wires", models::wires_text ( gate.graph ).get ( ) );
	report.expect ( graphics::paints_compile ( root, { .code = stock::text ( "gate.wires" ) }, graphics::paint_use::MESH, painted ), painted.problem.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::swatches_make_materials_as_an_action ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;
	models::material read;
	stock::list < stock::text > used;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	shell_bench bench;
	workshop::shell& made = bench.made;
	const char* files [ ] = { "stone/wall_color.png", "stone/wall_normal.png", "stone/wall_rough.png", "stone/gate_color.png", "stone/plain.png" };

	for ( const char* one : files )
		build_write ( game, one, "picture" );

	build_write ( root, "loose_color.png", "picture" );
	shell_bench_start ( bench );
	bench.at.game = &opened;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "material_gather path=stone/wall_normal.png" );
	report.expect ( !made.status_wrong && made.log.back ( ).find ( "made stone/wall.material from its color, bumps, roughness" ) >= 0, made.log.back ( ).get ( ) );
	report.expect ( models::material_load ( game, stock::text ( "stone/wall.material" ), read, used, why ) && read.pictures [ 0 ] == "stone/wall_color.png", why.get ( ) );
	workshop::shell_act ( made, "material_gather path=stone/wall_normal.png" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "there is already a stone/wall.material" ) >= 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "material_gather path=stone" );
	report.expect ( !made.status_wrong && made.log.back ( ).find ( "made 1 material; there is already a stone/wall.material" ) >= 0 && os::file_exists ( stock::path_join ( game, "stone/gate.material" ) ), made.log.back ( ).get ( ) );
	os::file_remove ( stock::path_join ( game, "stone/gate.material" ) );
	workshop::shell_act ( made, workshop::action_line ( "material_gather" ).text ( "path", stock::path_join ( game, "stone/gate_color.png" ) ).take ( ).get ( ) );
	report.expect ( !made.status_wrong && made.log.back ( ).find ( "made stone/gate.material" ) >= 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, workshop::action_line ( "material_gather" ).text ( "path", stock::path_join ( root, "loose_color.png" ) ).take ( ).get ( ) );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "outside the game's folder" ) >= 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "material_gather path=stone/plain.png" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "named as one surface" ) >= 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "material_gather path=stone/nothing_color.png" );
	report.expect ( made.status_wrong && made.log.back ( ).find ( "there is no stone/nothing_color.png" ) >= 0, made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "material_gather path=stone/wall_color.png to=looks/new.material" );
	report.expect ( !made.status_wrong && os::file_exists ( stock::path_join ( game, "looks/new.material" ) ), made.log.back ( ).get ( ) );
	os::folder_remove_tree ( root );

}

void tests::swatches_tests ( suite& into ) {

	into.add ( "swatches_names_say_what_a_picture_holds", swatches_names_say_what_a_picture_holds );
	into.add ( "swatches_pictures_go_where_they_belong", swatches_pictures_go_where_they_belong );
	into.add ( "swatches_make_materials_as_an_action", swatches_make_materials_as_an_action );

}