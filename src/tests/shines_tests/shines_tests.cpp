#include "tests/shines_tests/shines_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/shines/shines.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/finding/finding.h"
#include "workshop/lampwork/lampwork.h"
#include "workshop/project/project.h"
#include "workshop/targeting/targeting.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"

tests::shines_stage::~shines_stage ( ) {

	if ( !light.root.empty ( ) )
		os::folder_remove_tree ( light.root );

}

bool tests::shines_start ( check& report, shines_stage& made ) {

	made.light.lamp.center [ 0 ] = 8.0f;
	made.light.lamp.center [ 1 ] = 16.0f;
	made.light.lamp.radius = 60.0f;
	made.light.ambient = 0.0f;

	return report.expect ( os::folder_temp_make ( "lathe-shines", made.light.root ) == os::file_error::NONE, "a temporary folder is made" );

}

bool tests::shines_write ( const lighting_stage& stage, const char* words ) {

	return os::file_replace ( stock::path_join ( stage.root, stock::text ( SHINES_TEST_FILE ) ), words, stock::length ( words ) ) == os::file_error::NONE;

}

bool tests::shines_change_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	shines_change& change = *static_cast < shines_change* > ( given );

	if ( change.frame == 1 && shines_write ( *change.stage, change.words ) )
		change.heard = graphics::canvas_reload ( paint, stock::path_normalize ( stock::path_join ( change.stage->root, stock::text ( SHINES_TEST_FILE ) ) ) );

	change.frame++;

	return lighting_stage_fill ( paint, list, change.stage );

}

bool tests::shines_draw_change ( check& report, shines_change& change, stock::list < uint8_t >& pixels ) {

	gpu::device on = reference_device_open ( report );
	stock::text why;

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn = graphics::offscreen_draw ( on, LIGHTING_TESTS_SIZE, LIGHTING_TESTS_SIZE, nullptr, shines_change_fill, &change, pixels, why, 3 );

	gpu::device_close ( on );

	return report.expect ( drawn && change.heard > 0, why.empty ( ) ? "changed light code is heard of" : why.get ( ) );

}

void tests::shines_plain_code_looks_as_without ( check& report ) {

	shines_stage made;
	const graphics::flat_light_kind kinds [ 4 ] = { graphics::flat_light_kind::POINT, graphics::flat_light_kind::SPOT, graphics::flat_light_kind::AREA, graphics::flat_light_kind::SUN };
	const char* names [ 4 ] = { "a point light", "a spot light", "an area light", "a sun" };

	if ( !shines_start ( report, made ) )
		return;

	made.light.lamp.radius = 20.0f;
	made.light.lamp.shadows = true;
	made.light.lamp.soft = 1.0f;
	made.light.lamp.inner = 0.9f;
	made.light.lamp.outer = 0.6f;
	made.light.lamp.half [ 0 ] = 2.0f;
	made.light.lamp.half [ 1 ] = 1.0f;
	lighting_box ( made.light, 14.0f, 13.0f, 17.0f, 18.0f );
	shines_write ( made.light, workshop::lampwork_starter );

	for ( int32_t k = 0; k < 4; k++ ) {

		stock::list < uint8_t > without;
		stock::list < uint8_t > with;
		int32_t differs = 0;

		made.light.lamp.kind = kinds [ k ];
		made.light.lamp.code = nullptr;

		if ( !lighting_stage_draw ( report, made.light, without ) )
			return;

		made.light.lamp.code = SHINES_TEST_FILE;

		if ( !lighting_stage_draw ( report, made.light, with ) )
			return;

		for ( int32_t i = 0; i < with.count ( ); i++ )
			differs += with [ i ] == without [ i ] ? 0 : 1;

		report.expect ( differs == 0 && lighting_red ( with, 10, 16 ) > 60, stock::writer ( ).add ( names [ k ] ).add ( " looks the same with the code a new file starts from, but for " ).number ( differs ).add ( " numbers" ).get ( ) );

	}

}

void tests::shines_code_says_how_light_falls_off ( check& report ) {

	shines_stage made;
	stock::list < uint8_t > pixels;

	if ( !shines_start ( report, made ) )
		return;

	made.light.lamp.radius = 6.0f;
	made.light.lamp.center [ 0 ] = 16.0f;
	made.light.lamp.code = SHINES_TEST_FILE;
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\treturn at.color * step ( at.far, at.reach * 0.5 );\n}\n" );

	if ( !lighting_stage_draw ( report, made.light, pixels ) )
		return;

	report.expect ( lighting_red ( pixels, 16, 16 ) == 255 && lighting_red ( pixels, 18, 16 ) == 255, "light can stay full up to half its reach" );
	report.expect ( lighting_red ( pixels, 20, 16 ) == 0 && lighting_red ( pixels, 11, 16 ) == 0, "and end there at once" );
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\treturn at.color;\n}\n" );

	if ( !lighting_stage_draw ( report, made.light, pixels ) )
		return;

	report.expect ( lighting_red ( pixels, 11, 11 ) == 255 && lighting_red ( pixels, 20, 20 ) == 255, "it may fill the whole square its reach covers, corners too" );
	report.expect ( lighting_red ( pixels, 8, 16 ) == 0 && lighting_red ( pixels, 16, 24 ) == 0, "but nothing past it" );

}

