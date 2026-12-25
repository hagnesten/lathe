#include "tests/holding_tests/holding_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/models_tests/models_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "os/time/clock/clock.h"
#include "workshop/ahead/ahead.h"
#include "workshop/journal/journal.h"
#include "animation/skeletal/shelf/shelf.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/pictures/pictures.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/threading/threads/threads.h"
#include "play/hearing/hearing.h"
#include "play/keeping/keeping.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "content/ids/ids.h"
#include "content/sidecars/sidecars.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "os/process/machine/machine.h"
#include "stock/memory/bytes/bytes.h"

constinit tests::holding_count tests::holding_counts;
constinit const content::held_kind tests::holding_numbers = { holding_number_make, holding_number_twin, holding_number_drop };

bool tests::holding_number_make ( const stock::text& path, content::held_made& out ) {

	while ( holding_counts.gate.load ( ) != 0 )
		os::thread_yield ( );

	holding_counts.made.add ( 1 );

	if ( path.ends ( "missing" ) )
		return false;

	if ( path.ends ( "list" ) ) {

		const char* names [ ] = { "a", "b", "list" };

		for ( const char* name : names ) {

			content::held_need need;

			need.path = stock::text ( name );
			need.kind = &holding_numbers;
			out.needs.push ( need );

		}

	}

	int32_t* data = stock::create < int32_t > ( stock::memory_tag::ASSETS );

	*data = path.size ( );
	out.data = data;
	out.takes = path.ends ( "twice" ) ? 2 : 1;

	return true;

}

void* tests::holding_number_twin ( const void* data ) {

	int32_t* made = stock::create < int32_t > ( stock::memory_tag::ASSETS );

	*made = *static_cast < const int32_t* > ( data );

	return made;

}

void tests::holding_number_drop ( void* data ) {

	holding_counts.dropped.add ( 1 );
	stock::destroy ( static_cast < int32_t* > ( data ) );

}

bool tests::holding_wait ( const stock::text& path ) {

	while ( content::holding_state ( path ) == content::held_state::WAITING )
		os::thread_yield ( );

	return content::holding_state ( path ) == content::held_state::READY;

}

void tests::holding_keeps_files_while_wanted ( check& report ) {

	int32_t first = 0;
	int32_t second = 0;
	void* data = nullptr;
	stock::text path ( "folder/../one" );

	content::holding_stop ( );
	content::holding_grace ( 100 );
	holding_counts.made.store ( 0 );
	holding_counts.dropped.store ( 0 );
	holding_counts.gate.store ( 1 );
	report.expect ( content::holding_state ( path ) == content::held_state::ABSENT && content::holding_ask ( path, holding_numbers, &first ) == content::held_state::WAITING && content::holding_take ( path, data ) == content::held_state::WAITING && !data, "a file asked for is on its way at once, and nothing waits for it" );
	report.same ( content::holding_left ( &first ), 1, "it counts as left to load" );
	holding_counts.gate.store ( 0 );
	report.expect ( holding_wait ( path ) && content::holding_left ( &first ) == 0, "then it is ready" );
	content::holding_ask ( stock::text ( "one" ), holding_numbers, &first );
	content::holding_ask ( stock::text ( "one" ), holding_numbers, &second );
	content::holding_let_go ( path, &first, 1000 );
	content::holding_tick ( 5000 );
	report.expect ( content::holding_state ( path ) == content::held_state::READY && holding_counts.made.load ( ) == 1, "asked for again under another spelling and by another, it is still loaded once and kept while one of them wants it" );
	content::holding_let_go ( path, &second, 6000 );
	content::holding_tick ( 6050 );
	report.expect ( content::holding_state ( path ) == content::held_state::READY && holding_counts.dropped.load ( ) == 0, "let go by all, it stays for a while" );
	content::holding_ask ( path, holding_numbers, &first );
	content::holding_tick ( 7000 );
	content::holding_let_go ( path, &first, 8000 );
	content::holding_tick ( 8050 );
	report.expect ( content::holding_state ( path ) == content::held_state::READY && holding_counts.made.load ( ) == 1, "asked for again within that while, it is there without loading" );
	content::holding_tick ( 8200 );
	report.expect ( content::holding_state ( path ) == content::held_state::ABSENT && holding_counts.dropped.load ( ) == 1, "and after it, it is gone" );
	content::holding_ask ( stock::text ( "missing" ), holding_numbers, &first );
	stock::list < content::held_line > lines;

	holding_wait ( stock::text ( "missing" ) );
	content::holding_lines ( lines );
	report.expect ( lines.count ( ) == 1 && lines [ 0 ].path == "missing" && lines [ 0 ].state == content::held_state::FAILED && lines [ 0 ].wanted == 1, "the list of held files names it, how it went and that one wants it" );
	report.expect ( !holding_wait ( stock::text ( "missing" ) ) && content::holding_state ( stock::text ( "missing" ) ) == content::held_state::FAILED, "a file that cannot be read says so" );
	content::holding_stop ( );

}

