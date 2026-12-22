#include "workshop/ruling/ruling.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::ruling_register ( action_registry& registry ) {

	const argument_row folder = { .name = "folder", .tip = "The folder the rules are for, with the folders inside it, named from the game's folder; the folder the Content view shows when left out" };
	const action_row rows [ ] = {
		{
			.name = "import_rules",
			.title = "Import rules",
			.description = "Lists a folder's import rules, one per line as place, file name, what the rule does and with what.",
			.keywords = "import rules rename label folder skip names cleanup",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = ruling_list,
			.arguments = { folder }
		},
		{
			.name = "import_rule",
			.title = "Set an import rule",
			.description = "Adds a rule for the files brought into a folder whose names match, or changes the one at a place. rename, folder, label and skip act when a file is imported; an import setting such as green counts for every file there at once.",
			.keywords = "import rule rename prefix label tag folder skip setting names pattern",
			.needs = ACTION_NEEDS_PROJECT,
			.run = ruling_set,
			.arguments = {
				{ .name = "match", .tip = "The file names it is for, * for any letters and ? for one, such as SM_* or *_normal.*", .required = true },
				{ .name = "does", .tip = "rename, folder, label, skip or the name of an import setting", .required = true },
				{ .name = "with", .tip = "The new name, where * is what a star of match found; the folder; the label; or the setting's value" },
				{ .name = "place", .tip = "The rule to change, as import_rules numbers them; left out, a new one is added" },
				folder
			}
		},
		{
			.name = "import_rule_drop",
			.title = "Drop an import rule",
			.description = "Takes a rule away from a folder. Files it renamed, moved or labeled stay as they are.",
			.keywords = "import rule remove delete",
			.needs = ACTION_NEEDS_PROJECT,
			.run = ruling_drop,
			.arguments = { { .name = "place", .tip = "The rule, as import_rules numbers them", .required = true }, folder }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::ruling_folder ( const action_context& at, const action_values& given, stock::text& folder, stock::list < content::import_rule >& rules, stock::text& why ) {

	return imports_folder ( at, given.get ( "folder" ), folder, why ) && content::ruling_load ( folder, rules, why );

}

bool workshop::ruling_place ( const action_values& given, int32_t count, int32_t& place, stock::text& why ) {

	stock::text words ( given.get ( "place" ) );
	int32_t number = 0;
	stock::scanned read = stock::scan_number ( words.get ( ), words.size ( ), number );

	place = read.fine && read.used == words.size ( ) && number >= 1 && number <= count ? number - 1 : -1;

	if ( place < 0 )
		why = count == 0 ? stock::text ( "the folder has no rules" ) : stock::writer ( ).add ( "place is a number from 1 to " ).number ( count ).take ( );

	return place >= 0;

}

bool workshop::ruling_store ( action_context& at, const stock::text& folder, const stock::list < content::import_rule >& rules, const char* title, stock::text& why ) {

	return revising_store ( at, stock::path_join ( folder, RULING_FILE ), rules.empty ( ) ? stock::text ( ) : content::ruling_text ( rules ), title, why );

}

stock::text workshop::ruling_said ( const content::import_rule& rule ) {

	return stock::writer ( ).add ( rule.match ).add ( ": " ).add ( rule.word ).add ( rule.value.empty ( ) ? "" : " " ).add ( rule.value ).take ( );

}

bool workshop::ruling_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < content::import_rule > rules;
	stock::text folder;
	stock::writer lines;

	if ( !ruling_folder ( at, given, folder, rules, out.message ) )
		return false;

	for ( int32_t i = 0; i < rules.count ( ); i++ )
		lines.number ( i + 1 ).letter ( '\t' ).add ( rules [ i ].match ).letter ( '\t' ).add ( rules [ i ].word ).letter ( '\t' ).add ( rules [ i ].value ).letter ( '\n' );

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( rules.count ( ) ).add ( rules.count ( ) == 1 ? " import rule in " : " import rules in " ).add ( folder ).take ( );

	return true;

}

bool workshop::ruling_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < content::import_rule > rules;
	stock::text folder;
	stock::text named ( given.get ( "place" ) );
	content::import_rule made;
	int32_t place = -1;

	if ( !ruling_folder ( at, given, folder, rules, out.message ) || !content::ruling_make ( stock::text ( given.get ( "match" ) ), stock::text ( given.get ( "does" ) ), stock::text ( given.get ( "with" ) ), made, out.message ) )
		return false;

	if ( !named.empty ( ) && !ruling_place ( given, rules.count ( ), place, out.message ) )
		return false;

	if ( place < 0 && rules.count ( ) == RULING_MOST ) {

		out.message = stock::writer ( ).add ( "a folder has at most " ).number ( RULING_MOST ).add ( " rules" ).take ( );

		return false;

	}

	if ( place < 0 )
		rules.push ( made );
	else
		rules [ place ] = made;

	if ( !ruling_store ( at, folder, rules, place < 0 ? "Add import rule" : "Change import rule", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( place < 0 ? "added the rule " : "changed the rule to " ).add ( ruling_said ( made ) ).take ( );

	return true;

}

bool workshop::ruling_drop ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < content::import_rule > rules;
	stock::text folder;
	int32_t place = -1;

	if ( !ruling_folder ( at, given, folder, rules, out.message ) || !ruling_place ( given, rules.count ( ), place, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "dropped the rule " ).add ( ruling_said ( rules [ place ] ) ).take ( );
	rules.remove ( place );

	return ruling_store ( at, folder, rules, "Drop import rule", out.message );

}