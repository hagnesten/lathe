#include "tests/turned_tests/turned_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/turning/turning.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"
#include "workshop/browsing/browsing.h"
#include "graphics/turning/turning.h"
#include "image/palette/palette.h"
#include "image/png/png.h"
#include "models/gltf/gltf.h"
#include "models/loading/loading.h"
#include "world/scenes/scenes.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::turned_cube ( const char* material, stock::list < uint8_t >& file ) {

	stock::list < float > positions;
	stock::list < uint16_t > indices;
	const float faces [ 6 ] [ 9 ] = {
		{ 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f },
		{ -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f },
		{ 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
		{ 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f }
	};
	const float corners [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };

	for ( int32_t f = 0; f < 6; f++ ) {

		uint16_t first = static_cast < uint16_t > ( positions.count ( ) / 3 );
		const uint16_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( int32_t c = 0; c < 4; c++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				float middle = k == 1 ? 0.5f : 0.0f;

				positions.push ( middle + faces [ f ] [ k ] * 0.5f + ( faces [ f ] [ 3 + k ] * corners [ c ] [ 0 ] + faces [ f ] [ 6 + k ] * corners [ c ] [ 1 ] ) * 0.5f );

			}

		}

		for ( uint16_t one : order )
			indices.push ( static_cast < uint16_t > ( first + one ) );

	}

	figure_static ( positions, indices, material, file );

}

