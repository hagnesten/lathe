#include "tests/ruling_tests/ruling_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "content/sidecars/sidecars.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/labeling/labeling.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"

const content::import_result* tests::ruling_brought ( const stock::list < content::import_result >& done, const char* name ) {

	for ( const content::import_result& one : done )
		if ( stock::path_name ( one.from ) == name )
			return &one;

	return nullptr;

}

void tests::rules_match_names_and_rename ( check& report ) {

	const char* const renamed [ 9 ] [ 4 ] = {
		{ "SM_*", "*", "SM_Rock.fbx", "Rock.fbx" },
		{ "sm_*.fbx", "*", "SM_Rock.FBX", "Rock.FBX" },
		{ "*_n.*", "*_normal.*", "wall_n.png", "wall_normal.png" },
		{ "*-*-*", "*_*_*", "a-b-c-d.wav", "a_b_c-d.wav" },
		{ "T_???_*", "*", "T_abc_door.png", "door.png" },
		{ "*", "big *", "oak.obj", "big oak.obj" },
		{ "v1.*", "rock.v2.*", "v1.glb", "rock.v2.glb" },
		{ "SM_*", "*", "SM_.fbx", "SM_.fbx" },
		{ "*.png", "con", "wall.png", "wall.png" }
	};
	const char* const apart [ 5 ] [ 2 ] = { { "SM_*", "Rock.fbx" }, { "*_n.png", "wall_n.png.bak" }, { "?", "" }, { "a*b*c", "ab" }, { "wall.png", "wall.pn" } };
	stock::list < stock::text > taken;

	for ( const char* const* one : renamed ) {

		stock::text name ( one [ 2 ] );
		bool fits = content::ruling_matches ( stock::text ( one [ 0 ] ), name, taken );
		stock::text made = content::ruling_rename ( stock::text ( one [ 1 ] ), name, taken );

		report.expect ( fits && made == one [ 3 ], stock::writer ( ).add ( name ).add ( " becomes " ).add ( made ).take ( ).get ( ) );

	}

	for ( const char* const* one : apart )
		report.expect ( !content::ruling_matches ( stock::text ( one [ 0 ] ), stock::text ( one [ 1 ] ), taken ), one [ 0 ] );

	report.expect ( content::ruling_matches ( stock::text ( "*a*a*a*a*a*a*a*b" ), stock::text ( "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab" ), taken ) && taken.count ( ) == 8, "a name that nearly fits many ways is found without trying them all" );

}

void tests::rules_are_kept_in_a_file ( check& report ) {

	const char* whole = "lathe rules 1\nrule \"SM_*\" rename \"*\"\nrule \"*_n.*\" green \"yes\"\nrule \"*.psd\" folder \"source/art\"\nrule \"*\" label \"new\"\nrule \"*.tmp\" skip\n";
	const char* const wrong [ 10 ] [ 2 ] = {
		{ "lathe defaults 1\n", "does not start with lathe rules 1" },
		{ "lathe rules 1\nrule \"a\"\n", "rule 1: a line is rule" },
		{ "lathe rules 1\nrule \"a\" skip\nrule \"a\" shrink \"yes\"\n", "rule 2: a rule does rename" },
		{ "lathe rules 1\nrule \"a\" green \"maybe\"\n", "green cannot be maybe" },
		{ "lathe rules 1\nrule \"a\" rename \"*\"\n", "no more stars than a has" },
		{ "lathe rules 1\nrule \"a\" rename \"b/c\"\n", "a new name is a file name" },
		{ "lathe rules 1\nrule \"a\" folder \"../up\"\n", "named from where the file was going" },
		{ "lathe rules 1\nrule \"a\" folder \"C:/up\"\n", "named from where the file was going" },
		{ "lathe rules 1\nrule \"a/b\" skip\n", "and no folder" },
		{ "lathe rules 1\nrule \"a\" label \"two words\"\n", "a label is one word" }
	};
	stock::list < content::import_rule > rules;
	stock::text why;
	stock::random_state luck = stock::random_seeded ( 12, 6 );
	bool quiet = false;

	report.expect ( content::ruling_parse ( whole, stock::length ( whole ), rules, why ) && rules.count ( ) == 5, why.empty ( ) ? "a file of rules is read" : why.get ( ) );
	report.expect ( content::ruling_text ( rules ) == whole, "and written the same" );

	for ( const char* const* one : wrong )
		report.expect ( !content::ruling_parse ( one [ 0 ], stock::length ( one [ 0 ] ), rules, why ) && why.find ( one [ 1 ] ) >= 0 && rules.empty ( ), why.get ( ) );

	for ( int32_t turn = 0; turn < RULING_TESTS_DAMAGE; turn++ ) {

		stock::list < char > bytes;

		bytes.add ( whole, stock::length ( whole ) );

		for ( int32_t i = stock::random_range ( luck, 1, 4 ); i > 0; i-- )
			bytes [ stock::random_range ( luck, 0, bytes.count ( ) - 1 ) ] = static_cast < char > ( stock::random_range ( luck, 0, 255 ) );

		bytes.resize ( stock::random_range ( luck, 0, bytes.count ( ) ) );
		why = stock::text ( );
		quiet = quiet || ( !content::ruling_parse ( bytes.data ( ), bytes.count ( ), rules, why ) && ( why.empty ( ) || !rules.empty ( ) ) );

	}

	report.expect ( !quiet, "a damaged file is read or refused with a reason" );

}

