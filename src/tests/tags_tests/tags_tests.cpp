#include "tests/tags_tests/tags_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/manifest/manifest.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/journal/journal.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/project/project.h"
#include "world/binary/binary.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "world/schedule/schedule.h"
#include "world/tags/tags.h"

tests::tags_bench tests::tags_seen;

void tests::tags_have_plain_names ( check& report ) {

	const char* const right [ 3 ] = { "enemy", "can_open", "team2" };
	const char* const wrong [ 6 ] = { "", "Enemy", "2team", "_hidden", "two words", "game::enemy" };
	world::world game;
	stock::text why;

	world::world_start ( game );

	for ( const char* name : right )
		report.expect ( world::tags_add ( game.types, stock::text ( name ), why ) != TYPES_NONE, name );

	for ( const char* name : wrong )
		report.expect ( world::tags_add ( game.types, stock::text ( name ), why ) == TYPES_NONE && why.find ( "small letters" ) >= 0, name );

	int32_t enemy = world::tags_find ( game.types, stock::text ( "enemy" ) );
	stock::list < int32_t > all;

	report.expect ( world::tags_add ( game.types, stock::text ( "enemy" ), why ) == enemy, "a tag added twice is one tag" );
	world::tags_list ( game.types, all );
	report.expect ( all.count ( ) == 3 && all [ 0 ] == enemy, "the engine's own tags are not among a game's" );

}

void tests::tags_come_back_with_a_world ( check& report ) {

	world::world from;
	world::world to;
	stock::list < uint8_t > bytes;
	stock::text why;

	world::world_start ( from );
	world::world_start ( to );

	int32_t enemy = world::tags_add ( from.types, stock::text ( "enemy" ), why );
	world::entity crab = world::world_create ( from );

	world::world_add ( from, crab, enemy );
	world::binary_write ( from, bytes );
	report.expect ( world::binary_read ( to, bytes.data ( ), bytes.count ( ), why ), why.get ( ) );

	int32_t found = world::tags_find ( to.types, stock::text ( "enemy" ) );

	report.expect ( found != TYPES_NONE && world::world_has ( to, crab, found ), "a world read from bytes knows the tag and who has it" );

	const char* text = "lathe scene 1\n@1 entity\n@1 tags::door\n";
	const char* wrong = "lathe scene 1\n@1 entity\n@1 tags::Door\n";
	world::world drawn;
	world::scene_set set;

	world::world_start ( drawn );
	world::scenes_start ( set, 1 );
	report.expect ( world::scenes_load ( drawn, set, "a.scene", text, stock::length ( text ), why ) != SCENE_NONE, why.get ( ) );
	found = world::tags_find ( drawn.types, stock::text ( "door" ) );
	report.expect ( found != TYPES_NONE && world::world_has ( drawn, world::scenes_find ( drawn, 1 ), found ), "a scene brings the tags it uses" );
	report.expect ( world::scenes_load ( drawn, set, "b.scene", wrong, stock::length ( wrong ), why ) == SCENE_NONE, "a tag with a wrong name is refused" );

}

void tests::tags_run ( lathe::context& at ) {

	tags_bench& now = tags_seen;
	lathe::tags tags { &at };
	lathe::commands make { &at };

	now.crab_is_foe = tags.has ( now.crab, "enemy" );
	now.rock_is_foe = tags.has ( now.rock, "enemy" );
	now.foes = tags.count ( "enemy" );
	now.first = tags.first ( "enemy" );
	now.walked = 0;

	for ( lathe::entity one : tags.all ( "enemy" ) )
		now.walked += one == now.crab || one == now.rock;

	switch ( now.step++ ) {

		case 0:

			make.tag ( now.crab, "enemy" );
			make.tag ( now.rock, "enemy" );

			break;

		case 1:

			make.untag ( now.rock, "enemy" );

			break;

		case 2:

			make.turn_off ( now.crab );
			make.tag ( now.rock, "nobody_made_this" );

			break;

	}

}

