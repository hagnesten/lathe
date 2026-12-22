#include "tests/querying_tests/querying_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/content_tests/content_tests.h"
#include "workshop/querying/querying.h"
#include "workshop/labeling/labeling.h"
#include "workshop/shell/shell.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::querying_parses_and_matches ( check& report ) {

	workshop::content_query query;
	workshop::listing_entry tree;
	workshop::listing_entry hit;
	stock::list < stock::text > fruit;

	workshop::querying_parse ( stock::text ( "kind:picture  label:Fruit ART in:here" ), query );
	report.expect ( query.kinds.count ( ) == 1 && query.kinds [ 0 ] == static_cast < int32_t > ( workshop::listing_kind::PICTURE ) && query.labels.count ( ) == 1 && query.words.count ( ) == 1 && query.words [ 0 ] == "ART" && query.here && query.wrong.empty ( ), "a query splits into kinds, labels, words and in:here" );

	workshop::querying_parse ( stock::text ( "t:models l:big" ), query );
	report.expect ( query.kinds.count ( ) == 1 && query.kinds [ 0 ] == static_cast < int32_t > ( workshop::listing_kind::MODEL ) && query.labels [ 0 ] == "big", "t: and l: are short for kind: and label:, and kinds may be plural" );

	workshop::querying_parse ( stock::text ( "kind:nope" ), query );
	report.expect ( query.wrong.count ( ) == 1 && query.wrong [ 0 ] == "kind:nope" && !workshop::querying_empty ( query ), "a kind that does not exist is kept as wrong, to say so" );

	tree.name = stock::text ( "tree.png" );
	tree.kind = workshop::listing_kind::PICTURE;
	hit.name = stock::text ( "hit.wav" );
	hit.kind = workshop::listing_kind::SOUND;
	fruit.push ( stock::text ( "fruit" ) );
	workshop::querying_parse ( stock::text ( "kind:picture label:FRUIT art/" ), query );
	report.expect ( workshop::querying_matches ( query, tree, stock::text ( "art/tree.png" ), &fruit, nullptr ) && !workshop::querying_matches ( query, tree, stock::text ( "art/tree.png" ), nullptr, nullptr ) && !workshop::querying_matches ( query, hit, stock::text ( "art/hit.wav" ), &fruit, nullptr ), "a file matches when its kind, every label and every word fit, in any case" );

	workshop::querying_parse ( stock::text ( "kind:picture kind:sound" ), query );
	report.expect ( workshop::querying_matches ( query, tree, tree.name, nullptr, nullptr ) && workshop::querying_matches ( query, hit, hit.name, nullptr, nullptr ), "two kinds take either" );

	stock::list < content::asset_setting > notes;

	notes.push ( content::asset_setting { stock::text ( "author" ), stock::text ( "Kim Lee" ) } );
	workshop::querying_parse ( stock::text ( "note:Author=kim" ), query );
	report.expect ( workshop::querying_matches ( query, tree, tree.name, nullptr, &notes ) && !workshop::querying_matches ( query, tree, tree.name, nullptr, nullptr ), "a note is found by its name and part of what it says, in any case" );
	workshop::querying_parse ( stock::text ( "n:author" ), query );
	report.expect ( workshop::querying_matches ( query, tree, tree.name, nullptr, &notes ), "or by its name alone" );
	workshop::querying_parse ( stock::text ( "note:author=sam" ), query );
	report.expect ( !workshop::querying_matches ( query, tree, tree.name, nullptr, &notes ), "and not when it says something else" );
	workshop::querying_parse ( stock::text ( "note:=kim" ), query );
	report.expect ( query.wrong.count ( ) == 1, "a note with no name is wrong" );

}