bool tests::turned_write ( const stock::text& folder, const char* name, const stock::list < uint8_t >& file ) {

	return os::file_replace ( stock::path_join ( folder, name ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

bool tests::turned_draw ( check& report, const stock::text& root, const content::turned_sheet& sheet, turned_pictures& out ) {

	graphics::turning_request asked;
	graphics::turning_frame frame;
	graphics::turning_sheet drawn;
	models::model data;
	stock::list < uint32_t > palette;
	stock::text why;

	asked.root = root;
	asked.model = sheet.model;
	asked.clips = sheet.clips;
	asked.yaws = sheet.yaws;
	asked.pitch = sheet.pitch;
	asked.rate = sheet.rate;
	asked.cell = sheet.cell;
	asked.lit = sheet.lit;

	if ( !report.expect ( workshop::turning_palette ( root, sheet, palette, why ) && graphics::turning_load ( asked, data, why ) && graphics::turning_fit ( data, asked, frame, why ), why.empty ( ) ? "the model is read and fitted" : why.get ( ) ) )
		return false;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn_fine = graphics::turning_draw ( on, asked, frame, drawn, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn_fine, why.empty ( ) ? "the sheet is drawn on the reference renderer" : why.get ( ) ) )
		return false;

	workshop::turning_finish ( sheet, drawn, palette, out.color, out.normals, out.depth );

	return true;

}

uint64_t tests::turned_hash ( const image::picture& made ) {

	return stock::hash_bytes ( made.pixels, made.bytes ( ) );

}

const uint8_t* tests::turned_pixel ( const image::picture& made, int32_t x, int32_t y ) {

	return made.pixels + ( static_cast < int64_t > ( y ) * made.width + x ) * 4;

}

void tests::turned_sheets_read_back_what_they_write ( check& report ) {

	content::turned_sheet sheet;
	content::turned_sheet back;
	content::turned_row row;
	stock::text why;

	sheet.model = stock::text ( "art/hero.glb" );
	sheet.clips.push ( stock::text ( "Walk" ) );
	sheet.clips.push ( stock::text ( "Run Fast" ) );
	sheet.yaws.push ( 0.0f );
	sheet.yaws.push ( 90.0f );
	sheet.pitch = 30.0f;
	sheet.rate = 8.0f;
	sheet.cell = 48;
	sheet.lit = false;
	sheet.palette = stock::text ( "#1a1c2c #ef7d57" );
	sheet.outline = stock::text ( "#000000" );

	uint64_t settings = content::turned_settings_hash ( sheet );

	sheet.source = 0x0123456789ABCDEFull;
	sheet.settings = settings;
	sheet.columns = 8;
	sheet.rows = 4;
	sheet.pixels = 20.5f;
	sheet.pivot [ 0 ] = 0.5f;
	sheet.pivot [ 1 ] = 0.125f;
	sheet.near = -0.75f;
	sheet.far = 0.5f;
	row.clip = stock::text ( "Run Fast" );
	row.yaw = 90.0f;
	row.frames = 5;
	sheet.made.push ( row );

	stock::text written = content::turned_text ( sheet );
	bool read = content::turned_parse ( written.get ( ), written.size ( ), back, why );

	if ( !report.expect ( read, why.get ( ) ) )
		return;

	report.expect ( back.model == "art/hero.glb" && back.clips.count ( ) == 2 && back.clips [ 1 ] == "Run Fast", "a sheet reads back its model and clips" );
	report.expect ( back.yaws.count ( ) == 2 && back.yaws [ 1 ] == 90.0f && back.pitch == 30.0f && back.rate == 8.0f && back.cell == 48, "its angles, rate and cell" );
	report.expect ( !back.lit && back.palette == sheet.palette && back.outline == sheet.outline, "and its colors" );
	report.expect ( back.source == sheet.source && back.settings == settings, "what a turn found is kept: the hashes" );
	report.expect ( back.columns == 8 && back.rows == 4 && back.pixels == 20.5f && back.pivot [ 1 ] == 0.125f, "the cells, the scale and the pivot" );
	report.expect ( back.near == -0.75f && back.far == 0.5f, "the depth range" );
	report.expect ( back.made.count ( ) == 1 && back.made [ 0 ].clip == "Run Fast" && back.made [ 0 ].frames == 5, "and the rows" );
	report.expect ( content::turned_settings_hash ( back ) == settings, "the settings read back hash the same" );

	back.rate = 12.0f;
	report.expect ( content::turned_settings_hash ( back ) != settings, "and a changed setting hashes differently" );
	report.expect ( !content::turned_parse ( "lathe sheet 1\n", 14, back, why ) && !content::turned_parse ( "lathe turned 1\nrate 12\n", 23, back, why ), "a file of another kind, or a sheet naming no model, is refused" );
	report.expect ( content::turned_output ( stock::text ( "art/hero.turned" ), TURNED_NORMALS ) == "art/hero_normal.png" && content::turned_output ( stock::text ( "art/hero.turned" ), TURNED_COLOR ) == "art/hero.png", "the pictures are named after the sheet" );

}

void tests::turned_palettes_parse_gather_and_hold ( check& report ) {

	stock::list < uint32_t > colors;
	image::picture made;

	report.expect ( image::palette_parse ( "#000000 #FF0000, ff8800", colors ) && colors.count ( ) == 3 && colors [ 1 ] == 0xFF0000u && colors [ 2 ] == 0xFF8800u, "a palette is read from hex colors split by spaces or commas, with or without #" );
	report.expect ( !image::palette_parse ( "#00000", colors ) && !image::palette_parse ( "#0000001", colors ) && !image::palette_parse ( "", colors ), "a short, long or empty color is refused" );

	made.create ( 3, 1, image::layout::RGBA8 );

	const uint8_t pixels [ 12 ] = { 10, 20, 30, 255, 10, 20, 30, 255, 200, 0, 0, 100 };

	stock::bytes_copy ( made.pixels, pixels, 12 );
	report.expect ( image::palette_gather ( made, colors ) && colors.count ( ) == 1 && colors [ 0 ] == 0x0A141Eu, "a palette picture gives each opaque color once" );

	stock::list < uint32_t > two;

	image::palette_parse ( "#000000 #ffffff", two );

	uint8_t gray [ 8 ] = { 127, 127, 127, 255, 128, 128, 128, 255 };

	report.expect ( image::palette_nearest ( two, 127, 127, 127 ) == 0 && image::palette_nearest ( two, 128, 128, 128 ) == 1, "the nearest color wins" );
	image::palette_apply ( two, gray, 2 );
	report.expect ( gray [ 0 ] == 0 && gray [ 4 ] == 255 && image::palette_holds ( two, gray, 2 ), "and applying a palette leaves only its colors" );

	uint8_t middle [ 4 ] = { 0, 128, 0, 255 };
	stock::list < uint32_t > tied;

	image::palette_parse ( "#000000 #00ff00 #000000", tied );
	report.expect ( image::palette_nearest ( tied, 0, 0, 0 ) == 0 && image::palette_holds ( tied, middle, 1 ) == false, "a tie goes to the first color, and a color outside the palette is caught" );

}

void tests::turned_fit_holds_every_frame_and_angle ( check& report ) {

	stock::list < uint8_t > file;
	models::model arm;
	graphics::turning_request asked;
	graphics::turning_frame frame;
	stock::text why;

	figure_arm ( TURNED_TEST_MATERIAL, file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why ), why.get ( ) ) )
		return;

	asked.clips.push ( stock::text ( "Bend" ) );
	asked.yaws.push ( 0.0f );
	asked.yaws.push ( 90.0f );
	asked.yaws.push ( 200.0f );
	asked.pitch = 25.0f;
	asked.rate = 8.0f;
	asked.cell = 24;

	if ( !report.expect ( graphics::turning_fit ( arm, asked, frame, why ), why.get ( ) ) )
		return;

	int32_t frames = static_cast < int32_t > ( stock::ceil ( arm.clips [ models::model_clip_find ( arm, stock::text ( "Bend" ) ) ].length * 8.0f - 0.001f ) );

	report.expect ( frame.rows.count ( ) == 3 && frame.columns == frames && frame.rows [ 1 ].yaw == 90.0f && frame.rows [ 2 ].clip == "Bend", "one row per clip and angle, as many columns as the clip has frames at the rate" );

	bool inside = true;
	stock::list < stock::vector3 > points;
	int32_t clip = models::model_clip_find ( arm, stock::text ( "Bend" ) );

	for ( int32_t k = 0; k < frames; k++ ) {

		graphics::turning_posed ( arm, &arm.clips [ clip ], static_cast < float > ( k ) / 8.0f, points );

		for ( float yaw : asked.yaws ) {

			graphics::turning_basis basis = graphics::turning_view_basis ( yaw, asked.pitch );

			for ( const stock::vector3& point : points ) {

				float x = frame.origin [ 0 ] + stock::dot ( point, basis.right ) * frame.scale;
				float y = frame.origin [ 1 ] - stock::dot ( point, basis.up ) * frame.scale;
				float z = stock::dot ( point, basis.forward );

				inside = inside && x >= TURNING_MARGIN - 0.001f && x <= 24.0f - TURNING_MARGIN + 0.001f && y >= TURNING_MARGIN - 0.501f && y <= 24.0f - TURNING_MARGIN + 0.501f && z >= frame.near - 0.0001f && z <= frame.far + 0.0001f;

			}

		}

	}

	report.expect ( inside, "every point of every frame from every angle lands inside its cell and the depth range" );
	report.expect ( frame.origin [ 0 ] == 12.0f && frame.origin [ 1 ] == stock::round ( frame.origin [ 1 ] ), "the model's origin, the sprite's pivot, sits on whole pixels in the middle of the cell" );

	asked.clips.clear ( );
	asked.clips.push ( stock::text ( "Nowhere" ) );
	report.expect ( !graphics::turning_fit ( arm, asked, frame, why ) && why.find ( "Nowhere" ) >= 0, "a clip the model lacks is named in the refusal" );

	asked.clips.clear ( );
	asked.cell = 2;
	report.expect ( !graphics::turning_fit ( arm, asked, frame, why ), "and so is a cell too small to draw in" );

}