void tests::shines_code_says_how_shadows_look ( check& report ) {

	shines_stage made;
	stock::list < uint8_t > pixels;

	if ( !shines_start ( report, made ) )
		return;

	made.light.lamp.code = SHINES_TEST_FILE;
	lighting_box ( made.light, 16.0f, 13.0f, 18.0f, 19.0f );
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\treturn at.color;\n}\n\nfloat3 shadow ( float3 light, float open, light_place at ) {\n\treturn light * lerp ( 0.5, 1.0, open );\n}\n" );
	made.light.lamp.shadows = true;

	if ( !lighting_stage_draw ( report, made.light, pixels ) )
		return;

	report.expect ( lighting_red ( pixels, 12, 16 ) == 255 && lighting_red ( pixels, 28, 28 ) == 255, "in the open the light is full" );
	report.expect ( stock::abs ( lighting_red ( pixels, 22, 16 ) - 128 ) <= 1, "and behind the wall half of it is left, as the code says" );
	made.light.lamp.shadows = false;

	if ( !lighting_stage_draw ( report, made.light, pixels ) )
		return;

	report.expect ( lighting_red ( pixels, 22, 16 ) == 255, "a light without shadows does not ask for them" );

}

void tests::shines_code_knows_the_place ( check& report ) {

	shines_stage made;
	stock::list < uint8_t > pixels;

	if ( !shines_start ( report, made ) )
		return;

	made.light.lamp.code = SHINES_TEST_FILE;
	made.light.lamp.unit = 0.5f;
	made.light.lamp.across [ 0 ] = 100.0f;
	made.light.lamp.across [ 1 ] = 50.0f;
	made.light.lamp.own [ 0 ] = 110.0f;
	made.light.lamp.time = 3.0f;
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\treturn at.color * step ( at.own.x, at.world.x ) * step ( 42.0, at.world.y ) * step ( 2.5, at.time ) * step ( abs ( at.center.x - 104.0 ) + abs ( at.center.y - 42.0 ), 0.01 );\n}\n" );

	if ( !lighting_stage_draw ( report, made.light, pixels ) )
		return;

	report.expect ( lighting_red ( pixels, 21, 10 ) == 255 && lighting_red ( pixels, 18, 10 ) == 0, "the place is where the pixel is in the scene, to the right of the light's own number" );
	report.expect ( lighting_red ( pixels, 21, 14 ) == 255 && lighting_red ( pixels, 21, 18 ) == 0, "and counts upward" );
	made.light.lamp.time = 1.0f;

	if ( lighting_stage_draw ( report, made.light, pixels ) )
		report.expect ( lighting_red ( pixels, 21, 10 ) == 0, "the time is the game's" );

	made.light.lamp.direction [ 0 ] = 0.0f;
	made.light.lamp.direction [ 1 ] = -1.0f;
	made.light.lamp.center [ 0 ] = 16.0f;
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\treturn at.color * step ( 0.5, at.off.x ) * step ( 0.5, at.off.y );\n}\n" );

	if ( lighting_stage_draw ( report, made.light, pixels ) )
		report.expect ( lighting_red ( pixels, 10, 10 ) == 255 && lighting_red ( pixels, 22, 10 ) == 0 && lighting_red ( pixels, 10, 22 ) == 0, "a light turned to shine up has its left on the left, and the way it shines is up" );

}

void tests::shines_place_comes_from_the_world ( check& report ) {

	world::world game;
	world::store_handle code;
	lathe::light_2d lamp;
	play::drawing_frame frame;

	world::world_start ( game );
	world::store_text_set ( game.data, code, SHINES_TEST_FILE );
	stock::bytes_copy ( &lamp.code, &code, 8 );
	lamp.own = { 1.0f, 2.0f, 3.0f, 4.0f };
	frame.x = 7.0;
	frame.y = -3.0;
	frame.scale = 10.0f;
	frame.left = 20.0f;
	frame.top = 30.0f;
	frame.width = 200.0f;
	frame.height = 100.0f;

	graphics::flat_light made = play::drawing_light_2d ( game, drawing_entity ( game, 2.0, 1.0, 0.0 ), frame, lamp );

	report.expect ( made.code && stock::equal ( made.code, SHINES_TEST_FILE ) && made.own [ 0 ] == 1.0f && made.own [ 3 ] == 4.0f, "the code and the four numbers go with the light" );
	report.expect ( stock::abs ( made.across [ 0 ] + made.center [ 0 ] * made.unit - 2.0f ) < 0.0001f && stock::abs ( made.across [ 1 ] - made.center [ 1 ] * made.unit - 1.0f ) < 0.0001f, "and the light's own pixel leads back to where it stands" );

}