void tests::querying_labels_and_saved_searches_are_kept ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &opened;

	workshop::action_result labeled = workshop::actions_command ( registry, at, "content_label path=art/hero.png labels=\"fruit, red fruit\"" );

	report.expect ( labeled.fine && labeled.value == "fruit, red" && os::file_exists ( stock::path_join ( opened.folder, LABELING_FILE ) ), labeled.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "content_labels" ).value == "fruit\t1\nred\t1\n" && workshop::actions_command ( registry, at, "content_labels path=art/hero.png" ).value == "fruit, red", "labels are listed for the game, with counts, or for one file" );
	report.expect ( !workshop::actions_command ( registry, at, "content_label path=art/none.png labels=x" ).fine && !workshop::actions_command ( registry, at, "content_label path=art labels=x" ).fine, "only a file that is there can be labeled" );

	stock::list < workshop::file_labels > kept;

	workshop::labeling_read ( opened.folder, kept );
	report.expect ( kept.count ( ) == 1 && kept [ 0 ].path == "art/hero.png" && kept [ 0 ].labels.count ( ) == 2, "the labels are kept by the file's place in the game's folder" );

	workshop::actions_command ( registry, at, "content_label path=art/hero.png labels=\"\"" );
	workshop::labeling_read ( opened.folder, kept );
	report.expect ( kept.empty ( ), "no labels takes them all away" );

	workshop::action_result saved = workshop::actions_command ( registry, at, "content_search_save name=Fruit query=\"label:fruit kind:picture\"" );

	report.expect ( saved.fine && workshop::actions_command ( registry, at, "content_searches" ).value == "Fruit\tlabel:fruit kind:picture\n", saved.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "content_search_save name=fruit query=x" ).fine && workshop::actions_command ( registry, at, "content_search_save name=fruit query=x replace=true" ).fine && workshop::actions_command ( registry, at, "content_searches" ).value == "fruit\tx\n", "a name is kept once, written over only with replace=true" );
	report.expect ( workshop::actions_command ( registry, at, "content_search_forget name=FRUIT" ).fine && workshop::actions_command ( registry, at, "content_searches" ).value.empty ( ) && !workshop::actions_command ( registry, at, "content_search_forget name=fruit" ).fine, "and forgotten by name in any case" );
	os::folder_remove_tree ( root );

}

void tests::querying_content_view_searches_the_whole_game ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;

	shell_bench_start ( bench );
	at.game = &opened;
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !shell_node ( made, gui::node_kind::TEXT, "hero.png" ), "at the game's top the picture in art is not shown" );

	workshop::shell_act ( made, "content_search query=kind:picture" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.content.search == "kind:picture" && shell_node ( made, gui::node_kind::TEXT, "hero.png" ) && !shell_node ( made, gui::node_kind::TEXT, "rules.cpp" ) && shell_node ( made, gui::node_kind::BUTTON, "Save search" ), "a query searches the whole game, the pictures in every folder, and can be saved" );

	workshop::shell_act ( made, "content_search query=kind:nope" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "kind:nope is not something to search by; use kind:picture, label:name, note:name, is:unused or in:here" ) != nullptr, "and a wrong one says what can be searched by" );

	workshop::shell_act ( made, "content_label path=art/hero.png labels=fruit" );
	workshop::shell_act ( made, "content_search_save name=Fruit query=label:fruit" );
	workshop::shell_act ( made, "content_search query=" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* row = shell_node ( made, gui::node_kind::SELECTABLE, "Fruit" );

	if ( !report.expect ( row != nullptr, "a saved search is listed above the folders" ) )
		return;

	shell_click ( made, gui::node_kind::SELECTABLE, "Fruit" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.content.search == "label:fruit" && shell_node ( made, gui::node_kind::TEXT, "hero.png" ) != nullptr, "picking it searches for it, finding the labeled picture" );

	made.content.picked = stock::path_normalize ( stock::path_join ( stock::path_join ( root, "Bench" ), "art/hero.png" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "fruit" ) != nullptr, "the picked file's labels show below the tiles, ready to change" );
	os::folder_remove_tree ( root );

}

void tests::querying_tests ( suite& into ) {

	into.add ( "querying_parses_and_matches", querying_parses_and_matches );
	into.add ( "querying_labels_and_saved_searches_are_kept", querying_labels_and_saved_searches_are_kept );
	into.add ( "querying_content_view_searches_the_whole_game", querying_content_view_searches_the_whole_game );

}