void tests::rules_act_on_files_brought_in ( check& report ) {

	stock::text root;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	const char* const names [ 8 ] = { "SM_Rock.obj", "SM_Rock.mtl", "SM_wood.png", "SM_Tree.stl", "wall.psd", "notes.tmp", "sky.png", "SM_sky.png" };

	if ( !report.expect ( os::folder_temp_make ( "lathe-rules", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );
	stock::text art = stock::path_join ( game, "art" );
	stock::text from = stock::path_join ( root, "from" );

	os::folder_create ( game );
	os::folder_create ( art );
	os::folder_create ( from );
	build_write ( game, RULING_FILE, "lathe rules 1\nrule \"*\" label \"new\"\nrule \"SM_*\" rename \"game_*\"\nrule \"*.tmp\" skip\n" );
	build_write ( art, RULING_FILE, "lathe rules 1\nrule \"SM_*\" rename \"*\"\nrule \"SM_*\" label \"mesh\"\nrule \"*.psd\" folder \"source\"\n" );

	for ( const char* one : names ) {

		build_write ( from, one, stock::equal ( one, "SM_Rock.obj" ) ? "mtllib SM_Rock.mtl\nusemtl wood\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n" : stock::equal ( one, "SM_Rock.mtl" ) ? "newmtl wood\nmap_Kd SM_wood.png\n" : one );
		files.push ( stock::path_join ( from, one ) );

	}

	site.root = game;
	report.same ( content::importing_files ( files, art, done, nullptr, &site ), 7, "all but the one to leave out come in" );

	const content::import_result* rock = ruling_brought ( done, "SM_Rock.obj" );
	const content::import_result* wood = ruling_brought ( done, "SM_wood.png" );
	const content::import_result* tree = ruling_brought ( done, "SM_Tree.stl" );
	const content::import_result* wall = ruling_brought ( done, "wall.psd" );
	const content::import_result* left = ruling_brought ( done, "notes.tmp" );
	const content::import_result* sky = ruling_brought ( done, "SM_sky.png" );

	if ( report.expect ( rock && wood && tree && wall && left && sky, "every file is reported" ) ) {

		report.expect ( tree->to == stock::path_join ( art, "Tree.stl" ) && os::file_exists ( tree->to ) && os::file_exists ( content::sidecars_path ( tree->to ) ), "a name loses what the rule of the nearest folder cuts" );
		report.expect ( tree->labels.count ( ) == 2 && tree->labels [ 0 ] == "new" && tree->labels [ 1 ] == "mesh", "labels of every folder are given" );
		report.expect ( rock->to == stock::path_join ( art, "Rock.obj" ) && wood->to == stock::path_join ( art, "SM_wood.png" ) && os::file_exists ( stock::path_join ( art, "SM_Rock.mtl" ) ), "a file that another names keeps its name, so the model still finds it" );
		report.expect ( wall->to == stock::path_join ( art, "source/wall.psd" ) && os::file_exists ( wall->to ), "a folder is made for what goes there" );
		report.expect ( left->left == content::import_left::RULED && !os::file_exists ( stock::path_join ( art, "notes.tmp" ) ), "one is left out" );
		report.expect ( sky->to == stock::path_join ( art, "sky 2.png" ) && os::file_exists ( sky->to ), "a new name already taken gets a number" );

	}

	build_write ( art, RULING_FILE, "lathe rules 1\nrule \"SM_*\" shrink\n" );
	files.clear ( );
	files.push ( stock::path_join ( from, "sky.png" ) );

	report.expect ( content::importing_files ( files, art, done, nullptr, &site ) == 0 && done.count ( ) == 1 && done [ 0 ].why.find ( "import.rules rule 1: a rule does rename" ) >= 0, done.empty ( ) ? "" : done [ 0 ].why.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::rules_give_settings_by_name ( check& report ) {

	stock::text root;
	stock::text why;
	stock::list < content::settled_setting > settled;

	if ( !report.expect ( os::folder_temp_make ( "lathe-rules", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text art = stock::path_join ( root, "art" );

	os::folder_create ( art );
	build_write ( root, RULING_FILE, "lathe rules 1\nrule \"*_n.*\" green \"yes\"\nrule \"*\" largest \"64\"\nrule \"big*\" largest \"4096\"\n" );
	build_write ( art, DEFAULTS_FILE, "lathe defaults 1\npicture largest \"512\"\n" );

	content::defaults_settle ( root, stock::path_join ( root, "wall_n.png" ), content::asset_kind::PICTURE, settled );
	report.expect ( settled.count ( ) == 3 && settled [ 0 ].value == "64" && settled [ 0 ].from == root && settled [ 2 ].value == "yes", "a picture takes the settings its name asks for" );
	content::defaults_settle ( root, stock::path_join ( root, "big_wall.png" ), content::asset_kind::PICTURE, settled );
	report.expect ( settled [ 0 ].value == "4096" && settled [ 2 ].value == "no", "the last rule that fits counts" );
	content::defaults_settle ( root, stock::path_join ( art, "big_n.png" ), content::asset_kind::PICTURE, settled );
	report.expect ( settled [ 0 ].value == "512" && settled [ 2 ].value == "yes", "a nearer folder's default comes before a rule further up" );
	content::defaults_settle ( root, stock::path_join ( root, DEFAULTS_FILE ), content::asset_kind::PICTURE, settled );
	report.expect ( settled [ 0 ].value == "full" && settled [ 0 ].from.empty ( ), "and a folder's own default is not one of a file" );
	os::folder_remove_tree ( root );

}

void tests::rules_change_with_undo_and_show ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < workshop::file_labels > labels;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text file = stock::path_join ( bench.game, "art/" RULING_FILE );

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	report.expect ( registry.fault.empty ( ), registry.fault.get ( ) );
	at.doc = &scene.doc;
	at.game = &opened;

	workshop::action_result done = workshop::actions_command ( registry, at, "import_rule folder=art match=SM_* does=rename with=*" );

	report.expect ( done.fine && done.message == "added the rule SM_*: rename *", done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_rule folder=art match=*_n.* does=green with=yes" );
	done = workshop::actions_command ( registry, at, "import_rule folder=art match=SM_* does=label with=mesh" );
	done = workshop::actions_command ( registry, at, "import_rules folder=art" );
	report.expect ( done.value == "1\tSM_*\trename\t*\n2\t*_n.*\tgreen\tyes\n3\tSM_*\tlabel\tmesh\n", done.value.get ( ) );
	done = workshop::actions_command ( registry, at, "import_rule folder=art match=SM_* does=folder with=meshes place=1" );
	report.expect ( done.fine && workshop::actions_command ( registry, at, "import_rules folder=art" ).value.starts ( "1\tSM_*\tfolder\tmeshes\n" ), done.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && workshop::actions_command ( registry, at, "import_rules folder=art" ).value.starts ( "1\tSM_*\trename\t*\n" ), "a change is undone" );
	done = workshop::actions_command ( registry, at, "import_rule_drop folder=art place=4" );
	report.expect ( !done.fine && done.message == "place is a number from 1 to 3", done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_rule folder=art match=SM_* does=green with=blue" );
	report.expect ( !done.fine && done.message == "green cannot be blue", done.message.get ( ) );

	stock::text outside = stock::path_join ( bench.game, "../SM_kite.png" );

	os::file_copy ( stock::path_join ( bench.game, "art/hero.png" ), outside, true );
	done = workshop::actions_command ( registry, at, stock::writer ( ).add ( "content_import folder=art files=" ).add ( workshop::actions_quoted ( outside ) ).take ( ).get ( ) );
	workshop::labeling_read ( opened.folder, labels );
	report.expect ( done.fine && os::file_exists ( stock::path_join ( bench.game, "art/kite.png" ) ), done.message.get ( ) );
	report.expect ( labels.count ( ) == 1 && labels [ 0 ].path == "art/kite.png" && labels [ 0 ].labels.count ( ) == 1 && labels [ 0 ].labels [ 0 ] == "mesh" && !labels [ 0 ].id.empty ( ), "an imported file has its label" );
	os::file_remove ( outside );

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::views_content_pick ( made, stock::path_join ( bench.game, "art/hero.png" ), workshop::listing_kind::PICTURE );
	made.tuning.folder = true;
	made.tuning.read_for = stock::text ( );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "SM_*" ) && shell_field ( made, "*_n.*" ) && shell_field ( made, "mesh" ) && shell_hinted ( made, "Add a rule: a file name such as SM_*" ), "the folder's page shows its rules, ready to change" );
	report.same ( shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said ), 0, said.get ( ) );

	workshop::actions_command ( registry, at, "import_rule folder=art match=T_* does=folder with=pictures place=1" );
	made.tuning.read_for = stock::text ( );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Pick the folder" );
	report.expect ( made.tuning.browse.starts ( "import_rule does=folder match=\"T_*\" place=1 folder=" ) && made.tuning.browse.ends ( " with=" ), made.tuning.browse.get ( ) );

	for ( int32_t i = 0; i < 4; i++ )
		workshop::actions_command ( registry, at, "import_rule_drop folder=art place=1" );

	report.expect ( !os::file_exists ( file ), "a folder with no rules left keeps no file" );

}

void tests::ruling_tests ( suite& into ) {

	into.add ( "rules_match_names_and_rename", rules_match_names_and_rename );
	into.add ( "rules_are_kept_in_a_file", rules_are_kept_in_a_file );
	into.add ( "rules_act_on_files_brought_in", rules_act_on_files_brought_in );
	into.add ( "rules_give_settings_by_name", rules_give_settings_by_name );
	into.add ( "rules_change_with_undo_and_show", rules_change_with_undo_and_show );

}