void tests::shines_follow_a_changed_file ( check& report ) {

	shines_stage made;
	stock::list < uint8_t > pixels;
	shines_change change;

	if ( !shines_start ( report, made ) )
		return;

	made.light.lamp.code = SHINES_TEST_FILE;
	change.stage = &made.light;
	change.words = "float3 shine ( float3 light, light_place at ) {\n\treturn at.color * 0.5;\n}\n";
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\treturn at.color;\n}\n" );

	if ( shines_draw_change ( report, change, pixels ) )
		report.expect ( stock::abs ( lighting_red ( pixels, 16, 16 ) - 128 ) <= 1, "saved code changes the light at once" );

	change.frame = 0;
	change.heard = 0;
	change.words = "float3 shine ( float3 light, light_place at ) {\n\treturn nothing;\n}\n";

	if ( shines_draw_change ( report, change, pixels ) )
		report.expect ( stock::abs ( lighting_red ( pixels, 16, 16 ) - 128 ) <= 1, "and with a mistake in it the last code that worked still lights" );

}

void tests::shines_mistakes_are_named ( check& report ) {

	shines_stage made;
	graphics::shine_program read;
	workshop::lamp_check kept;
	stock::list < uint8_t > pixels;

	if ( !shines_start ( report, made ) )
		return;

	report.expect ( !graphics::shines_compile ( made.light.root, SHINES_TEST_FILE, read ) && read.read.problem.find ( SHINES_TEST_FILE ) >= 0, read.read.problem.get ( ) );
	shines_write ( made.light, "float3 glow ( float3 light ) {\n\treturn light;\n}\n" );
	report.expect ( !graphics::shines_compile ( made.light.root, SHINES_TEST_FILE, read ) && read.read.problem == "lamp.shade has neither a shine nor a shadow function", read.read.problem.get ( ) );
	shines_write ( made.light, "[material] uniform knobs { float high; }\n\nfloat3 shine ( float3 light, light_place at ) {\n\treturn light * knobs.high;\n}\n" );
	report.expect ( !graphics::shines_compile ( made.light.root, SHINES_TEST_FILE, read ) && read.read.problem.find ( "knobs" ) >= 0, read.read.problem.get ( ) );
	shines_write ( made.light, "float3 shine ( float3 light, light_place at ) {\n\n\treturn nothing;\n}\n" );
	report.expect ( !graphics::shines_compile ( made.light.root, SHINES_TEST_FILE, read ) && read.read.problem.find ( "lamp.shade, line 3: " ) == 0, read.read.problem.get ( ) );
	report.expect ( workshop::lampwork_problem ( kept, made.light.root, SHINES_TEST_FILE ) == read.read.problem, "the inspector says the same" );
	made.light.lamp.code = SHINES_TEST_FILE;

	if ( lighting_stage_draw ( report, made.light, pixels ) )
		report.expect ( lighting_red ( pixels, 8, 16 ) > 200, "a light whose code never worked shines as it would without" );

	shines_write ( made.light, workshop::lampwork_starter );
	kept.stamp = 0;
	report.expect ( workshop::lampwork_problem ( kept, made.light.root, SHINES_TEST_FILE ).empty ( ), "and mended, nothing is wrong" );

}

void tests::shines_graphs_are_refused ( check& report ) {

	const char* graph = "lathe wires 1\n@1 filter 600 0\n@2 seen 0 0\n@1 color @2 color\n";
	shines_stage made;
	graphics::shine_program read;
	workshop::lamp_check kept;
	stock::list < uint8_t > pixels;

	if ( !shines_start ( report, made ) )
		return;

	os::file_replace ( stock::path_join ( made.light.root, stock::text ( "lamp.wires" ) ), graph, stock::length ( graph ) );
	report.expect ( !graphics::shines_compile ( made.light.root, "lamp.wires", read ) && read.read.problem == "lamp.wires is not a .shade file, and light code cannot be a graph", read.read.problem.get ( ) );
	report.expect ( workshop::lampwork_problem ( kept, made.light.root, "lamp.wires" ) == read.read.problem, "the inspector says the same" );
	made.light.lamp.code = "lamp.wires";

	if ( lighting_stage_draw ( report, made.light, pixels ) )
		report.expect ( lighting_red ( pixels, 8, 16 ) > 200, "a light that names a graph shines as it would without" );

}

