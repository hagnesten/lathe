#include "tests/presetting_tests/presetting_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"

void tests::presetting_reads_writes_and_places_lines ( check& report ) {

	const char* text = "lathe presets 1\ntype game::lamp\npreset Warm glow\nlamp.color 1.0 0.6 0.3 1.0\nlamp.range 9.0\npreset Cold\nlamp.color 0.4 0.6 1.0 1.0\ndefault Cold\n";
	workshop::preset_file read;

	report.expect ( workshop::presetting_parse ( text, stock::length ( text ), read ) && read.type == "game::lamp" && read.presets.count ( ) == 2 && read.presets [ 0 ].name == "Warm glow" && read.presets [ 0 ].lines == "lamp.color 1.0 0.6 0.3 1.0\nlamp.range 9.0\n" && read.fallback == "Cold", "a presets file holds its component, each preset's lines and the default" );
	report.expect ( workshop::presetting_write ( read ) == text, "and writes back the same" );
	report.expect ( !workshop::presetting_parse ( "lathe scene 1\n", 14, read ), "another file is refused" );
	report.expect ( workshop::presetting_strip ( stock::text ( "@42 lamp.range 9.0\n@42 lamp.on true\n" ) ) == "lamp.range 9.0\nlamp.on true\n" && workshop::presetting_place ( stock::text ( "lamp.range 9.0\n" ), 7 ) == "@7 lamp.range 9.0\n", "lines lose their entity when kept and gain one when applied" );
	report.expect ( workshop::presetting_path ( stock::text ( "p" ), stock::text ( "game::lamp" ) ).ends ( "game..lamp.presets" ), "a namespaced component makes a file name Windows takes" );

}

void tests::presetting_saves_applies_and_starts_new_components ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "presetting", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );
	uint64_t three = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "4" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	stock::writer save;

	save.add ( "preset_save id=@" ).natural ( one ).add ( " type=health name=\"Strong one\"" );

	workshop::action_result saved = workshop::actions_command ( registry, at, save.get ( ) );

	report.expect ( saved.fine, saved.message.get ( ) );

	int32_t steps = bench.doc.steps.count ( );
	stock::writer apply;
	stock::writer kept;

	apply.add ( "preset_apply type=health name=\"Strong one\" ids=@" ).natural ( two );
	kept.letter ( '@' ).natural ( two ).add ( " health.amount 4" );
	report.expect ( workshop::actions_command ( registry, at, apply.get ( ) ).fine && journal_text ( bench ).find ( kept.get ( ) ) >= 0 && bench.doc.steps.count ( ) == steps + 1, "applying adds the component with the preset's values, as one step" );
	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( journal_text ( bench ).find ( kept.get ( ) ) < 0, "and undo takes it back" );

	report.expect ( workshop::actions_command ( registry, at, "preset_default type=health name=\"Strong one\"" ).fine, "a preset becomes the default" );

	stock::writer add;
	stock::writer started;

	add.add ( "component_add id=@" ).natural ( three ).add ( " type=health" );
	started.letter ( '@' ).natural ( three ).add ( " health.amount 4" );

	workshop::action_result added = workshop::actions_command ( registry, at, add.get ( ) );

	report.expect ( added.fine && journal_text ( bench ).find ( started.get ( ) ) >= 0 && added.message == "added from the default preset", "a component added afterwards starts from the default preset" );

	workshop::action_result listed = workshop::actions_command ( registry, at, "preset_list" );

	report.expect ( listed.fine && listed.value == "health Strong one *", "presets are listed with the default marked" );
	report.expect ( !workshop::actions_command ( registry, at, "preset_apply type=health name=Weak" ).fine && !workshop::actions_command ( registry, at, "preset_default type=player name=x" ).fine && !workshop::actions_command ( registry, at, "preset_save id=@1 type=no_such name=x" ).fine, "a missing preset, a tag and an unknown component are refused" );
	report.expect ( workshop::actions_command ( registry, at, "preset_delete type=health name=\"Strong one\"" ).fine && workshop::actions_command ( registry, at, "preset_list" ).value.empty ( ), "deleting the last preset leaves none" );
	os::folder_remove_tree ( root );

}

void tests::presetting_view_lists_and_applies ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "presetting view", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "6" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "preset_save id=@" ).natural ( one ).add ( " type=health name=Six" ).get ( ) ).get ( ) );
	workshop::shell_act ( made, "view_show view=presets" );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "selection_set ids=@" ).natural ( two ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	bool listed = false;
	const gui::node* apply = nullptr;

	for ( const gui::node& node : made.ui.nodes ) {

		listed = listed || node.words == "Six";

		if ( node.tip == "Apply to the selected entities" || node.words == "Apply to the selected entities" )
			apply = &node;

	}

	report.expect ( listed, "the Presets view lists the preset under its component" );

	if ( !report.expect ( apply != nullptr, "with an apply button" ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	gui::node pressed = *apply;
	stock::writer kept;

	kept.letter ( '@' ).natural ( two ).add ( " health.amount 6" );
	shell_frame_at ( made, &pressed, false );
	shell_frame_at ( made, &pressed, true );
	shell_frame_at ( made, &pressed, false );
	report.expect ( journal_text ( bench ).find ( kept.get ( ) ) >= 0, "clicking it applies the preset to the selected entity" );
	os::folder_remove_tree ( root );

}

void tests::presetting_tests ( suite& into ) {

	into.add ( "presetting_reads_writes_and_places_lines", presetting_reads_writes_and_places_lines );
	into.add ( "presetting_saves_applies_and_starts_new_components", presetting_saves_applies_and_starts_new_components );
	into.add ( "presetting_view_lists_and_applies", presetting_view_lists_and_applies );

}