void tests::turned_cube_gives_fixed_pixels_on_the_reference ( check& report ) {

	stock::text root;
	stock::list < uint8_t > file;
	content::turned_sheet sheet;
	turned_pictures made;

	if ( !report.expect ( os::folder_temp_make ( "lathe-turned", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	turned_cube ( TURNED_TEST_MATERIAL, file );
	turned_write ( root, "cube.glb", file );
	sheet.model = stock::text ( "cube.glb" );
	sheet.yaws.push ( 0.0f );
	sheet.yaws.push ( 45.0f );
	sheet.pitch = 20.0f;
	sheet.cell = 16;

	bool drawn = turned_draw ( report, root, sheet, made );

	os::folder_remove_tree ( root );

	if ( !drawn )
		return;

	report.expect ( made.color.width == 16 && made.color.height == 32 && made.normals.width == 16 && made.depth.height == 32, "a model with no clips is one frame a row, a row for each of two angles" );

	const uint8_t* top = turned_pixel ( made.normals, 8, 4 );
	const uint8_t* front = turned_pixel ( made.normals, 8, 12 );
	const uint8_t* corner = turned_pixel ( made.normals, 0, 0 );
	stock::writer said;

	said.add ( "from the front, a pixel near the top shows the lid facing up, " ).number ( top [ 0 ] ).letter ( ' ' ).number ( top [ 1 ] ).letter ( ' ' ).number ( top [ 2 ] ).add ( ", and one lower the face looking out, " ).number ( front [ 0 ] ).letter ( ' ' ).number ( front [ 1 ] ).letter ( ' ' ).number ( front [ 2 ] );
	report.expect ( top [ 3 ] == 255 && front [ 3 ] == 255 && top [ 1 ] > 200 && front [ 2 ] > 220 && front [ 1 ] < 110 && stock::abs ( static_cast < int32_t > ( front [ 0 ] ) - 128 ) <= 2 && corner [ 3 ] == 0, said.get ( ) );

	const uint8_t* left = turned_pixel ( made.normals, 4, 24 );
	const uint8_t* right = turned_pixel ( made.normals, 11, 24 );

	said = stock::writer ( );
	said.add ( "turned 45 degrees the two sides face left and right, " ).number ( left [ 0 ] ).add ( " and " ).number ( right [ 0 ] );
	report.expect ( left [ 3 ] == 255 && right [ 3 ] == 255 && left [ 0 ] < 100 && right [ 0 ] > 156, said.get ( ) );

	const uint8_t* near = turned_pixel ( made.depth, 8, 26 );
	const uint8_t* far = turned_pixel ( made.depth, 8, 18 );
	const uint8_t* lit = turned_pixel ( made.color, 4, 24 );
	const uint8_t* shaded = turned_pixel ( made.color, 11, 24 );

	said = stock::writer ( );
	said.add ( "the near corner is nearer than the lid's far edge, " ).number ( near [ 0 ] ).add ( " against " ).number ( far [ 0 ] ).add ( ", and the side toward the light is brighter, " ).number ( lit [ 0 ] ).add ( " against " ).number ( shaded [ 0 ] );
	report.expect ( near [ 0 ] < far [ 0 ] && lit [ 0 ] > shaded [ 0 ], said.get ( ) );

	uint64_t hashes [ 3 ] = { turned_hash ( made.color ), turned_hash ( made.normals ), turned_hash ( made.depth ) };

	said = stock::writer ( );
	said.add ( "the cube turned at 16 pixels gives the pixels this test fixes for every system and build, got 0x" ).hex ( hashes [ 0 ], 16 ).add ( ", 0x" ).hex ( hashes [ 1 ], 16 ).add ( " and 0x" ).hex ( hashes [ 2 ], 16 );
	report.expect ( hashes [ 0 ] == TURNED_TEST_COLOR && hashes [ 1 ] == TURNED_TEST_NORMALS && hashes [ 2 ] == TURNED_TEST_DEPTH, said.get ( ) );

}

void tests::turned_palette_is_honored_exactly ( check& report ) {

	stock::text root;
	stock::list < uint8_t > file;
	content::turned_sheet sheet;
	turned_pictures plain;
	turned_pictures held;
	stock::list < uint32_t > colors;

	if ( !report.expect ( os::folder_temp_make ( "lathe-turned", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	figure_arm ( TURNED_TEST_MATERIAL, file );
	turned_write ( root, "arm.glb", file );
	sheet.model = stock::text ( "arm.glb" );
	sheet.clips.push ( stock::text ( "Bend" ) );
	sheet.yaws.push ( 30.0f );
	sheet.rate = 4.0f;
	sheet.cell = 20;

	bool drawn = turned_draw ( report, root, sheet, plain );

	sheet.palette = stock::text ( "#1a1c2c #5d275d #b13e53 #ef7d57 #ffcd75" );
	sheet.outline = stock::text ( "#1a1c2c" );
	drawn = drawn && turned_draw ( report, root, sheet, held );
	os::folder_remove_tree ( root );

	if ( !drawn )
		return;

	int64_t pixels = static_cast < int64_t > ( held.color.width ) * held.color.height;
	int32_t before = 0;
	int32_t after = 0;
	int32_t inked = 0;

	for ( int64_t i = 0; i < pixels; i++ ) {

		before += plain.color.pixels [ i * 4 + 3 ] != 0 ? 1 : 0;
		after += held.color.pixels [ i * 4 + 3 ] != 0 ? 1 : 0;
		inked += held.color.pixels [ i * 4 + 3 ] != 0 && plain.color.pixels [ i * 4 + 3 ] == 0 && held.color.pixels [ i * 4 ] == 0x1A && held.color.pixels [ i * 4 + 1 ] == 0x1C && held.color.pixels [ i * 4 + 2 ] == 0x2C ? 1 : 0;

	}

	image::palette_parse ( sheet.palette.get ( ), colors );

	stock::writer said;

	said.add ( "every pixel of the bent arm's frames is one of the five colors or clear; the outline adds " ).number ( after - before ).add ( " pixels round " ).number ( before ).add ( ", all in its color" );
	report.expect ( image::palette_holds ( colors, held.color.pixels, pixels ) && !image::palette_holds ( colors, plain.color.pixels, pixels ), said.get ( ) );
	report.expect ( after > before && inked == after - before, said.get ( ) );

	bool flat = true;

	for ( int64_t i = 0; i < pixels; i++ )
		if ( held.color.pixels [ i * 4 + 3 ] != 0 && plain.color.pixels [ i * 4 + 3 ] == 0 )
			flat = flat && held.normals.pixels [ i * 4 ] == TURNING_FLAT_NORMAL && held.normals.pixels [ i * 4 + 2 ] == 255 && held.normals.pixels [ i * 4 + 3 ] == 255;

	report.expect ( flat, "and the outline faces straight out in the normals, so 2D light treats it as flat" );

}

void tests::turned_changes_mark_the_sheet_stale ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < uint8_t > file;
	stock::text game = workshop::browsing_root ( opened );
	stock::text art = stock::path_join ( game, "art" );

	workshop::actions_builtin ( registry );
	at.game = &opened;
	turned_cube ( TURNED_TEST_MATERIAL, file );
	turned_write ( art, "cube.glb", file );

	workshop::action_result made = workshop::actions_command ( registry, at, "turned_make path=art/cube.turned model=art/cube.glb angles=\"0 90\" cell=8 processor=true" );

	report.expect ( made.fine && os::file_exists ( stock::path_join ( art, "cube.png" ) ) && os::file_exists ( stock::path_join ( art, "cube_normal.png" ) ) && os::file_exists ( stock::path_join ( art, "cube_depth.png" ) ) && os::file_exists ( stock::path_join ( art, "cube.turned" ) ), made.fine ? "turned_make writes the color, normals and depth beside the sheet" : made.message.get ( ) );

	workshop::action_result checked = workshop::actions_command ( registry, at, "turned_check path=art/cube.turned" );

	report.expect ( checked.fine && checked.value == "fresh", checked.message.get ( ) );

	turned_cube ( TURNED_TEST_OTHER, file );
	turned_write ( art, "cube.glb", file );
	checked = workshop::actions_command ( registry, at, "turned_check path=art/cube.turned" );
	report.expect ( checked.value == "stale" && checked.message.find ( "model" ) >= 0, stock::text ( stock::writer ( ).add ( "a changed model marks it out of date: " ).add ( checked.message ).get ( ) ).get ( ) );

	stock::list < uint8_t > before;
	stock::list < uint8_t > after;

	os::file_load ( stock::path_join ( art, "cube.png" ), before );

	workshop::action_result again = workshop::actions_command ( registry, at, "turned_update path=art/cube.turned processor=true" );

	os::file_load ( stock::path_join ( art, "cube.png" ), after );
	checked = workshop::actions_command ( registry, at, "turned_check path=art/cube.turned" );
	report.expect ( again.fine && checked.value == "fresh" && !( before.count ( ) == after.count ( ) && stock::bytes_equal ( before.data ( ), after.data ( ), before.count ( ) ) ), again.fine ? "turned_update turns it again, in the model's new color, and it is up to date" : again.message.get ( ) );

	content::turned_sheet sheet;

	content::turned_load ( stock::path_join ( art, "cube.turned" ), sheet, why );
	sheet.clips.push ( stock::text ( "Wave" ) );
	content::turned_save ( stock::path_join ( art, "cube.turned" ), sheet, why );
	checked = workshop::actions_command ( registry, at, "turned_check path=art/cube.turned" );
	report.expect ( checked.value == "stale" && checked.message.find ( "settings" ) >= 0, stock::text ( stock::writer ( ).add ( "a changed clip list marks it out of date: " ).add ( checked.message ).get ( ) ).get ( ) );

	again = workshop::actions_command ( registry, at, "turned_update processor=true" );
	report.expect ( !again.fine && again.message.find ( "Wave" ) >= 0, "turning it again names the clip the model lacks" );

	sheet.clips.clear ( );
	content::turned_save ( stock::path_join ( art, "cube.turned" ), sheet, why );
	workshop::actions_command ( registry, at, "turned_update path=art/cube.turned processor=true" );
	os::file_remove ( stock::path_join ( art, "cube_depth.png" ) );
	checked = workshop::actions_command ( registry, at, "turned_check" );
	report.expect ( checked.value == "1" && checked.message.find ( "cube_depth.png is missing" ) >= 0, checked.message.get ( ) );

	again = workshop::actions_command ( registry, at, "turned_update processor=true" );
	checked = workshop::actions_command ( registry, at, "turned_check" );
	report.expect ( again.fine && again.value == "1" && checked.value == "0", "turned_update with no path turns every sheet that is out of date, and only those" );
	report.expect ( !workshop::actions_command ( registry, at, "turned_make path=art/cube.png model=art/cube.glb processor=true" ).fine, "a sheet's path ends in .turned" );

	os::folder_remove_tree ( root );

}

void tests::turned_side_files_mark_the_sheet_stale ( check& report ) {

	const char* gltf = "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"uri\": \"shape%20data.bin\", \"byteLength\": 4 }, { \"uri\": \"data:application/octet-stream;base64,AAAA\" } ], \"images\": [ { \"uri\": \"skins/paint.png\" }, { \"uri\": \"../outside.png\" } ] }";
	const char* sides [ 5 ] [ 2 ] = { { "crate.gltf", "shape data.bin" }, { "crate.gltf", "skins/paint.png" }, { "crate.obj", "crate.mtl" }, { "crate.obj", "skins/paint.png" }, { "crate.tree?level=2", "crate.tree" } };
	stock::list < stock::text > found;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "turned_sides", root ) == os::file_error::NONE, "a folder for the test" ) )
		return;

	stock::text models = stock::path_join ( root, "art/models" );

	os::folder_create ( stock::path_join ( models, "skins" ) );
	build_write ( models, "crate.gltf", gltf );
	build_write ( models, "crate.obj", "mtllib crate.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl wood\nf 1 2 3\n" );
	build_write ( models, "crate.mtl", "newmtl wood\nmap_Kd skins/paint.png\n" );
	build_write ( models, "crate.tree", "seed 1\n" );
	build_write ( models, "shape data.bin", "one" );
	build_write ( models, "skins/paint.png", "one" );

	models::loading_side_files ( stock::path_join ( models, "crate.gltf" ), found );
	report.expect ( found.count ( ) == 2 && found [ 0 ] == "shape data.bin" && found [ 1 ] == "skins/paint.png", "a glTF lists its buffer and picture by their real names, and nothing outside its folder" );

	for ( const auto& one : sides ) {

		content::turned_sheet sheet;
		stock::text side = stock::path_join ( models, one [ 1 ] );
		stock::list < uint8_t > before;
		const uint8_t other [ 5 ] = { 'o', 't', 'h', 'e', 'r' };

		sheet.model = stock::path_join ( "art/models", one [ 0 ] );
		sheet.columns = 1;
		sheet.settings = content::turned_settings_hash ( sheet );
		sheet.source = content::turned_source_hash ( root, sheet );
		report.expect ( content::turned_source_hash ( root, sheet ) == sheet.source, "the same files give the same mark" );
		os::file_load ( side, before );
		os::file_replace ( side, other, sizeof ( other ) );
		report.expect ( content::turned_stale ( root, "art/crate.turned", sheet, why ) && why.find ( "model" ) >= 0, stock::writer ( ).add ( "a change to " ).add ( one [ 1 ] ).add ( " alone marks the sprites of " ).add ( one [ 0 ] ).add ( " out of date" ).take ( ).get ( ) );
		os::file_replace ( side, before.data ( ), before.count ( ) );

	}

}

void tests::turned_use_sets_up_a_sprite_and_flipbook ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < uint8_t > file;
	stock::text art = stock::path_join ( workshop::browsing_root ( opened ), "art" );

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &opened;
	figure_arm ( TURNED_TEST_MATERIAL, file );
	turned_write ( art, "arm.glb", file );

	workshop::action_result made = workshop::actions_command ( registry, at, "turned_make path=art/arm.turned model=art/arm.glb clips=Bend angles=\"0 180\" rate=6 cell=12 processor=true" );

	if ( !report.expect ( made.fine, made.message.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	content::turned_sheet sheet;

	content::turned_load ( stock::path_join ( art, "arm.turned" ), sheet, why );

	uint64_t hero = workshop::journal_create ( bench.doc );
	int32_t steps = bench.doc.at;
	workshop::action_result used = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "turned_use id=@" ).natural ( hero ).add ( " path=art/arm.turned row=1" ).get ( ) ).get ( ) );
	stock::text written = journal_text ( bench );
	stock::writer first;

	first.add ( "flipbook.first " ).number ( sheet.columns );

	report.expect ( used.fine && bench.doc.at == steps + 1, used.fine ? "turned_use is one step" : used.message.get ( ) );
	report.expect ( written.find ( "sprite_2d.picture \"art/arm.png\"" ) >= 0 && written.find ( "sprite_2d.normals \"art/arm_normal.png\"" ) >= 0 && written.find ( first.get ( ) ) >= 0 && written.find ( "flipbook.rate 6" ) >= 0, written.get ( ) );

	world::entity one = world::scenes_find ( bench.game, hero );
	lathe::sprite_2d look;
	lathe::flipbook pages;

	if ( one.valid ( ) && world::world_has ( bench.game, one, bench.game.types.sprite_2d ) && world::world_has ( bench.game, one, bench.game.types.flipbook ) ) {

		stock::bytes_copy ( &look, world::world_read ( bench.game, one, bench.game.types.sprite_2d ), sizeof ( look ) );
		stock::bytes_copy ( &pages, world::world_read ( bench.game, one, bench.game.types.flipbook ), sizeof ( pages ) );

	}

	float meters = static_cast < float > ( sheet.cell ) / sheet.pixels;

	report.expect ( look.columns == static_cast < uint32_t > ( sheet.columns ) && look.rows == 2 && stock::abs ( look.size.x - meters ) < 0.001f && stock::abs ( look.pivot.y - sheet.pivot [ 1 ] ) < 0.0001f && pages.count == static_cast < uint32_t > ( sheet.made [ 1 ].frames ) && pages.first == static_cast < uint32_t > ( sheet.columns ), "the sprite shows the sheet at the model's size with its pivot on the model's origin, and the flipbook plays the second row" );
	report.expect ( !workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "turned_use id=@" ).natural ( hero ).add ( " path=art/arm.turned row=2" ).get ( ) ).get ( ) ).fine, "a row past the sheet is refused" );

	lathe::depth_3d deep;

	report.expect ( written.find ( "depth_3d" ) < 0, "a sprite in the 2D canvas takes no depth" );
	workshop::journal_add ( bench.doc, hero, "flat_3d" );
	workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "turned_use id=@" ).natural ( hero ).add ( " path=art/arm.turned row=1" ).get ( ) ).get ( ) );
	one = world::scenes_find ( bench.game, hero );

	if ( report.expect ( world::world_has ( bench.game, one, bench.game.types.depth_3d ) && journal_text ( bench ).find ( "depth_3d.picture \"art/arm_depth.png\"" ) >= 0, "a flat takes the sheet's depth picture" ) )
		stock::bytes_copy ( &deep, world::world_read ( bench.game, one, bench.game.types.depth_3d ), sizeof ( deep ) );

	report.expect ( stock::abs ( deep.near - sheet.near ) < 0.0001f && stock::abs ( deep.far - sheet.far ) < 0.0001f, "over the sheet's own range from the model's origin" );

	os::folder_remove_tree ( root );

}