void tests::holding_waits_for_all_a_file_needs ( check& report ) {

	int32_t owner = 0;
	stock::text list ( "list" );

	content::holding_stop ( );
	content::holding_grace ( 100 );
	holding_counts.dropped.store ( 0 );
	content::holding_ask ( list, holding_numbers, &owner );
	report.expect ( holding_wait ( list ) && content::holding_state ( stock::text ( "a" ) ) == content::held_state::READY && content::holding_state ( stock::text ( "b" ) ) == content::held_state::READY, "a file is ready once all it needs is" );
	content::holding_leave ( &owner, 1000 );
	content::holding_tick ( 2000 );
	content::holding_tick ( 3000 );
	report.expect ( content::holding_state ( list ) == content::held_state::ABSENT && content::holding_state ( stock::text ( "a" ) ) == content::held_state::ABSENT && holding_counts.dropped.load ( ) == 3, "and what it needed goes with it" );

	for ( int32_t i = 0; i < 200; i++ )
		content::holding_ask ( stock::writer ( ).add ( "many " ).number ( i ).take ( ), holding_numbers, &owner );

	content::holding_leave ( &owner, 1 );

	for ( int32_t i = 0; content::holding_state ( stock::text ( "many 199" ) ) != content::held_state::ABSENT; i++ )
		content::holding_tick ( 1000 + i );

	report.expect ( content::holding_left ( &owner ) == 0, "files let go before they were read are not waited for" );
	content::holding_ask ( stock::text ( "last" ), holding_numbers, &owner );
	content::holding_stop ( );
	report.expect ( content::holding_state ( stock::text ( "last" ) ) == content::held_state::ABSENT, "and stopping leaves nothing behind" );

}

void tests::holding_shares_and_starts_over ( check& report ) {

	int32_t owner = 0;
	void* data [ 3 ] = { };
	stock::text twice ( "twice" );

	content::holding_stop ( );
	holding_counts.made.store ( 0 );
	content::holding_ask ( twice, holding_numbers, &owner );
	report.expect ( content::holding_take ( twice, data [ 0 ], true ) == content::held_state::READY && data [ 0 ] && *static_cast < int32_t* > ( data [ 0 ] ) == 5, "one that needs it now can wait for it" );
	content::holding_take ( twice, data [ 1 ] );
	report.expect ( content::holding_take ( twice, data [ 2 ] ) == content::held_state::READY && data [ 1 ] && data [ 1 ] != data [ 0 ] && !data [ 2 ], "what two parts of the engine use is handed out twice, then no more" );
	holding_number_drop ( data [ 0 ] );
	holding_number_drop ( data [ 1 ] );
	content::holding_ask ( stock::text ( "changed" ), holding_numbers, &owner );
	holding_wait ( stock::text ( "changed" ) );
	holding_counts.made.store ( 0 );
	content::holding_again ( stock::text ( "changed" ) );
	report.expect ( holding_wait ( stock::text ( "changed" ) ) && holding_counts.made.load ( ) == 1, "a file changed on disk before anything took it is read again" );
	content::holding_stop ( );

}