void tests::tags_are_found_by_name_from_a_game ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_host host;
	lathe::registry into;
	lathe::system_info info;
	stock::text why;

	world::world_start ( game );
	code::module_host_start ( host, game, plan );
	world::tags_add ( game.types, stock::text ( "enemy" ), why );
	into.calls = &host.calls;
	into.self = &host;
	info.name = "tags_run";
	info.when = lathe::phase::TICK;
	info.run = tags_run;

	if ( !report.expect ( host.calls.system_add ( &into, &info ) >= 0, "a system that uses tags registers" ) )
		return;

	world::entity crab = world::world_create ( game );
	world::entity rock = world::world_create ( game );
	tags_bench& seen = tags_seen;

	seen = tags_bench ( );
	seen.crab = { crab.index, crab.generation };
	seen.rock = { rock.index, rock.generation };
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( seen.foes == 0 && seen.walked == 0 && !seen.first.valid ( ) && !seen.crab_is_foe, "at first nobody is an enemy" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( seen.foes == 2 && seen.walked == 2 && seen.first.valid ( ) && seen.crab_is_foe && seen.rock_is_foe, "a tick later both are" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( seen.foes == 1 && seen.walked == 1 && seen.first == seen.crab && !seen.rock_is_foe, "one loses the tag again" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( seen.foes == 0 && seen.walked == 0 && seen.crab_is_foe, "an entity that is off keeps its tag and is not found" );

}

void tests::tags_are_listed_by_the_project_and_the_shipped_game ( check& report ) {

	workshop::project made;
	workshop::project read;
	ship::game_manifest game;
	ship::game_manifest again;
	stock::lines_writer project_text;
	stock::lines_writer game_text;
	stock::text why;

	made.name = stock::text ( "Shore" );
	made.scene = stock::text ( "shore.scene" );
	made.module = stock::text ( "../module" );
	made.tags.push ( stock::text ( "enemy" ) );
	made.tags.push ( stock::text ( "can_open" ) );
	workshop::project_write ( made, project_text );
	report.expect ( workshop::project_read ( project_text.out.get ( ), project_text.out.size ( ), read, why ) && read.tags.count ( ) == 2 && read.tags [ 1 ] == "can_open", why.empty ( ) ? "a project keeps its tags in order" : why.get ( ) );

	const char* twice = "lathe project 1\nname \"P\"\nscene \"p.scene\"\nmodule \"m\"\ntag \"enemy\"\ntag \"enemy\"\n";

	report.expect ( !workshop::project_read ( twice, stock::length ( twice ), read, why ) && why.find ( "already" ) >= 0, "the same tag twice is refused" );
	game.scene = stock::text ( "shore.scene" );
	game.module = stock::text ( "game.dll" );
	game.tags = made.tags;
	ship::manifest_write ( game, game_text );
	report.expect ( ship::manifest_read ( game_text.out.get ( ), game_text.out.size ( ), again, why ) && again.tags.count ( ) == 2 && again.tags [ 0 ] == "enemy", why.empty ( ) ? "so does the shipped game" : why.get ( ) );

}

void tests::tags_are_made_and_given_in_the_editor ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::project game;
	workshop::project read;
	stock::lines_writer written;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "tags", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	game.file = stock::path_join ( root, "shore.project" );
	game.name = stock::text ( "Shore" );
	game.scene = stock::text ( "shore.scene" );
	game.module = stock::text ( "../module" );
	workshop::project_write ( game, written );
	os::file_replace ( game.file, written.out.get ( ), written.out.size ( ) );
	shell_bench_start ( bench );
	bench.at.game = &game;

	uint64_t one = workshop::journal_create ( bench.doc );

	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=layers" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "tag_make name=enemy" ).fine && game.tags.count ( ) == 1 && workshop::project_open ( game.file, read, why ) && read.tags.count ( ) == 1, "a new tag is kept in the project file" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "tag_make name=Enemy" ).fine && !workshop::actions_command ( bench.registry, bench.at, "tag_make name=enemy" ).fine && game.tags.count ( ) == 1, "a wrong name and one that is taken are refused" );
	workshop::shell_act ( made, stock::writer ( ).add ( "selection_set ids=@" ).natural ( one ).take ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const world::world& in = *bench.doc.in;
	int32_t type = world::tags_find ( in.types, stock::text ( "enemy" ) );
	const gui::node* mark = nullptr;
	bool hinted = false;

	for ( const gui::node& node : made.ui.nodes ) {

		mark = node.shape == gui::glyph::CIRCLE && node.want_width == HIERARCHY_MARK_SIDE ? &node : mark;
		hinted = hinted || node.hint == "New tag";

	}

	report.expect ( hinted, "the Layers view has a field for a new tag" );

	if ( !report.expect ( mark != nullptr && type != TYPES_NONE, "and a mark that tags the selection" ) )
		return;

	gui::node spot = *mark;

	shell_frame_at ( made, &spot, false );
	shell_frame_at ( made, &spot, true );
	shell_frame_at ( made, &spot, false );
	report.expect ( world::world_has ( in, workshop::journal_entity ( bench.doc, one ), type ), "a click on it tags the entity" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "tag_drop name=enemy" ).fine && game.tags.count ( ) == 1, "a tag in use stays in the project" );
	workshop::shell_act ( made, "edit_undo" );
	report.expect ( !world::world_has ( in, workshop::journal_entity ( bench.doc, one ), type ), "undo takes it back" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "tag_drop name=enemy" ).fine && game.tags.empty ( ) && workshop::project_open ( game.file, read, why ) && read.tags.empty ( ), "an unused tag leaves the project" );
	os::folder_remove_tree ( root );

}

void tests::tags_tests ( suite& into ) {
	into.add ( "tags_have_plain_names", tags_have_plain_names );
	into.add ( "tags_come_back_with_a_world", tags_come_back_with_a_world );
	into.add ( "tags_are_found_by_name_from_a_game", tags_are_found_by_name_from_a_game );
	into.add ( "tags_are_listed_by_the_project_and_the_shipped_game", tags_are_listed_by_the_project_and_the_shipped_game );
	into.add ( "tags_are_made_and_given_in_the_editor", tags_are_made_and_given_in_the_editor );

}