void tests::shines_action_writes_a_file ( check& report ) {

	shines_stage made;
	journal_bench doc;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	graphics::shine_program read;
	lathe::light_2d lamp;

	if ( !shines_start ( report, made ) )
		return;

	os::folder_create ( stock::path_join ( made.light.root, stock::text ( "project" ) ) );
	game.file = stock::path_join ( made.light.root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	journal_bench_start ( doc );
	workshop::actions_builtin ( registry );
	at.doc = &doc.doc;
	at.game = &game;

	uint64_t id = workshop::journal_create ( doc.doc );
	stock::text command = stock::writer ( ).add ( "light_code id=@" ).natural ( id ).take ( );

	report.expect ( !workshop::actions_command ( registry, at, command.get ( ) ).fine, "an entity without a 2D light gets no code" );
	workshop::journal_set ( doc.doc, id, "light_2d.kind", "0" );

	workshop::action_result first = workshop::actions_command ( registry, at, command.get ( ) );

	world::cells_read ( doc.game, world::scenes_find ( doc.game, id ), doc.game.types.light_2d, lamp );
	report.expect ( first.fine && stock::equal ( world::cells_text ( doc.game, lamp.code ), "shaders/light.shade" ), first.message.get ( ) );
	report.expect ( graphics::shines_compile ( made.light.root, "shaders/light.shade", read ), "the new file is code a light can use" );

	workshop::action_result second = workshop::actions_command ( registry, at, command.get ( ) );

	world::cells_read ( doc.game, world::scenes_find ( doc.game, id ), doc.game.types.light_2d, lamp );
	report.expect ( second.fine && stock::equal ( world::cells_text ( doc.game, lamp.code ), "shaders/light2.shade" ), "a second one gets the next free name" );
	workshop::journal_undo ( doc.doc );
	world::cells_read ( doc.game, world::scenes_find ( doc.game, id ), doc.game.types.light_2d, lamp );
	report.expect ( stock::equal ( world::cells_text ( doc.game, lamp.code ), "shaders/light.shade" ), "and undo goes back to the first" );
	workshop::journal_set ( doc.doc, id, "light_2d.kind", "1" );
	report.expect ( !workshop::actions_command ( registry, at, command.get ( ) ).fine, "a global light has no place to fall off from" );

}

void tests::shines_picker_offers_code ( check& report ) {

	journal_bench doc;
	workshop::find_target target;
	stock::list < stock::text > files;
	stock::list < workshop::find_hit > hits;
	world::field_record slot;

	journal_bench_start ( doc );

	const world::field_record* field = world::types_field ( doc.game.types, doc.game.types.light_2d, stock::text ( "code" ), slot );

	if ( !report.expect ( field != nullptr, "a 2D light has a code field" ) )
		return;

	files.push ( stock::text ( "shaders/lamp.shade" ) );
	files.push ( stock::text ( "shaders/lamp.wires" ) );
	files.push ( stock::text ( "pictures/lamp.png" ) );
	target.active = true;
	target.kind = TARGETING_FILE;
	target.asset = field->asset;
	workshop::finding_search_for ( nullptr, 0, files, target, "lamp", hits );
	report.expect ( hits.count ( ) == 1 && hits [ 0 ].line == "shaders/lamp.shade", "a light's code is picked among the .shade files, and no graph is offered" );
	report.expect ( stock::equal ( workshop::targeting_asset_name ( field->asset ), "light code file" ), "and is asked for by name" );
	target.asset = TYPES_ASSET_CODE;
	workshop::finding_search_for ( nullptr, 0, files, target, "lamp", hits );
	report.expect ( hits.count ( ) == 2, "a filter still takes both" );
	target.asset = TYPES_ASSET_PICTURE;
	workshop::finding_search_for ( nullptr, 0, files, target, "lamp", hits );
	report.expect ( hits.count ( ) == 1 && hits [ 0 ].line == "pictures/lamp.png", "and a picture field takes neither" );

}

void tests::shines_tests ( suite& into ) {

	into.add ( "shines_plain_code_looks_as_without", shines_plain_code_looks_as_without );
	into.add ( "shines_code_says_how_light_falls_off", shines_code_says_how_light_falls_off );
	into.add ( "shines_code_says_how_shadows_look", shines_code_says_how_shadows_look );
	into.add ( "shines_code_knows_the_place", shines_code_knows_the_place );
	into.add ( "shines_place_comes_from_the_world", shines_place_comes_from_the_world );
	into.add ( "shines_follow_a_changed_file", shines_follow_a_changed_file );
	into.add ( "shines_mistakes_are_named", shines_mistakes_are_named );
	into.add ( "shines_graphs_are_refused", shines_graphs_are_refused );
	into.add ( "shines_action_writes_a_file", shines_action_writes_a_file );
	into.add ( "shines_picker_offers_code", shines_picker_offers_code );

}