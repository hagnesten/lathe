#include "tests/keying_tests/keying_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/build_tests/build_tests.h"
#include "gui/widgets/keys/keys.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::keying_sets_saves_and_loads_shortcuts ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-shortcuts", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	workshop::actions_builtin ( registry );
	report.expect ( !workshop::actions_command ( registry, at, "shortcut_set action=edit_undo keys=Ctrl+U" ).fine, "without a registry to change there are no shortcuts to set" );

	at.registry = &registry;
	at.shortcuts = stock::path_join ( root, "settings/shortcuts.lines" );

	workshop::action_result set = workshop::actions_command ( registry, at, "shortcut_set action=edit_undo keys=Ctrl+U" );

	report.expect ( set.fine && set.message == "edit_undo runs on Ctrl+U" && workshop::actions_find ( registry, "edit_undo" )->shortcut == "Ctrl+U" && workshop::actions_find ( registry, "edit_undo" )->standard == "Ctrl+Z", "shortcut_set gives an action new keys, keeping its standard ones in mind" );

	workshop::action_result taken = workshop::actions_command ( registry, at, "shortcut_set action=edit_redo keys=Ctrl+U" );

	report.expect ( !taken.fine && taken.message == "Ctrl+U already runs edit_undo", "keys another action has are refused" );
	report.expect ( !workshop::actions_command ( registry, at, "shortcut_set action=edit_redo keys=\"Shift+Ctrl+Y\"" ).fine && !workshop::actions_command ( registry, at, "shortcut_set action=edit_redo keys=Ctrl+" ).fine && !workshop::actions_command ( registry, at, "shortcut_set action=nothing keys=F5" ).fine, "and so are keys out of order, keys with no key and actions that do not exist" );
	report.expect ( workshop::actions_command ( registry, at, "shortcut_set action=entity_destroy" ).fine && workshop::actions_find ( registry, "entity_destroy" )->shortcut.empty ( ), "leaving the keys out takes the shortcut away" );
	report.expect ( workshop::keying_chord_fine ( "Ctrl+Shift+Alt+F5" ) && workshop::keying_chord_fine ( "Delete" ) && !workshop::keying_chord_fine ( "Alt+Ctrl+K" ), "modifiers come as Ctrl, Shift and Alt, in that order" );

	stock::list < uint8_t > bytes;

	os::file_load ( at.shortcuts, bytes );

	stock::text written ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	report.expect ( written == "lathe shortcuts 1\nshortcut entity_destroy \"\"\nshortcut edit_undo \"Ctrl+U\"\n", "only the changed shortcuts are written, in the registry's order" );

	workshop::action_registry fresh;

	workshop::actions_builtin ( fresh );

	int32_t applied = workshop::keying_load ( fresh, at.shortcuts );

	report.expect ( applied == 2 && workshop::actions_find ( fresh, "edit_undo" )->shortcut == "Ctrl+U" && workshop::actions_find ( fresh, "entity_destroy" )->shortcut.empty ( ) && workshop::actions_find ( fresh, "edit_redo" )->shortcut == "Ctrl+Y", "a new editor reads the changed ones back and keeps the others" );

	build_write ( root, "odd.lines", "lathe shortcuts 1\nshortcut gone \"F9\"\nshortcut edit_redo \"F9\"\nnonsense\n" );
	report.expect ( workshop::keying_load ( fresh, stock::path_join ( root, "odd.lines" ) ) == 1 && workshop::actions_find ( fresh, "edit_redo" )->shortcut == "F9", "lines for actions that are gone, or that make no sense, are passed over" );
	os::folder_remove_tree ( root );

}

