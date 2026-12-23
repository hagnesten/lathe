#include "tests/needs_tests/needs_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/links/links.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"

tests::needs_bench::~needs_bench ( ) {

	os::folder_remove_tree ( root );

}

bool tests::needs_make ( needs_bench& bench, check& report ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-links", bench.root ) == os::file_error::NONE, "a folder is made for the game" ) )
		return false;

	const char* folders [ ] = { "", "project", "module", "art", "models", "sounds" };

	bench.game = stock::path_normalize ( stock::path_join ( bench.root, "Bench" ) );

	for ( const char* folder : folders )
		os::folder_create ( folder [ 0 ] ? stock::path_join ( bench.game, folder ) : bench.game );

	build_write ( bench.game, "project/bench.project", "lathe project 1\nname \"Bench\"\nscene \"bench.scene\"\nmodule \"../module\"\n" );
	build_write ( bench.game, "project/bench.scene", "lathe scene 1\npicture \"art/Hero.png\"\nmodel \"models/box.gltf\"\npicture \"art/lost.png\"\n" );
	build_write ( bench.game, "module/rules.cpp", "// plays old.wav no more\nvoid pick ( ) { cue ( \"coin\" ); show ( \"art/gone.png\" ); }\n" );
	build_write ( bench.game, "models/box.gltf", "{\"buffers\":[{\"uri\":\"box.bin\"}],\"images\":[{\"uri\":\"my%20skin.png\"}]}" );
	build_write ( bench.game, "models/crate.obj", "mtllib crate.mtl\n" );
	build_write ( bench.game, "models/crate.mtl", "map_Kd -s 1 1 1 wood (1).png\nmap_Bump bumps.png\n" );
	build_write ( bench.game, "art/level.tmx", "<map><image source=\"tiles.png\"/></map>" );

	const char* plain [ ] = { "art/hero.png", "art/tiles.png", "models/box.bin", "models/my skin.png", "models/wood (1).png", "sounds/coin.wav", "sounds/old.wav" };

	for ( const char* one : plain )
		build_write ( bench.game, one, "bytes" );

	bench.project_file = stock::path_join ( bench.game, "project/bench.project" );

	return true;

}

void tests::needs_find_names_in_every_kind_of_file ( check& report ) {

	needs_bench bench;
	content::asset_links links;

	if ( !needs_make ( bench, report ) || !report.expect ( content::links_scan ( links, bench.game ), "the game's folder is read" ) )
		return;

	const char* pairs [ ] [ 2 ] = {
		{ "project/bench.project", "project/bench.scene" },
		{ "project/bench.scene", "art/hero.png" },
		{ "project/bench.scene", "models/box.gltf" },
		{ "models/box.gltf", "models/box.bin" },
		{ "models/box.gltf", "models/my skin.png" },
		{ "models/crate.obj", "models/crate.mtl" },
		{ "models/crate.mtl", "models/wood (1).png" },
		{ "art/level.tmx", "art/tiles.png" },
		{ "module/rules.cpp", "sounds/coin.wav" }
	};

	int32_t uses = 0;

	for ( const auto& pair : pairs ) {

		int32_t from = content::links_find ( links, stock::path_join ( bench.game, pair [ 0 ] ) );
		int32_t to = content::links_find ( links, stock::path_join ( bench.game, pair [ 1 ] ) );

		report.expect ( from >= 0 && to >= 0 && links.files [ from ].uses.has ( to ) && links.files [ to ].users.has ( from ), pair [ 1 ] );

	}

	for ( const content::link_file& one : links.files )
		uses += one.uses.count ( );

	report.same ( uses, 9, "and nothing else is linked, a name in a comment included" );

	const char* unused [ ] = { "art/level.tmx", "art/tiles.png", "models/crate.obj", "models/wood (1).png", "sounds/old.wav" };
	int32_t found = 0;

	for ( const content::link_file& one : links.files )
		found += content::links_unused ( one ) ? 1 : 0;

	for ( const char* one : unused )
		report.expect ( content::links_unused ( links.files [ content::links_find ( links, stock::path_join ( bench.game, one ) ) ] ), one );

	report.same ( found, 5, "a file is unused when only unused files name it" );

	const char* missing [ ] [ 2 ] = { { "project/bench.scene", "art/lost.png" }, { "module/rules.cpp", "art/gone.png" }, { "models/crate.mtl", "bumps.png" } };

	for ( const auto& one : missing ) {

		const content::link_file& from = links.files [ content::links_find ( links, stock::path_join ( bench.game, one [ 0 ] ) ) ];

		report.expect ( from.missing.count ( ) == 1 && from.missing [ 0 ] == one [ 1 ], one [ 1 ] );

	}

}