void tests::keeping_answers_game_code ( check& report ) {

	stock::text root;
	world::world in;
	play::hearing_state state;
	play::keeping_state kept;
	const char* names [ ] = { "art/hero.png", "art/door.glb", "level.scene", "notes.txt", "art/lost.png" };
	uint64_t keys [ 5 ] = { };
	stock::list < uint8_t > door;
	stock::text scene ( "lathe scene\nentity \"a\"\n\tsprite picture \"art/hero.png\"\n\tmodel path \"art/door.glb\"\n\tnext \"other.scene\"\n" );

	content::holding_stop ( );
	content::holding_grace ( 0 );

	if ( !report.expect ( os::folder_temp_make ( "lathe-keeping", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	models_door_glb ( door );
	os::folder_create ( stock::path_join ( root, "art" ) );
	assets_png ( stock::path_join ( root, names [ 0 ] ), 4, 4, 9 );
	os::file_save ( stock::path_join ( root, names [ 1 ] ), door );
	os::file_save ( stock::path_join ( root, names [ 2 ] ), scene.get ( ), scene.size ( ) );
	os::file_save ( stock::path_join ( root, names [ 3 ] ), "hi", 2 );
	world::world_start ( in );
	state.root = root;
	kept.heard = &state;

	for ( int32_t i = 0; i < 5; i++ ) {

		stock::text id = stock::writer ( ).number ( i ).add ( "123456789abcdef0123456789abcdef" ).take ( );

		world::assets_learn ( in, stock::text ( names [ i ] ), id );
		keys [ i ] = world::assets_key ( stock::text ( names [ i ] ), id );

	}

	auto ask = [ & ] ( int32_t which, lathe::asset_verb verb ) { return static_cast < lathe::asset_state > ( play::keeping_ask ( &kept, in, keys [ which ], verb ) ); };

	report.expect ( ask ( 2, lathe::asset_verb::STATE ) == lathe::asset_state::ABSENT, "nothing is loaded before the game asks" );
	ask ( 2, lathe::asset_verb::LOAD );

	while ( ask ( 2, lathe::asset_verb::LEFT ) != lathe::asset_state::ABSENT )
		os::thread_yield ( );

	report.expect ( ask ( 2, lathe::asset_verb::STATE ) == lathe::asset_state::READY && ask ( 0, lathe::asset_verb::STATE ) == lathe::asset_state::READY && ask ( 1, lathe::asset_verb::STATE ) == lathe::asset_state::READY, "loading a scene loads the pictures and models it names" );
	report.expect ( content::holding_state ( stock::path_join ( root, "other.scene" ) ) == content::held_state::ABSENT, "but not the scenes it leads to" );
	ask ( 4, lathe::asset_verb::LOAD );

	while ( ask ( 4, lathe::asset_verb::STATE ) == lathe::asset_state::LOADING )
		os::thread_yield ( );

	report.expect ( ask ( 4, lathe::asset_verb::STATE ) == lathe::asset_state::MISSING, "a file that is not there is missing" );
	ask ( 2, lathe::asset_verb::DROP );
	play::keeping_frame ( );
	play::keeping_frame ( );
	report.expect ( ask ( 0, lathe::asset_verb::STATE ) == lathe::asset_state::ABSENT && ask ( 2, lathe::asset_verb::STATE ) == lathe::asset_state::ABSENT, "dropping the scene drops them" );
	content::holding_stop ( );
	os::folder_remove_tree ( root );

}

void tests::keeping_fills_the_picture_and_model_caches ( check& report ) {

	stock::text root;
	int32_t owner = 0;

	content::holding_stop ( );
	content::holding_grace ( 0 );

	if ( !report.expect ( os::folder_temp_make ( "lathe-fills", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::text hero = stock::path_join ( root, "hero.png" );
	stock::text door = stock::path_join ( root, "door.glb" );
	stock::list < uint8_t > bytes;
	graphics::picture_cache cache;
	graphics::mesh_drawer drawer;

	drawer.on = on;
	drawer.content_root = root;
	models_door_glb ( bytes );
	os::file_save ( door, bytes );
	assets_png ( hero, 4, 4, 200 );
	holding_counts.gate.store ( 1 );
	content::holding_ask ( hero, holding_numbers, &owner );
	content::holding_ask ( door, holding_numbers, &owner );
	report.expect ( graphics::pictures_full ( cache, on, stock::text ( "hero.png" ), root ) < 0 && graphics::meshes_file ( drawer, stock::text ( "door.glb" ) ) < 0 && cache.slots.empty ( ) && drawer.files.empty ( ), "a picture and a model still on their way are skipped, not waited for" );
	holding_counts.gate.store ( 0 );
	content::holding_stop ( );
	content::holding_grace ( 0 );
	content::holding_ask ( hero, play::keeping_pictures, &owner );
	content::holding_ask ( door, play::keeping_models, &owner );
	holding_wait ( hero );
	holding_wait ( door );
	os::file_remove ( hero );
	os::file_remove ( door );
	build_write ( root, "wall.material", "lathe material 1\npicture \"hero.png\"\n" );

	int32_t wall = graphics::materials_file ( drawer, stock::text ( "wall.material" ) );

	graphics::materials_gather ( drawer );
	report.expect ( wall >= 0 && drawer.picture_files.count ( ) == 1, "a material asks for its picture once" );
	drawer.picture_files [ 0 ].held = true;

	int32_t slot = graphics::pictures_full ( cache, on, stock::text ( "hero.png" ), root );
	int32_t model = graphics::meshes_file ( drawer, stock::text ( "door.glb" ) );

	report.expect ( slot >= 0 && cache.slots [ slot ].width == 4 && cache.slots [ slot ].pixels [ 0 ] == 200, "a picture loaded ahead is drawn without reading its file" );
	report.expect ( model >= 0 && !drawer.files [ model ].clips.empty ( ), "and so is a model" );
	animation::shelf_root ( root );
	report.expect ( animation::shelf_model_find ( "door.glb" ) && !animation::shelf_model_find ( "door.glb" )->failed, "whose clips the animation takes from the same load" );
	animation::shelf_drop ( );
	graphics::pictures_follow ( cache, on );
	graphics::meshes_follow ( drawer );
	content::holding_leave ( &owner, 1 );
	content::holding_tick ( 2 );
	cache.shown_before = 0;
	graphics::pictures_follow ( cache, on );
	graphics::meshes_follow ( drawer );
	report.expect ( !cache.slots [ slot ].path.empty ( ) && drawer.files.count ( ) == 1, "let go while still drawn, both stay" );
	cache.shown_before = cache.clock;
	graphics::pictures_follow ( cache, on );

	for ( int32_t i = 0; i < HOLDING_IDLE * 3; i++ ) {

		graphics::meshes_follow ( drawer );
		graphics::materials_gather ( drawer );

	}

	report.expect ( cache.slots [ slot ].path.empty ( ) && !cache.slots [ slot ].texture.value && drawer.files.empty ( ), "and once nothing draws them they are freed" );
	report.expect ( drawer.picture_files.count ( ) == 1, "a picture a material shows stays" );
	graphics::materials_remove ( drawer, wall );
	drawer.picture_files [ 0 ].spare = true;

	for ( int32_t i = 0; i < HOLDING_IDLE * 3; i++ ) {

		graphics::meshes_follow ( drawer );
		graphics::materials_gather ( drawer );

	}

	report.expect ( drawer.picture_files.empty ( ), "and is freed once the material is gone" );
	graphics::pictures_stop ( cache, on );
	gpu::device_close ( on );
	content::holding_stop ( );
	os::folder_remove_tree ( root );

}

void tests::keeping_fills_the_sound_cache ( check& report ) {

	stock::text root;
	int32_t owner = 0;
	play::hearing_state state;
	world::world in;

	content::holding_stop ( );
	content::holding_grace ( 0 );

	if ( !report.expect ( os::folder_temp_make ( "lathe-hears", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text coin = stock::path_join ( root, "sounds/coin.wav" );

	os::folder_create ( stock::path_join ( root, "sounds" ) );
	hearing_tone_file ( coin );
	world::world_start ( in );
	state.root = root;
	play::hearing_start ( state, false );

	world::entity bell = world::world_create ( in );
	world::store_handle name;
	lathe::sound_3d emitter;

	world::store_text_set ( in.data, name, "sounds/coin.wav" );
	world::world_add ( in, bell, in.types.position );

	uint8_t* cell = world::world_add ( in, bell, in.types.sound_3d );

	stock::bytes_copy ( cell, &name, 8 );
	stock::bytes_copy ( cell + 8, &emitter.volume, 16 );
	cell [ 24 ] = 1;
	cell [ 25 ] = 1;
	holding_counts.gate.store ( 1 );
	content::holding_ask ( coin, holding_numbers, &owner );
	play::hearing_update ( state, in );
	report.expect ( state.clips.empty ( ), "a sound_3d whose file is on its way waits for it, and the frame goes on" );
	holding_counts.gate.store ( 0 );
	content::holding_stop ( );
	content::holding_grace ( 0 );
	play::hearing_update ( state, in );
	report.expect ( state.clips.count ( ) == 1 && state.clips [ 0 ].clip, "and starts once it is there" );
	play::hearing_stop ( state );
	world::world_destroy ( in, bell );
	play::hearing_start ( state, false );
	content::holding_ask ( coin, play::keeping_sounds, &owner );
	holding_wait ( coin );
	os::file_remove ( coin );
	report.expect ( play::hearing_play ( state, "coin", nullptr, 1.0f, 1.0f ), "a sound loaded ahead plays without reading its file" );
	play::hearing_update ( state, in );
	content::holding_leave ( &owner, 1 );
	content::holding_tick ( 2 );
	play::hearing_update ( state, in );
	report.expect ( state.clips.count ( ) == 1, "let go while it plays, it stays" );

	for ( int32_t i = 0; i < 400 && state.clips.count ( ) == 1; i++ ) {

		float left = 0.0f;
		float right = 0.0f;

		hearing_energy ( state, left, right );
		play::hearing_update ( state, in );

	}

	report.expect ( state.clips.empty ( ), "and is freed after its last note" );
	play::hearing_stop ( state );
	content::holding_stop ( );
	os::folder_remove_tree ( root );

}

void tests::keeping_loads_for_a_shipped_game ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;

	if ( !driver_prepare ( "keeping_loads_for_a_shipped_game", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	content::sidecar side;
	stock::text why;

	content::holding_stop ( );
	os::folder_create ( module );
	build_write ( module, "game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] arena { lathe::asset boss; int32_t boss_ready = 0; int32_t left = 0; int32_t early = 0; int32_t kept = 0; };\n"
		"}\n" );
	build_write ( module, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void load_ahead ( lathe::query < arena& > arenas, lathe::assets files ) {\n"
		"\tfor ( auto [ one ] : arenas ) {\n"
		"\t\tif ( !one.boss_ready && !one.kept )\n"
		"\t\t\tone.early = one.early || files.state ( one.boss ) == lathe::asset_state::ABSENT;\n"
		"\t\tone.boss_ready = files.load ( one.boss ) == lathe::asset_state::READY;\n"
		"\t\tone.left = files.left ( );\n"
		"\t\tif ( one.boss_ready ) {\n"
		"\t\t\tfiles.drop ( one.boss );\n"
		"\t\t\tone.kept = files.ready ( one.boss );\n"
		"\t\t}\n"
		"\t}\n"
		"}\n"
		"}\n" );
	build_write ( root, "level.scene", "lathe scene 1\nasset \"boss.png\" \"" HOLDING_BOSS "\"\n@7 entity\n@7 game::arena.boss \"boss.png\"\n" );
	assets_png ( stock::path_join ( root, "boss.png" ), 4, 4, 90 );
	content::ids_read ( HOLDING_BOSS, IDS_LETTERS, side.id );
	side.kind = content::asset_kind::PICTURE;
	content::sidecars_save ( stock::path_join ( root, "boss.png" ), side, why );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Arena" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Arena" );
	asked.build = stock::path_join ( root, "objects" );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;
		bool opened = ship::player_open ( played, made.game, why );

		if ( report.expect ( opened, opened ? "the shipped game opens" : why.get ( ) ) ) {

			int32_t type = world::types_find ( played.play.in->types, "game::arena" );
			world::entity arena = world::scenes_find ( *played.play.in, 7 );
			int32_t seen [ 4 ] = { };

			for ( int64_t i = 0; i < 100000 && !seen [ 0 ]; i++ ) {

				ship::player_ticks ( played, 1, nullptr );
				stock::bytes_copy ( seen, world::world_read ( *played.play.in, arena, type ) + 8, 16 );
				os::thread_yield ( );

			}

			report.expect ( seen [ 2 ] == 1, "nothing is loaded before the game asks" );
			report.expect ( seen [ 0 ] == 1 && seen [ 1 ] == 0, "game code loads a picture out of the pack and sees when it is ready" );
			report.expect ( seen [ 3 ] == 1, "and dropped, it stays for the time the project keeps it" );

		}

	}

	content::holding_stop ( );
	os::folder_remove_tree ( root );

}

void tests::ahead_view_lists_what_is_loaded ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_values none;
	workshop::action_result said;
	int32_t owner = 0;

	content::holding_stop ( );
	content::holding_grace ( 3000000000ll );
	holding_counts.gate.store ( 0 );
	shell_bench_start ( bench );
	workshop::journal_create ( bench.doc );
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::AHEAD );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Play the game to see the files it loads ahead" ), "with nothing loaded the view says when there is" );

	content::holding_ask ( stock::text ( "list" ), holding_numbers, &owner );
	content::holding_ask ( stock::text ( "missing" ), holding_numbers, &owner );
	holding_wait ( stock::text ( "list" ) );
	holding_wait ( stock::text ( "missing" ) );
	made.ahead.read = 0;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.same ( made.ahead.lines.count ( ), 4, "the list, the two files it needs and the missing one are known" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Files" ) && shell_node ( made, gui::node_kind::TEXT, "Cannot be read" ), "under a bar for their kind, with what went wrong" );

	for ( const content::held_line& one : made.ahead.lines ) {

		if ( one.path == "a" )
			report.expect ( workshop::ahead_wanted ( one, stock::text ( ) ) == "list", "a file another one needs names that one" );

		if ( one.path == "list" )
			report.expect ( workshop::ahead_wanted ( one, stock::text ( ) ) == "The game" && one.began > 0 && one.took >= 0, "one the game asked for says so, and knows when it loaded" );

	}

	report.expect ( workshop::ahead_files ( bench.at, none, said ) && said.message == "4 files" && said.value.find ( "missing: Cannot be read" ) >= 0, said.value.get ( ) );
	made.ahead.search = stock::text ( "miss" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "missing" ) && !shell_node ( made, gui::node_kind::TEXT, "list" ), "a search leaves only what matches" );
	made.ahead.search = stock::text ( );
	content::holding_leave ( &owner, os::clock_now ( ) );
	made.ahead.read = 0;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Let go, freed in 3 s" ), "a file let go says when it is freed" );
	content::holding_stop ( );
	content::holding_grace ( HOLDING_GRACE );

}

void tests::holding_tests ( suite& into ) {

	into.add ( "holding_keeps_files_while_wanted", holding_keeps_files_while_wanted );
	into.add ( "holding_waits_for_all_a_file_needs", holding_waits_for_all_a_file_needs );
	into.add ( "holding_shares_and_starts_over", holding_shares_and_starts_over );
	into.add ( "keeping_answers_game_code", keeping_answers_game_code );
	into.add ( "keeping_fills_the_picture_and_model_caches", keeping_fills_the_picture_and_model_caches );
	into.add ( "keeping_fills_the_sound_cache", keeping_fills_the_sound_cache );
	into.add ( "keeping_loads_for_a_shipped_game", keeping_loads_for_a_shipped_game );
	into.add ( "ahead_view_lists_what_is_loaded", ahead_view_lists_what_is_loaded );

}