void tests::keying_view_edits_shortcuts ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );
	at.registry = &registry;

	uint64_t one = workshop::journal_create ( bench.doc );

	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=shortcuts" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( shell_field ( made, "Ctrl+Z" ) && shell_node ( made, gui::node_kind::TEXT, "Undo" ) && shell_hinted ( made, "Search actions" ), "the Shortcuts view lists every action with its keys in a field" );
	made.shortcuts_folded.push ( stock::text ( "Edit" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !shell_field ( made, "Ctrl+Z" ) && shell_field ( made, "Ctrl+S" ), "a folded menu hides its own actions and no others" );
	made.shortcuts_search = stock::text ( "edit_" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* undo = shell_field ( made, "Ctrl+Z" );

	if ( !report.expect ( undo != nullptr, "searching for edit_ keeps Undo" ) )
		return;

	gui::node target = *undo;

	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );

	const gui::node* waiting = shell_field ( made, KEYS_WAITING );

	report.expect ( waiting && waiting->focused && waiting->ink == gui::tone::ACCENT && made.ui.focus != 0 && made.shortcut_picked == "edit_undo", "clicking an action's keys waits for keys to be pressed" );

	made.ui.keys.typed = stock::text ( "B" );
	made.ui.keys.chord = stock::text ( "Ctrl+B" );
	shell_frame_at ( made, &target, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( workshop::actions_find ( registry, "edit_undo" )->shortcut == "Ctrl+B" && made.log.back ( ).starts ( "shortcut_set action=\"edit_undo\" keys=\"Ctrl+B\"" ) && made.ui.focus == 0 && shell_field ( made, "Ctrl+B" ), "pressing them runs shortcut_set and the field shows them" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( one ).add ( " field=health.amount values=\"2\"" ).get ( ) ).get ( ) );
	report.expect ( workshop::shell_shortcut ( made, "Ctrl+B" ) && made.log.back ( ).starts ( "edit_undo" ) && !workshop::shell_shortcut ( made, "Ctrl+Z" ), "and the new keys run the action while the old ones no longer do" );

	made.shortcuts_search = stock::text ( "edit_" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* redo = shell_field ( made, "Ctrl+Y" );

	if ( !report.expect ( redo != nullptr, "the other actions keep their keys" ) )
		return;

	target = *redo;
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	made.ui.keys.chord = stock::text ( "Escape" );
	made.ui.keys.escape = true;
	shell_frame_at ( made, &target, false );
	report.expect ( workshop::actions_find ( registry, "edit_redo" )->shortcut == "Ctrl+Y" && made.ui.focus == 0 && shell_field ( made, "Ctrl+Y" ) && made.shortcut_picked == "edit_redo", "Escape stops waiting and leaves the keys as they were" );

	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	made.ui.keys.chord = stock::text ( "Ctrl+B" );
	shell_frame_at ( made, &target, false );
	report.expect ( workshop::actions_find ( registry, "edit_redo" )->shortcut == "Ctrl+Y" && made.status.find ( "Ctrl+B already runs edit_undo" ) >= 0, "keys another action has are refused, the reason in the status bar" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( keying_button ( made, "Clear" ) && !keying_button ( made, "Reset" ) && keying_button ( made, "Reset all" ), "the picked action offers Clear, and Reset all is there while any keys differ" );
	shell_click ( made, gui::node_kind::BUTTON, "Clear" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( workshop::actions_find ( registry, "edit_redo" )->shortcut.empty ( ) && shell_hinted ( made, "none" ) && made.log.back ( ).starts ( "shortcut_set action=\"edit_redo\"" ), "Clear takes its shortcut away" );

	const gui::node* reset = keying_button ( made, "Reset" );

	if ( !report.expect ( reset != nullptr && !keying_button ( made, "Clear" ), "and then offers Reset instead" ) )
		return;

	target = *reset;
	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	report.expect ( workshop::actions_find ( registry, "edit_redo" )->shortcut == "Ctrl+Y" && made.log.back ( ).starts ( "shortcut_reset action=\"edit_redo\"" ), "Reset gives it its own keys back through shortcut_reset" );

	shell_click ( made, gui::node_kind::BUTTON, "Reset all" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( workshop::actions_find ( registry, "edit_undo" )->shortcut == "Ctrl+Z" && !shell_node ( made, gui::node_kind::BUTTON, "Reset all" ), "Reset all gives every action its own keys and goes away" );

	made.shortcuts_search = stock::text ( "redo" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "Ctrl+Y" ) && !shell_field ( made, "Ctrl+Z" ), "searching keeps the actions whose title, name or keys hold the words" );

	workshop::shell_act ( made, "view_show view=scene" );
	made.shortcuts_search = stock::text ( "edit_" );
	workshop::shell_act ( made, "view_show view=shortcuts" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	redo = shell_field ( made, "Ctrl+Y" );

	if ( !report.expect ( redo != nullptr, "the view shows again" ) )
		return;

	target = *redo;
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	report.expect ( made.ui.focus != 0 && shell_field ( made, KEYS_WAITING ), "and its keys can be clicked again" );
	workshop::shell_act ( made, "view_show view=scene" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.ui.focus == 0, "a field that is no longer shown gives up the keyboard, so shortcuts work again" );

}

const gui::node* tests::keying_button ( const workshop::shell& made, const char* words ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::BUTTON && one.words == words )
			return &one;

	return nullptr;

}

void tests::keying_resets_shortcuts ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;

	workshop::actions_builtin ( registry );
	at.registry = &registry;
	workshop::actions_command ( registry, at, "shortcut_set action=edit_undo keys=Ctrl+U" );
	workshop::actions_command ( registry, at, "shortcut_set action=edit_redo keys=Ctrl+Z" );

	workshop::action_result blocked = workshop::actions_command ( registry, at, "shortcut_reset action=edit_undo" );

	report.expect ( !blocked.fine && blocked.message == "Ctrl+Z already runs edit_redo" && workshop::actions_find ( registry, "edit_undo" )->shortcut == "Ctrl+U", "an action's own keys are not given back while another action has them" );

	workshop::action_result back = workshop::actions_command ( registry, at, "shortcut_reset action=edit_redo" );

	report.expect ( back.fine && back.message == "edit_redo runs on Ctrl+Y again" && workshop::actions_find ( registry, "edit_redo" )->shortcut == "Ctrl+Y", "shortcut_reset gives one action its own keys back" );
	report.expect ( !workshop::actions_command ( registry, at, "shortcut_reset action=nothing" ).fine, "and refuses an action that does not exist" );

	workshop::actions_command ( registry, at, "shortcut_set action=entity_destroy" );

	workshop::action_result all = workshop::actions_command ( registry, at, "shortcut_reset" );
	bool own = true;

	for ( const workshop::action_definition& one : registry.actions )
		own = own && one.shortcut == one.standard;

	report.expect ( all.fine && all.message == "every action has its own shortcut again" && own && workshop::actions_find ( registry, "entity_destroy" )->shortcut == "Delete", "with no action named it gives every action its own keys back" );

	workshop::action_context none;

	report.expect ( !workshop::actions_command ( registry, none, "shortcut_reset" ).fine, "and there is nothing to reset without a registry" );

}

void tests::keying_exports_and_imports ( check& report ) {

	workshop::action_registry first;
	workshop::action_registry second;
	workshop::action_context from;
	workshop::action_context to;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-shared-keys", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text file = stock::path_join ( root, KEYING_FILE );
	stock::text line = stock::writer ( ).add ( "shortcut_import path=" ).add ( workshop::actions_quoted ( file ) ).take ( );

	workshop::actions_builtin ( first );
	workshop::actions_builtin ( second );
	from.registry = &first;
	to.registry = &second;
	to.shortcuts = stock::path_join ( root, "kept/" KEYING_FILE );

	workshop::actions_command ( first, from, "shortcut_set action=edit_undo" );
	workshop::actions_command ( first, from, "shortcut_set action=edit_redo keys=Ctrl+Z" );
	workshop::actions_command ( first, from, "shortcut_set action=edit_undo keys=Ctrl+Y" );
	workshop::actions_command ( second, to, "shortcut_set action=entity_destroy" );

	workshop::action_result out = workshop::actions_command ( first, from, stock::writer ( ).add ( "shortcut_export path=" ).add ( workshop::actions_quoted ( root ) ).get ( ) );

	report.expect ( out.fine && os::file_exists ( file ), out.message.get ( ) );

	workshop::action_result in = workshop::actions_command ( second, to, line.get ( ) );

	report.expect ( in.fine && in.message.starts ( "2 shortcuts taken from " ), in.message.get ( ) );
	report.expect ( workshop::actions_find ( second, "edit_undo" )->shortcut == "Ctrl+Y" && workshop::actions_find ( second, "edit_redo" )->shortcut == "Ctrl+Z", "two actions that traded keys arrive traded" );
	report.expect ( workshop::actions_find ( second, "entity_destroy" )->shortcut == "Delete", "an action the file does not name gets its own keys back" );

	workshop::action_registry later;

	workshop::actions_builtin ( later );
	report.expect ( workshop::keying_load ( later, to.shortcuts ) == 2 && workshop::actions_find ( later, "edit_undo" )->shortcut == "Ctrl+Y", "and the next start has them too" );

	build_write ( root, KEYING_FILE, "lathe scene 1\n" );
	in = workshop::actions_command ( second, to, line.get ( ) );
	report.expect ( !in.fine && in.message.find ( "does not hold shortcuts" ) >= 0 && workshop::actions_find ( second, "edit_undo" )->shortcut == "Ctrl+Y", "a file of another kind is refused and changes nothing" );
	report.expect ( !workshop::actions_command ( second, to, "shortcut_import path=nowhere/none.lines" ).fine, "and so is a file that is not there" );
	os::folder_remove_tree ( root );

}

void tests::keying_view_finds_by_keys ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	bench.at.registry = &bench.registry;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=shortcuts" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* finder = shell_hinted ( made, "Find by keys" );

	if ( !report.expect ( finder != nullptr, "the view has a field to find an action by its keys" ) )
		return;

	gui::node target = *finder;

	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	made.ui.keys.chord = stock::text ( "Ctrl+Y" );
	shell_frame_at ( made, &target, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.shortcuts_keys == "Ctrl+Y" && shell_node ( made, gui::node_kind::TEXT, "Redo" ) && !shell_field ( made, "Ctrl+Z" ), "pressing keys leaves only the action they run" );
	report.expect ( workshop::actions_find ( bench.registry, "edit_redo" )->shortcut == "Ctrl+Y", "and changes no shortcut" );

	made.shortcuts_keys = stock::text ( "Ctrl+Shift+Alt+F9" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No action runs on Ctrl+Shift+Alt+F9" ) != nullptr, "keys nothing runs on are said to be free" );

	shell_click ( made, gui::node_kind::BUTTON, "Show all" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.shortcuts_keys.empty ( ) && shell_field ( made, "Ctrl+Z" ), "Show all brings the rest back" );

	shell_click ( made, gui::node_kind::BUTTON, "Import..." );
	report.expect ( made.settings_browse == KEYING_BROWSE "import", "Import asks for a file with the dialog" );
	shell_click ( made, gui::node_kind::BUTTON, "Export..." );
	report.expect ( made.settings_browse == KEYING_BROWSE "export", "and Export for a folder" );

}

void tests::keying_tests ( suite& into ) {

	into.add ( "keying_exports_and_imports", keying_exports_and_imports );
	into.add ( "keying_view_finds_by_keys", keying_view_finds_by_keys );

	into.add ( "keying_sets_saves_and_loads_shortcuts", keying_sets_saves_and_loads_shortcuts );
	into.add ( "keying_view_edits_shortcuts", keying_view_edits_shortcuts );
	into.add ( "keying_resets_shortcuts", keying_resets_shortcuts );

}