void tests::needs_reach_what_animates_a_character ( check& report ) {

	needs_bench bench;
	content::asset_links links;

	if ( !needs_make ( bench, report ) )
		return;

	build_write ( bench.game, "project/bench.scene", "lathe scene 1\n@1 model_3d.path \"models/hero.glb\"\n@1 animator_3d.machine \"models/hero.machine\"\n@1 rig_3d.rig \"models/hero.rig\"\n@1 rove_3d.rove \"models/hero.rove\"\n@1 ragdoll_3d.description \"models/hero.ragdoll\"\n" );
	build_write ( bench.game, "models/hero.glb", "bytes" );
	build_write ( bench.game, "models/hero.body", "{ \"borrow\": [ \"models/lender.glb\" ] }" );
	build_write ( bench.game, "models/hero.flesh", "bytes" );
	build_write ( bench.game, "models/lender.glb", "bytes" );
	build_write ( bench.game, "models/lender.motions", "{ }" );
	build_write ( bench.game, "models/hero.machine", "{ \"from\": \"models/base.machine\" }" );
	build_write ( bench.game, "models/base.machine", "{ }" );
	build_write ( bench.game, "models/hero.rig", "{ }" );
	build_write ( bench.game, "models/hero.rove", "{ }" );
	build_write ( bench.game, "models/hero.ragdoll", "{ }" );
	build_write ( bench.game, "models/spare.rig", "{ }" );
	content::links_scan ( links, bench.game );

	const char* reached [ ] = { "models/hero.glb", "models/hero.body", "models/hero.flesh", "models/lender.glb", "models/lender.motions", "models/hero.machine", "models/base.machine", "models/hero.rig", "models/hero.rove", "models/hero.ragdoll" };

	for ( const char* one : reached ) {

		int32_t at = content::links_find ( links, stock::path_join ( bench.game, one ) );

		report.expect ( at >= 0 && links.files [ at ].reached, one );

	}

	int32_t spare = content::links_find ( links, stock::path_join ( bench.game, "models/spare.rig" ) );

	report.expect ( spare >= 0 && content::links_unused ( links.files [ spare ] ), "a rig nothing names is unused" );

}

void tests::needs_read_only_what_changed ( check& report ) {

	needs_bench bench;
	content::asset_links links;

	if ( !needs_make ( bench, report ) )
		return;

	content::links_scan ( links, bench.game );
	report.same ( links.read, 7, "the first time every file that can name others is read" );
	content::links_scan ( links, bench.game );
	report.same ( links.read, 0, "the next time none is" );
	build_write ( bench.game, "art/level.tmx", "<map>  <image source=\"hero.png\"/>  </map>" );
	content::links_scan ( links, bench.game );

	const content::link_file& level = links.files [ content::links_find ( links, stock::path_join ( bench.game, "art/level.tmx" ) ) ];

	report.expect ( links.read == 1 && level.uses.count ( ) == 1 && links.files [ level.uses [ 0 ] ].path.ends ( "art/hero.png" ), "and then only the one that changed" );

}

