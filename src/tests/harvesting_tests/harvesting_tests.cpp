#include "tests/harvesting_tests/harvesting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "stock/strings/writer/writer.h"
#include "workshop/harvesting/harvesting.h"
#include "workshop/journal/journal.h"

bool tests::harvesting_type ( translating_bench& bench, check& report ) {

	world::type_record sign;
	world::type_record item;
	stock::text why;
	int32_t id = 0;

	sign.name = stock::text ( "sign" );
	sign.size = 16;
	sign.align = 4;
	sign.fields.push ( world::field_make ( "words", world::field_kind::TEXT, 0 ) );
	sign.fields.push ( world::field_make ( "note", world::field_kind::TEXT, 8 ) );
	sign.fields [ 0 ].translated = true;
	item.name = stock::text ( "item" );
	item.role = world::type_role::ROW;
	item.roster = stock::text ( "data/items/" );
	item.size = 8;
	item.align = 8;
	item.fields.push ( world::field_make ( "title", world::field_kind::LABEL, 0 ) );
	item.fields [ 0 ].translated = true;

	world::type_registry& types = bench.scene.doc.in->types;

	bool fine = world::types_add ( types, sign, id, why ) && world::types_add ( types, item, id, why );

	return report.expect ( fine, why.get ( ) );

}

void tests::harvesting_marks_reach_the_game ( check& report ) {

	code::model made;
	code::problems problems;

	if ( !report.expect ( generator_build ( "struct [[lathe::component]] sign { [[lathe::translated]] lathe::text words; lathe::text note; };", "", made, problems ) && problems.errors == 0, "a marked text builds" ) )
		return;

	const code::model_type& sign = made.types [ made.types.count ( ) - 1 ];

	report.expect ( sign.fields [ 0 ].translated && !sign.fields [ 1 ].translated, "and only the marked field is translated" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::translated]] float x; };", "", "lathe::translated stands alone" ), "a number cannot be translated" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::translated ( off )]] lathe::text x; };", "", "lathe::translated stands alone" ), "and the mark takes nothing" );

}

void tests::harvesting_reads_calls_in_code ( check& report ) {

	stock::list < workshop::gathered_text > found;
	stock::writer said;
	stock::text words ( "// screen.say ( \"in.comment\" )\nvoid f ( ) {\n\tscreen.say ( \"menu.play\" );\n\tat->plural ( \"lives\", 2 );\n\tsay ( \"loose\" );\n\tscreen.say ( name );\n\tscreen.label ( \"menu.other\" );\n\tconst char* a = \"screen.say ( \\\"quoted\\\" )\";\n}\n" );

	workshop::harvesting_code ( stock::text ( "module/menu.cpp" ), words, found );

	for ( const workshop::gathered_text& one : found )
		said.add ( one.key ).letter ( ':' ).number ( one.line ).letter ( ' ' );

	report.same ( said.take ( ), "menu.play:3 lives:4 ", "only calls that name a key count, not comments, quotes or other calls" );
	found.clear ( );
	said.clear ( );
	workshop::harvesting_code ( stock::text ( "module/guard.cpp" ), stock::text ( "void f ( ) { out.caption ( \"halt\", \"guard\", 2.0f ); out.caption ( \"door\" ); screen.say ( \"one\", \"two\" ); }" ), found );

	for ( const workshop::gathered_text& one : found )
		said.add ( one.key ).letter ( ' ' );

	report.same ( said.take ( ), "halt guard door one ", "a caption names its text and who says it" );
	report.same ( workshop::harvesting_words ( stock::text ( "menu.new_game" ) ), "New game", "a new text says what its key does" );
	report.same ( workshop::harvesting_words ( stock::text ( "quit" ) ), "Quit", "with no group as well" );

}

void tests::harvesting_adds_what_is_missing ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) || !harvesting_type ( bench, report ) )
		return;

	build_write ( bench.files.game, "module/menu.cpp", "void f ( ) { screen.say ( \"menu.play\" ); screen.say ( \"menu.quit\" ); screen.say ( \"menu.play\" ); }\n" );
	build_write ( bench.files.game, "project/market.scene", "lathe scene 1\n@1 entity\n@1 sign.words \"sign.fresh_fish\"\n@1 sign.note \"sign.not_this\"\n@2 entity\n@2 sign.words \"Fish today\"\n" );
	build_write ( bench.files.game, "data/items/net.json", "{\n  \"title\": \"item.net\"\n}\n" );

	stock::text before = translating_words ( bench, "strings/en.strings" );
	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, "strings_gather" );
	stock::text after = translating_words ( bench, "strings/en.strings" );

	report.expect ( ran.fine && ran.message == "added 3 texts to English, and 1 name is not a key", ran.message.get ( ) );
	report.expect ( after.find ( "string menu.play \"Play\"\n" ) >= 0 && after.find ( "string sign.fresh_fish \"Fresh fish\"\n" ) >= 0 && after.find ( "string item.net \"Net\"\n" ) >= 0, after.get ( ) );
	report.expect ( after.starts ( before.get ( ) ) && after.find ( "not_this" ) < 0, "nothing else in the table changes" );
	report.expect ( ran.value.find ( "sign.fresh_fish\tproject/market.scene:3\n" ) >= 0 && ran.value.find ( "Fish today\tproject/market.scene:6\tnot added" ) >= 0, ran.value.get ( ) );
	ran = workshop::actions_command ( bench.registry, bench.at, "strings_gather" );
	report.expect ( ran.fine && ran.message.starts ( "no text is missing" ), ran.message.get ( ) );
	workshop::journal_undo ( bench.scene.doc );
	report.expect ( translating_words ( bench, "strings/en.strings" ) == before, "one undo takes all of them back" );

}

void tests::harvesting_lists_what_nothing_uses ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) || !harvesting_type ( bench, report ) )
		return;

	build_write ( bench.files.game, "module/menu.cpp", "void f ( ) { screen.say ( \"menu.quit\" ); screen.plural ( \"lives\", 2 ); }\n" );

	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, "strings_unused" );

	report.expect ( ran.fine && ran.message == "2 texts are not used", ran.message.get ( ) );
	report.same ( ran.value, "menu.resume\nscore\n", "the texts no code, scene or data names" );
	build_write ( bench.files.game, "sounds/halt.captions", "lathe captions 1\nspeech \"score\" at 1 by \"menu.resume\"\n" );
	ran = workshop::actions_command ( bench.registry, bench.at, "strings_unused" );
	report.expect ( ran.fine && ran.value.empty ( ), "a captions file uses its texts and the names of who speaks" );
	bench.opened.strings = stock::text ( );
	ran = workshop::actions_command ( bench.registry, bench.at, "strings_gather" );
	report.expect ( !ran.fine && !ran.message.empty ( ), "a game with no string tables says so" );

}

void tests::harvesting_tests ( suite& into ) {

	into.add ( "harvesting_marks_reach_the_game", harvesting_marks_reach_the_game );
	into.add ( "harvesting_reads_calls_in_code", harvesting_reads_calls_in_code );
	into.add ( "harvesting_adds_what_is_missing", harvesting_adds_what_is_missing );
	into.add ( "harvesting_lists_what_nothing_uses", harvesting_lists_what_nothing_uses );

}