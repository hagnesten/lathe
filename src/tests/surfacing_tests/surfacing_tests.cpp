#include "tests/surfacing_tests/surfacing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/paints/paints.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "workshop/blanks/blanks.h"
#include "workshop/views/material/material.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::surfacing_bench ( check& report, mixing_bench& made, const char* path ) {

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return false;

	build_write ( made.root, "stone.material", "lathe material 1\ncolor 0.5 0.25 1.0 1.0\nrough 0.75\n" );
	build_write ( made.root, "wet.material", "lathe material 1\nfrom \"stone.material\"\nrough 0.125\n" );
	made.made.surfacing.path = stock::text ( path );

	return true;

}

stock::text tests::surfacing_file ( const mixing_bench& made, const char* path ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, path ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::surfacing_show ( mixing_bench& made, float width, float height ) {

	gui::pointer_state away;

	workshop::shell_show ( made.made, workshop::dock_view::MATERIAL );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made.made, width, height, away );

}

const gui::node* tests::surfacing_row ( const mixing_bench& made, const char* words ) {

	const gui::context& ui = made.made.ui;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::TEXT && one.words == words && one.want_width == MATERIAL_VIEW_NAME )
			return &ui.nodes [ one.parent ];

	return nullptr;

}

void tests::surfacing_actions_edit_the_file_and_undo ( check& report ) {

	mixing_bench made;

	if ( !surfacing_bench ( report, made, "stone.material" ) )
		return;

	stock::text before = surfacing_file ( made, "stone.material" );

	workshop::shell_act ( made.made, "material_set path=stone.material field=tiling value=\"4 2.5\"" );
	workshop::shell_act ( made.made, "material_set path=stone.material field=picture value=\"art/old wall.png\"" );
	workshop::shell_act ( made.made, "material_set path=stone.material field=blend value=see_through" );
	workshop::shell_act ( made.made, "material_clear path=stone.material field=rough" );
	report.expect ( surfacing_file ( made, "stone.material" ) == "lathe material 1\ncolor 0.5 0.25 1.0 1.0\npicture \"art/old wall.png\"\ntiling 4.0 2.5\nblend see_through\n", surfacing_file ( made, "stone.material" ).get ( ) );

	for ( int32_t i = 0; i < 4; i++ )
		workshop::shell_act ( made.made, "edit_undo" );

	report.expect ( surfacing_file ( made, "stone.material" ) == before, "four changes are four steps to undo" );
	workshop::shell_act ( made.made, "material_new path=\"art/mossy.material\" from=wet.material" );
	report.expect ( surfacing_file ( made, "art/mossy.material" ) == "lathe material 1\nfrom \"wet.material\"\n" && made.made.surfacing.path == "art/mossy.material", "a new material is made from another in a new folder, and shown" );
	workshop::shell_act ( made.made, "material_from path=art/mossy.material" );
	report.expect ( surfacing_file ( made, "art/mossy.material" ) == "lathe material 1\n", "and can stand alone" );

	uint64_t cube = workshop::journal_create ( made.bench.doc );

	workshop::shell_act ( made.made, stock::writer ( ).add ( "material_use id=@" ).natural ( cube ).add ( " path=wet.material" ).take ( ).get ( ) );
	report.expect ( !made.made.status_wrong && made.made.status == "it wears wet.material" && journal_text ( made.bench ).find ( "material_3d.file \"wet.material\"" ) >= 0, made.made.status.get ( ) );

	uint64_t flat = workshop::journal_create ( made.bench.doc );

	workshop::journal_set ( made.bench.doc, flat, "shape_2d.color", "1 1 1 1" );
	workshop::shell_act ( made.made, stock::writer ( ).add ( "material_use id=@" ).natural ( flat ).add ( " path=wet.material" ).take ( ).get ( ) );
	report.expect ( !made.made.status_wrong && journal_text ( made.bench ).find ( "material_2d.file \"wet.material\"" ) >= 0, "a 2D shape wears it as a 2D material" );
	mixing_bench_close ( made );

}