void tests::needs_take_names_out_of_any_bytes ( check& report ) {

	stock::list < content::link_mention > found;
	stock::list < uint8_t > bytes;
	stock::random_state random = stock::random_seeded ( 5 );
	const char letters [ ] = "\0\0C:\\work\\skin.tga\0junk.pngs a.png_b x.png.asset .png";

	content::links_mentions ( reinterpret_cast < const uint8_t* > ( letters ), sizeof ( letters ) - 1, false, found );
	report.expect ( found.count ( ) >= 1 && found [ 0 ].words == "C:\\work\\skin.tga", "a path is found between the zeros of a binary file" );

	for ( const content::link_mention& one : found )
		report.expect ( !one.words.ends ( ".pngs" ) && !one.words.ends ( "a.png" ) && !one.words.ends ( "x.png" ), "a longer ending is another ending" );

	for ( int32_t round = 0; round < NEEDS_ROUNDS; round++ ) {

		int32_t size = static_cast < int32_t > ( stock::random_next ( random ) % 200 );

		bytes.clear ( );

		for ( int32_t i = 0; i < size; i++ )
			bytes.push ( static_cast < uint8_t > ( stock::random_next ( random ) % 3 ? "./\\\"png%2 oj:"[ stock::random_next ( random ) % 13 ] : stock::random_next ( random ) ) );

		content::links_mentions ( bytes.data ( ), bytes.count ( ), round & 1, found );
		content::links_cues ( bytes.data ( ), bytes.count ( ), found );

		for ( const content::link_mention& one : found )
			report.expect ( !one.words.empty ( ) && one.words.size ( ) <= LINKS_WORDS_MOST + LINKS_ENDING_MOST + 1 && content::links_unescape ( one.words ).size ( ) <= one.words.size ( ), "a name found in noise has a length that fits" );

		found.clear ( );

	}

}

void tests::needs_actions_list_uses_and_gaps ( check& report ) {

	needs_bench bench;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text why;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	workshop::actions_builtin ( registry );
	report.expect ( registry.fault.empty ( ), registry.fault.get ( ) );
	at.game = &opened;

	workshop::action_result done = workshop::actions_command ( registry, at, "content_uses file=models/box.gltf" );

	report.expect ( done.fine && done.message == "box.gltf uses 2 files" && done.value == "models/box.bin\nmodels/my skin.png\n", done.value.get ( ) );
	done = workshop::actions_command ( registry, at, "content_users file=art/hero.png" );
	report.expect ( done.fine && done.message == "1 file uses hero.png" && done.value == "project/bench.scene\n", done.value.get ( ) );
	done = workshop::actions_command ( registry, at, "content_unused" );
	report.expect ( done.fine && done.value.find ( "sounds/old.wav\t5\n" ) >= 0 && done.message.starts ( "5 files are not used" ), done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "content_missing" );
	report.expect ( done.fine && done.message == "3 named files are missing" && done.value.find ( "project/bench.scene\tart/lost.png\n" ) >= 0, done.value.get ( ) );
	done = workshop::actions_command ( registry, at, "content_uses file=art/none.png" );
	report.expect ( !done.fine && done.message == "there is no art/none.png in the game's folder", done.message.get ( ) );

}

void tests::needs_show_in_the_inspector_and_the_search ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::views_content_pick ( made, stock::path_join ( bench.game, "models/box.gltf" ), workshop::listing_kind::MODEL );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Used by 1 file" ) && shell_node ( made, gui::node_kind::TEXT, "Uses 2 files" ), "the inspector shows what uses a picked model and what it uses" );
	shell_click ( made, gui::node_kind::SELECTABLE, "project/bench.scene" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.content.picked == stock::path_join ( bench.game, "project/bench.scene" ) && made.content.folder == stock::path_join ( bench.game, "project" ), "a click on one goes to it" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Named but missing 1 file" ) && shell_node ( made, gui::node_kind::SELECTABLE, "art/lost.png" ), "where the names of missing files are listed" );

	int32_t notes = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( notes, 0, said.get ( ) );
	workshop::shell_act ( made, "content_search query=is:unused" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "old.wav" ) && shell_node ( made, gui::node_kind::TEXT, "level.tmx" ) && !shell_node ( made, gui::node_kind::TEXT, "coin.wav" ), "the search finds what nothing uses" );
	report.expect ( workshop::shell_leave_project ( made ) && made.content.unused.count ( ) == 0 && made.content.everything.empty ( ) && made.content.labels.empty ( ), "another project starts without this one's files and labels" );

}

void tests::needs_tests ( suite& into ) {

	into.add ( "needs_find_names_in_every_kind_of_file", needs_find_names_in_every_kind_of_file );
	into.add ( "needs_reach_what_animates_a_character", needs_reach_what_animates_a_character );
	into.add ( "needs_read_only_what_changed", needs_read_only_what_changed );
	into.add ( "needs_take_names_out_of_any_bytes", needs_take_names_out_of_any_bytes );
	into.add ( "needs_actions_list_uses_and_gaps", needs_actions_list_uses_and_gaps );
	into.add ( "needs_show_in_the_inspector_and_the_search", needs_show_in_the_inspector_and_the_search );

}