void tests::turned_view_turns_and_shows_the_sheet ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	stock::list < uint8_t > file;
	stock::text art = stock::path_join ( workshop::browsing_root ( opened ), "art" );

	shell_bench_start ( bench );
	at.game = &opened;
	turned_cube ( TURNED_TEST_MATERIAL, file );
	turned_write ( art, "cube.glb", file );
	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=turned" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Turned Sprites" ) != nullptr && shell_node ( made, gui::node_kind::TEXT, "Model" ) != nullptr, "the Turned Sprites tab shows its fields" );

	made.turning.path = stock::text ( "art/cube.turned" );
	made.turning.model = stock::text ( "art/cube.glb" );
	made.turning.cell = stock::text ( "8" );
	made.turning.processor = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Turn" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	bool fresh = false;

	for ( const gui::node& one : made.ui.nodes )
		fresh = fresh || ( one.kind == gui::node_kind::TEXT && one.words.starts ( "Up to date" ) );

	report.expect ( os::file_exists ( stock::path_join ( art, "cube.png" ) ) && fresh, "Turn makes the sheet and the view says it is up to date" );
	bool row = false;
	bool normals = false;

	for ( const gui::node& one : made.ui.nodes ) {

		row = row || ( one.words.starts ( "At rest from 0" ) && one.words.ends ( "degrees, 1 frame" ) );
		normals = normals || one.words == "Normals";

	}

	report.expect ( row && normals, "and lists its rows, with the color, normals and depth to look at" );

	made.turning.browse = stock::text ( );
	shell_click ( made, gui::node_kind::BUTTON, "Browse..." );
	report.expect ( made.turning.browse == "sheet", "a path has a Browse button for the system's file dialog" );

	made.turning.path = stock::text ( );
	made.turning.model = stock::text ( );
	made.turning.cell = stock::text ( "64" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	workshop::shell_act ( made, "turned_open path=art/cube.turned" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.turning.model == "art/cube.glb" && made.turning.cell == "8" && made.turning.exists, "turned_open shows a sheet with its settings in the fields" );

	os::folder_remove_tree ( root );

}

void tests::turned_tests ( suite& into ) {

	into.add ( "turned_sheets_read_back_what_they_write", turned_sheets_read_back_what_they_write );
	into.add ( "turned_palettes_parse_gather_and_hold", turned_palettes_parse_gather_and_hold );
	into.add ( "turned_fit_holds_every_frame_and_angle", turned_fit_holds_every_frame_and_angle );
	into.add ( "turned_cube_gives_fixed_pixels_on_the_reference", turned_cube_gives_fixed_pixels_on_the_reference );
	into.add ( "turned_palette_is_honored_exactly", turned_palette_is_honored_exactly );
	into.add ( "turned_changes_mark_the_sheet_stale", turned_changes_mark_the_sheet_stale );
	into.add ( "turned_side_files_mark_the_sheet_stale", turned_side_files_mark_the_sheet_stale );
	into.add ( "turned_use_sets_up_a_sprite_and_flipbook", turned_use_sets_up_a_sprite_and_flipbook );
	into.add ( "turned_view_turns_and_shows_the_sheet", turned_view_turns_and_shows_the_sheet );

}