void tests::surfacing_starters_are_whole ( check& report ) {

	mixing_bench made;

	if ( !surfacing_bench ( report, made, "stone.material" ) )
		return;

	for ( const workshop::material_blank& one : workshop::material_blanks ) {

		models::material look;
		graphics::paint_program paint;
		stock::list < stock::text > files;
		stock::text why;
		stock::text path = stock::writer ( ).add ( "looks/" ).add ( one.name ).add ( MATERIAL_ENDING ).take ( );

		workshop::shell_act ( made.made, stock::writer ( ).add ( "material_new path=" ).add ( path ).add ( " starter=" ).add ( one.name ).take ( ).get ( ) );

		bool fine = !made.made.status_wrong && models::material_load ( made.root, path, look, files, why ) && graphics::paints_compile ( made.root, graphics::paints_ask ( look ), graphics::paint_use::MESH, paint );

		report.expect ( fine, stock::writer ( ).add ( one.title ).add ( ": " ).add ( made.made.status ).add ( " " ).add ( why ).add ( paint.problem ).take ( ).get ( ) );
		report.same ( look.knobs.count ( ), paint.knobs.count ( ), "and it sets every value its graph or code reads" );
		report.expect ( ( one.graph ? look.code.starts ( "looks/" ) : look.code.empty ( ) ) && ( one.shading ? look.shading.starts ( "looks/" ) : look.shading.empty ( ) ), "with its graph or code beside it" );

	}

	workshop::shell_act ( made.made, "material_new path=looks/more.material starter=cloth from=stone.material" );
	report.expect ( made.made.status_wrong && made.made.status == "a material starts from another or from a starter, not both", made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::surfacing_starts_from_the_folder_of_the_game ( check& report ) {

	mixing_bench made;
	stock::text why;

	if ( !surfacing_bench ( report, made, "stone.material" ) )
		return;

	build_write ( made.root, "project/inner.project", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\nwindow 1280 720\n" );

	if ( report.expect ( workshop::project_open ( stock::path_join ( made.root, "project/inner.project" ), made.game, why ), why.get ( ) ) ) {

		workshop::surfacing_look ( made.made.surfacing, &made.game );
		report.expect ( made.made.surfacing.problem.empty ( ) && made.made.surfacing.laid.rough == 0.75f, stock::writer ( ).add ( "a project file in a project folder reads the materials beside that folder " ).add ( made.made.surfacing.problem ).take ( ).get ( ) );
		workshop::shell_act ( made.made, "material_new path=art/damp.material from=wet.material" );
		report.expect ( surfacing_file ( made, "art/damp.material" ) == "lathe material 1\nfrom \"wet.material\"\n", made.made.status.get ( ) );
		workshop::shell_act ( made.made, stock::writer ( ).add ( "material_open path=\"" ).add ( stock::path_join ( made.root, "wet.material" ) ).add ( "\"" ).take ( ).get ( ) );
		report.expect ( made.made.surfacing.path == "wet.material", made.made.surfacing.path.get ( ) );
		workshop::shell_act ( made.made, "graph_new path=art/bark.wires" );
		report.expect ( surfacing_file ( made, "art/bark.wires" ).starts ( "lathe wires 1" ), made.made.status.get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::surfacing_actions_refuse_what_would_break_it ( check& report ) {

	mixing_bench made;
	const char* lines [ 7 ] [ 2 ] = {
		{ "material_set path=stone.material field=tiling value=4", "tiling cannot be 4" },
		{ "material_set path=stone.material field=blend value=glassy", "blend cannot be glassy" },
		{ "material_set path=stone.material field=rough", "rough cannot be nothing" },
		{ "material_from path=stone.material from=wet.material", "wet.material is itself made from stone.material" },
		{ "material_new path=wet.material", "there is already a wet.material" },
		{ "material_new path=wet.txt", "a material's path ends in .material" },
		{ "material_set path=dry.material field=rough value=1", "there is no material at dry.material; material_new makes one" }
	};

	if ( !surfacing_bench ( report, made, "stone.material" ) )
		return;

	for ( const auto& line : lines ) {

		workshop::shell_act ( made.made, line [ 0 ] );
		report.expect ( made.made.status_wrong && made.made.status == line [ 1 ], stock::writer ( ).add ( line [ 0 ] ).add ( ": " ).add ( made.made.status ).take ( ).get ( ) );

	}

	report.same ( made.bench.doc.at, 0, "and nothing refused is a step" );
	mixing_bench_close ( made );

}

void tests::surfacing_view_drags_types_and_clears ( check& report ) {

	mixing_bench made;

	if ( !surfacing_bench ( report, made, "wet.material" ) )
		return;

	surfacing_show ( made, 1920.0f, 1080.0f );

	const gui::node* row = surfacing_row ( made, "Rough" );
	const gui::node* number = mixing_within ( made, row, gui::node_kind::FIELD, "0.125" );

	if ( !report.expect ( row && number && surfacing_row ( made, "Color" ), "every part of the material has a row" ) ) {

		mixing_bench_close ( made );

		return;

	}

	gui::node held = *number;
	float x = held.x + 40.0f;
	float y = held.y + held.height * 0.5f;

	mixing_pointer ( made, x, y, false );
	mixing_pointer ( made, x, y, true );
	mixing_pointer ( made, x + 20.0f, y, true );
	mixing_pointer ( made, x + 40.0f, y, true );

	float dragged = made.made.surfacing.laid.rough;

	report.expect ( dragged > 0.2f && made.bench.doc.at == 0 && surfacing_file ( made, "wet.material" ).find ( "rough 0.125" ) >= 0, stock::writer ( ).add ( "a dragged number shows at once, " ).real ( dragged ).add ( ", and is not in the file yet" ).take ( ).get ( ) );
	mixing_pointer ( made, x + 40.0f, y, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.bench.doc.at == 1 && made.made.surfacing.own.rough == dragged, "letting go writes it in one step" );
	mixing_click ( made, mixing_within ( made, surfacing_row ( made, "Rough" ), gui::node_kind::BUTTON, "Clear" ) );
	report.expect ( surfacing_file ( made, "wet.material" ) == "lathe material 1\nfrom \"stone.material\"\n" && made.made.surfacing.laid.rough == 0.75f, "the arrow at the end takes it out, so the other material's shows" );
	mixing_click ( made, mixing_within ( made, surfacing_row ( made, "Metal" ), gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "0.5" );
	report.expect ( surfacing_file ( made, "wet.material" ) == "lathe material 1\nfrom \"stone.material\"\nmetal 0.5\n", surfacing_file ( made, "wet.material" ).get ( ) );
	mixing_click ( made, mixing_within ( made, surfacing_row ( made, "Picture" ), gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "art/wall.png" );
	report.expect ( made.made.surfacing.laid.pictures [ 0 ] == "art/wall.png", "a picture's path can be typed" );
	mixing_click ( made, mixing_within ( made, surfacing_row ( made, "Picture" ), gui::node_kind::BUTTON, "Browse" ) );
	report.expect ( made.made.surfacing.browse == "picture", "or picked with the system's file dialog" );
	made.made.surfacing.path = stock::text ( "gone.material" );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.made.surfacing.problem == "cannot read gone.material" && !surfacing_row ( made, "Rough" ), "a file that is not there says so in place of its rows" );
	mixing_bench_close ( made );

}

void tests::surfacing_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 1000.0f } };

	if ( !surfacing_bench ( report, made, "wet.material" ) )
		return;

	for ( const auto& size : sizes ) {

		stock::writer said;
		stock::text where = stock::writer ( ).add ( "at " ).number ( static_cast < int64_t > ( size [ 0 ] ) ).add ( ": " ).take ( );

		surfacing_show ( made, size [ 0 ], size [ 1 ] );

		int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

		report.expect ( notes == 0, stock::writer ( ).add ( where ).add ( notes == 0 ? "nothing is cut, overlaps or spills" : said.get ( ) ).take ( ).get ( ) );

		const gui::context& ui = made.made.ui;
		const gui::node* first = surfacing_row ( made, "Made from" );
		float ends = 0.0f;
		int32_t uneven = 0;
		int32_t odd = 0;
		int32_t off = 0;
		int32_t rows = 0;

		if ( !report.expect ( first != nullptr, "the rows are there" ) )
			continue;

		for ( const gui::node& row : ui.nodes ) {

			if ( row.parent != first->parent || row.kind != gui::node_kind::BOX || row.fill == gui::tone::RAISED )
				continue;

			const gui::node& name = ui.nodes [ row.first ];
			const gui::node& value = ui.nodes [ name.next ];
			float end = 0.0f;

			for ( int32_t part = row.first; part != NODES_NONE; part = ui.nodes [ part ].next ) {

				const gui::node& each = ui.nodes [ part ];

				off += each.height > 0.0f && stock::abs ( ( each.y + each.height * 0.5f ) - ( row.y + row.height * 0.5f ) ) > 0.5f ? 1 : 0;
				end = each.x + each.width;

			}

			ends = rows == 0 ? end : ends;
			uneven += row.x != first->x || end != ends || value.x != first->x + MATERIAL_VIEW_NAME + made.made.look.space_small ? 1 : 0;
			odd += row.height != made.made.look.control_height ? 1 : 0;
			rows++;

		}

		report.same ( rows, MATERIAL_FIELDS + 3, stock::writer ( ).add ( where ).add ( "one row for each part, and one each for the material it is made from, its code and the look a new one starts from" ).take ( ).get ( ) );
		report.same ( uneven, 0, stock::writer ( ).add ( where ).add ( "names, values and the ends of rows line up" ).take ( ).get ( ) );
		report.same ( odd, 0, stock::writer ( ).add ( where ).add ( "every row is one control tall" ).take ( ).get ( ) );
		report.same ( off, 0, stock::writer ( ).add ( where ).add ( "what is in a row is centered on it" ).take ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::surfacing_code_shows_its_values ( check& report ) {

	mixing_bench made;

	if ( !surfacing_bench ( report, made, "wet.material" ) )
		return;

	build_write ( made.root, "moss.shade", "[material] uniform moss {\n\tfloat3 moss_color;\n\tfloat height;\n}\n[material] texture2d speckle_data;\nsurface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = moss.moss_color * moss.height * sample ( speckle_data, mesh_picture_filter, at.uv ).r;\n\treturn made;\n}\n" );
	workshop::shell_act ( made.made, "material_code path=wet.material value=moss.shade" );
	workshop::shell_act ( made.made, "material_knob path=wet.material name=moss_color value=\"0.2 0.4 0.1\"" );
	workshop::shell_act ( made.made, "material_knob path=wet.material name=speckle_data value=\"art/specks 2.png\"" );
	report.expect ( surfacing_file ( made, "wet.material" ) == "lathe material 1\nfrom \"stone.material\"\nrough 0.125\ncode \"moss.shade\"\nset moss_color 0.2 0.4 0.1\nset speckle_data \"art/specks 2.png\"\n", surfacing_file ( made, "wet.material" ).get ( ) );
	made.high = 2700.0f;
	surfacing_show ( made, 1920.0f, made.high );

	const gui::node* height = surfacing_row ( made, "Height" );

	report.expect ( height && surfacing_row ( made, "Moss Color" ) && surfacing_row ( made, "Speckle Data" ), "each value the code reads has a row" );
	mixing_click ( made, mixing_within ( made, height, gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "1.5" );
	report.expect ( surfacing_file ( made, "wet.material" ).find ( "set height 1.5\n" ) >= 0, surfacing_file ( made, "wet.material" ).get ( ) );

	mixing_click ( made, mixing_within ( made, surfacing_row ( made, "Rough" ), gui::node_kind::BUTTON, "Shared value" ) );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_click ( made, mixing_within ( made, surfacing_row ( made, "Shared value" ), gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "wetness" );
	report.expect ( surfacing_file ( made, "wet.material" ).find ( "rough 0.125 shared wetness\n" ) >= 0 && surfacing_row ( made, "Shared value" ), surfacing_file ( made, "wet.material" ).get ( ) );

	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 2700.0f }, { 1100.0f, 2700.0f } };

	for ( const auto& size : sizes ) {

		stock::writer said;

		surfacing_show ( made, size [ 0 ], size [ 1 ] );
		report.expect ( shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said ) == 0, stock::writer ( ).add ( "with code nothing is cut, overlaps or spills" ).add ( said.get ( ) ).take ( ).get ( ) );

	}

	workshop::shell_act ( made.made, "material_set path=wet.material field=rough value=0.5" );
	report.expect ( surfacing_file ( made, "wet.material" ).find ( "rough 0.5\n" ) >= 0, "plain numbers end the link" );
	workshop::shell_act ( made.made, "material_knob path=wet.material name=height" );
	report.expect ( surfacing_file ( made, "wet.material" ).find ( "height" ) < 0, "an empty value takes it out" );
	workshop::shell_act ( made.made, "material_code path=wet.material value=gone.shade" );
	report.expect ( made.made.status_wrong && made.made.status == "there is no code at gone.shade", made.made.status.get ( ) );
	build_write ( made.root, "moss.shade", "surface paint ( surface made, surface_place at ) {\n\treturn mad;\n}\n" );
	surfacing_show ( made, 1920.0f, 2700.0f );
	report.expect ( made.made.surfacing.paint.problem.starts ( "moss.shade, line 2: " ) && surfacing_row ( made, "Rough" ), made.made.surfacing.paint.problem.get ( ) );
	mixing_bench_close ( made );

}

void tests::surfacing_ships_what_a_material_names ( check& report ) {

	mixing_bench made;
	ship::ship_request asked;
	ship::ship_result result;
	const char* wanted [ 15 ] = { "wet.material", "stone.material", "grain.png", "grain.shade", "parts.shade", "worn.png", "camo.material", "mask.png", "star.png", "dim.shade", "more.shade", "haze.wires", "half.wires", "pond.shade", "rings.shade" };
	stock::text why;

	if ( !surfacing_bench ( report, made, "" ) )
		return;

	build_write ( made.root, "stone.material", "lathe material 1\npicture \"grain.png\"\ncode \"grain.shade\"\nset worn_data \"worn.png\"\n" );
	build_write ( made.root, "grain.shade", "import \"parts.shade\";\nsurface paint ( surface made, surface_place at ) { return made; }\n" );
	build_write ( made.root, "parts.shade", "float half_of ( float given ) { return given * 0.5; }\n" );
	build_write ( made.root, "worn.png", "a picture" );
	build_write ( made.root, "grain.png", "a picture" );
	build_write ( made.root, "camo.material", "lathe material 1\npicture \"live:pond\"\ncover \"mask.png\"\n" );
	build_write ( made.root, "mask.png", "a picture" );
	build_write ( made.root, "star.png", "a picture" );
	build_write ( made.root, "pond.shade", "import \"rings.shade\";\nfloat4 live ( float4 before, live_place at ) { return before + ringed ( ); }\n" );
	build_write ( made.root, "rings.shade", "float ringed ( ) { return 0.1; }\n" );
	build_write ( made.root, "dim.shade", "import \"more.shade\";\nfloat3 filter ( float3 color, filter_place at ) { return color * dimmed ( ); }\n" );
	build_write ( made.root, "more.shade", "float dimmed ( ) { return 0.5; }\n" );
	build_write ( made.root, "haze.wires", "lathe wires 1\n@1 filter 0 0\n@1 color from @2\n@2 part 0 0\n@2 file \"half.wires\"\n" );
	build_write ( made.root, "half.wires", "lathe wires 1\n@1 output 0 0\n@1 name \"out\"\n@1 value 0.5\n" );
	asked.content = made.root;
	asked.out = stock::path_join ( made.folder, "out" );
	asked.name = stock::text ( "Wet" );

	bool shipped = os::folder_ready ( asked.out ) && ship::ship_files ( asked, stock::text ( "lathe scene 1\n@1 entity\n@1 material_3d.file \"wet.material\"\n@1 finish_3d.paint \"camo.material\"\n@1 finish_3d.sticker_2 \"star.png\"\n@1 filter_3d.file \"dim.shade\"\n@2 entity\n@2 filter_3d.file \"haze.wires\"\n@2 live_picture.file \"pond.shade\"\n" ), result ) && ship::ship_pack ( asked, result ) && ship::player_mount ( asked.out, asked.name, why );

	report.expect ( shipped, result.problem.empty ( ) ? why.get ( ) : result.problem.get ( ) );

	for ( const char* file : wanted )
		report.expect ( content::mounting_exists ( stock::path_join ( asked.out, file ) ), file );

	content::mounting_drop ( asked.out );
	mixing_bench_close ( made );

}

void tests::surfacing_finds_files_beside_the_project ( check& report ) {

	mixing_bench made;

	if ( !surfacing_bench ( report, made, "art/wall.material" ) )
		return;

	build_write ( made.root, "art/wall.material", "lathe material 1\nrough 0.75\n" );
	made.game.folder = stock::path_join ( made.root, "project" );
	made.game.file = stock::path_join ( made.game.folder, "Bench.lathe" );
	surfacing_show ( made, 1920.0f, 1080.0f );
	report.expect ( surfacing_row ( made, "Rough" ), "a material is found beside the project's own folder, as the scene finds it" );
	workshop::shell_act ( made.made, "material_set path=art/wall.material field=rough value=0.25" );
	report.expect ( !made.made.status_wrong && surfacing_file ( made, "art/wall.material" ).find ( "rough 0.25" ) >= 0, made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::surfacing_tests ( suite& into ) {

	into.add ( "surfacing_actions_edit_the_file_and_undo", surfacing_actions_edit_the_file_and_undo );
	into.add ( "surfacing_starters_are_whole", surfacing_starters_are_whole );
	into.add ( "surfacing_starts_from_the_folder_of_the_game", surfacing_starts_from_the_folder_of_the_game );
	into.add ( "surfacing_actions_refuse_what_would_break_it", surfacing_actions_refuse_what_would_break_it );
	into.add ( "surfacing_view_drags_types_and_clears", surfacing_view_drags_types_and_clears );
	into.add ( "surfacing_view_measures_up", surfacing_view_measures_up );
	into.add ( "surfacing_code_shows_its_values", surfacing_code_shows_its_values );
	into.add ( "surfacing_ships_what_a_material_names", surfacing_ships_what_a_material_names );
	into.add ( "surfacing_finds_files_beside_the_project", surfacing_finds_files_beside_the_project );

}