#include "workshop/views/importing/importing.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/makers/makers.h"
#include "workshop/naming/naming.h"
#include "workshop/querying/querying.h"
#include "workshop/remarks/remarks.h"
#include "workshop/views/content/content.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/tab/tab.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::views_importing ( shell& made ) {

	gui::context& ui = made.ui;
	tuning_state& tuning = made.tuning;
	stock::text wanted;

	if ( tuning.over != made.selected )
		tuning.path = stock::text ( );

	if ( tuning.path.empty ( ) || !made.at || !made.at->game )
		return false;

	views_importing_head ( made );

	int32_t body = gui::scroller ( ui, "import rows", INSPECTOR_ROW_GAP, made.look.space );
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float most = last && last->width > 0.0f ? last->width - made.look.space * 2.0f : INSPECTOR_NAME_WIDTH * 2.0f;

	gui::grow ( ui, body, 1.0f );

	if ( !( tuning.read_for == tuning.path ) || ui.frame - tuning.read_at >= TUNING_REFRESH ) {

		tuning_read ( *made.at, tuning );
		tuning.read_for = tuning.path;
		tuning.read_at = ui.frame;

	}

	if ( tuning.moves ) {

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "A moving picture is used as it is, with all its frames" ), most ).get ( ), gui::tone::TEXT_DIM );

	} else if ( tuning_whole ( tuning.path ) ) {

		views_importing_rows ( made, wanted );
		views_importing_presets ( made, wanted );

		if ( tuning.folder )
			views_importing_rules ( made, wanted );

	} else if ( content::known_has ( content::kinds_of ( tuning.path ) ) ) {

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Aseprite, GIF and Photoshop files are used as they are, with their layers and frames" ), most ).get ( ), gui::tone::TEXT_DIM );

	}

	if ( content::kinds_of ( tuning.path ) != content::asset_kind::NONE && !tuning.folder )
		views_importing_notes ( made, wanted );

	stock::list < stock::text > users = tuning.users;
	stock::list < stock::text > uses = tuning.uses;

	views_importing_links ( made, "Used by", users, true );

	if ( !users.empty ( ) )
		views_importing_instead ( made, stock::text ( ), wanted );
	else if ( tuning.unused )
		gui::tip ( ui, gui::label ( ui, "Nothing uses this file", gui::tone::TEXT_DIM ), "No scene, material or code of the game names it" );

	views_importing_links ( made, "Uses", uses, true );
	views_importing_links ( made, "Named but missing", tuning.missing, false );

	if ( !tuning.lost.empty ( ) )
		views_importing_instead ( made, tuning.lost, wanted );

	gui::end ( ui );

	if ( wanted.empty ( ) )
		return true;

	shell_act ( made, wanted.get ( ) );
	tuning.read_for = stock::text ( );
	tuning.lost = stock::text ( );
	tuning.sought = stock::text ( );
	tuning.others.clear ( );

	return true;

}

void workshop::views_importing_head ( shell& made ) {

	gui::context& ui = made.ui;
	tuning_state& tuning = made.tuning;
	stock::text folder = stock::path_parent ( tuning.path );
	stock::text inside = querying_relative ( browsing_root ( *made.at->game ), folder );
	gui::glyph shape = gui::glyph::FILE;
	float color [ 4 ] = { };

	views_content_mark ( tuning.path, listing_kind_of ( tuning.path, false ), shape, color );

	int32_t head = gui::column ( ui, "file head", INSPECTOR_ROW_GAP, made.look.space_small );

	ui.nodes [ head ].inset = made.look.space_small;

	int32_t line = gui::row ( ui, "file name", made.look.space_small );
	int32_t named = gui::label ( ui, stock::path_name ( tuning.path ).get ( ) );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::with_icon ( ui, named, shape, gui::tone::TEXT_DIM );
	gui::grow ( ui, named, 1.0f );
	gui::keep_start ( ui, named );
	ui.nodes [ named ].want_height = made.look.control_height;

	if ( shell_icon_tool ( made, "Back to the selection", "", gui::glyph::CLOSE, gui::tone::NONE ) )
		tuning.path = stock::text ( );

	gui::end ( ui );

	if ( makers_of ( content::kinds_of ( tuning.path ) ) >= 0 )
		views_importing_edit ( made );

	if ( content::kinds_of ( tuning.path ) == content::asset_kind::MODEL )
		views_importing_export ( made );

	if ( content::kinds_of ( tuning.path ) != content::asset_kind::NONE && !made.at->game->vault.empty ( ) )
		views_importing_vault ( made );

	if ( tuning_whole ( tuning.path ) && !tuning.moves ) {

		stock::text whole = stock::writer ( ).add ( "All in " ).add ( inside.empty ( ) || inside == "." ? stock::text ( "the game" ) : inside ).take ( );
		bool before = tuning.folder;

		gui::row ( ui, "file or folder", 2.0f );

		if ( gui::tab ( ui, "file page", "This file", !tuning.folder, false ) )
			tuning.folder = false;

		if ( gui::tab ( ui, "folder page", whole.get ( ), tuning.folder, false ) )
			tuning.folder = true;

		gui::end ( ui );

		if ( before != tuning.folder )
			tuning.read_for = stock::text ( );

	}

	gui::end ( ui );

}

stock::text workshop::views_importing_line ( const shell& made, action_line& line ) {

	const tuning_state& tuning = made.tuning;
	stock::text place = tuning.folder ? stock::path_parent ( tuning.path ) : tuning.path;

	return line.text ( "files", place ).text ( "kind", content::kinds_name ( content::kinds_of ( tuning.path ) ) ).take ( );

}

void workshop::views_importing_rows ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const tuning_state& tuning = made.tuning;
	stock::text here = tuning.folder ? stock::path_parent ( tuning.path ) : tuning.path;

	for ( const content::settled_setting& one : tuning.settled ) {

		bool own = one.from == here;
		int32_t row = gui::row ( ui, one.rule->name, made.look.space );
		int32_t name = gui::label ( ui, one.rule->title, own ? gui::tone::TEXT : gui::tone::TEXT_DIM );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
		gui::keep_start ( ui, name );
		ui.nodes [ name ].tip = stock::text ( one.rule->tip );

		int32_t control = ui.nodes.count ( );
		stock::text chosen;

		if ( content::known_truth ( *one.rule ) ) {

			if ( gui::check ( ui, one.rule->name, one.value == "yes" ) )
				chosen = stock::text ( one.value == "yes" ? "no" : "yes" );

			gui::space ( ui, "after", 1.0f );

		} else if ( content::known_typed ( *one.rule ) ) {

			stock::text typed;
			gui::field_end how = gui::text_field ( ui, one.rule->name, one.value.get ( ), typed );

			gui::grow ( ui, control, 1.0f );

			if ( gui::field_kept ( how ) && !( typed == one.value ) )
				wanted = views_importing_line ( made, action_line ( "import_set" ).text ( "name", one.rule->name ).text ( "value", typed ) );

		} else {

			stock::list < stock::text > titles;
			int32_t picked = -1;
			int32_t now = content::known_option ( *one.rule, one.value.get ( ) );

			for ( int32_t i = 0; i < KNOWN_OPTIONS_MOST && one.rule->options [ i ]; i++ )
				titles.push ( naming_label ( one.rule->options [ i ] ) );

			if ( gui::choice ( ui, one.rule->name, titles [ now ].get ( ), titles, picked ) && picked >= 0 && picked != now )
				chosen = stock::text ( one.rule->options [ picked ] );

			gui::grow ( ui, control, 1.0f );

		}

		if ( !own && !one.from.empty ( ) )
			ui.nodes [ control ].tip = stock::writer ( ).add ( "Set for all in " ).add ( stock::path_name ( one.from ) ).take ( );

		if ( !chosen.empty ( ) )
			wanted = views_importing_line ( made, action_line ( "import_set" ).text ( "name", one.rule->name ).text ( "value", chosen ) );

		int32_t undo = ui.nodes.count ( );

		if ( shell_icon_tool ( made, "Use the folder's setting", "import_set", gui::glyph::UNDO, gui::tone::NONE, own ) )
			wanted = views_importing_line ( made, action_line ( "import_set" ).text ( "name", one.rule->name ) );

		ui.nodes [ undo ].want_width = made.look.control_height;
		ui.nodes [ undo ].want_height = made.look.control_height;
		gui::end ( ui );

	}

}

void workshop::views_importing_presets ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	tuning_state& tuning = made.tuning;
	stock::list < stock::text > names;
	stock::text typed;
	int32_t picked = -1;

	for ( const preset_record& one : tuning.presets.presets )
		names.push ( one.name );

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t line = gui::column ( ui, "presets line", 0.0f, 0.0f, i );

		ui.nodes [ line ].fill = i == 1 ? gui::tone::BORDER : gui::tone::NONE;
		ui.nodes [ line ].want_height = i == 1 ? 1.0f : made.look.space_small;
		gui::end ( ui );

	}

	if ( !names.empty ( ) ) {

		int32_t row = gui::row ( ui, "preset row", made.look.space );
		int32_t name = gui::label ( ui, "Preset", gui::tone::TEXT_DIM );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
		gui::keep_start ( ui, name );

		int32_t control = ui.nodes.count ( );

		if ( gui::choice ( ui, "import preset", "Apply a preset", names, picked ) && picked >= 0 && picked < names.count ( ) )
			wanted = views_importing_line ( made, action_line ( "import_preset_apply" ).text ( "name", names [ picked ] ) );

		gui::grow ( ui, control, 1.0f );
		gui::end ( ui );

	}

	int32_t row = gui::row ( ui, "preset save", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t field = ui.nodes.count ( );
	gui::field_end how = gui::text_field ( ui, "import preset name", tuning.typed.get ( ), typed );

	gui::field_hint ( ui, field, "Name of a new preset" );
	gui::grow ( ui, field, 1.0f );

	if ( gui::field_kept ( how ) )
		tuning.typed = typed;

	if ( ( shell_button ( made, "Save preset", "import_preset_save" ) || how == gui::field_end::ENTERED ) && !tuning.typed.empty ( ) ) {

		wanted = views_importing_line ( made, action_line ( "import_preset_save" ).text ( "name", tuning.typed ) );
		tuning.typed = stock::text ( );

	}

	gui::end ( ui );

}

void workshop::views_importing_rules ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	tuning_state& tuning = made.tuning;
	stock::text folder = stock::path_parent ( tuning.path );
	int32_t title = gui::label ( ui, "Rules for files by name", gui::tone::TEXT_DIM );
	stock::text typed;

	ui.nodes [ title ].want_height = made.look.control_height;
	gui::tip ( ui, title, "Rename, folder, label and skip act when a file is imported here; a setting counts at once for every file here with such a name" );

	if ( !tuning.rules_why.empty ( ) ) {

		int32_t row = gui::label ( ui, tuning.rules_why.get ( ), gui::tone::WARNING );

		gui::keep_start ( ui, row );
		ui.nodes [ row ].tip = tuning.rules_why;

		return;

	}

	for ( int32_t i = 0; i < tuning.rules.count ( ); i++ ) {

		content::import_rule rule = tuning.rules [ i ];
		int32_t row = gui::row ( ui, "rule", made.look.space_small, 0.0f, i );

		gui::align ( ui, row, gui::node_align::CENTER );

		if ( views_importing_ruled ( made, i, rule ) )
			wanted = action_line ( "import_rule" ).text ( "match", rule.match ).text ( "does", rule.word ).text ( "with", rule.value ).number ( "place", i + 1 ).text ( "folder", folder ).take ( );

		int32_t away = ui.nodes.count ( );

		if ( shell_icon_tool ( made, "Take this rule away", "import_rule_drop", gui::glyph::CLOSE, gui::tone::NONE ) )
			wanted = action_line ( "import_rule_drop" ).number ( "place", i + 1 ).text ( "folder", folder ).take ( );

		ui.nodes [ away ].want_width = made.look.control_height;
		ui.nodes [ away ].want_height = made.look.control_height;
		gui::end ( ui );

	}

	int32_t fresh = ui.nodes.count ( );
	gui::field_end how = gui::text_field ( ui, "new rule", tuning.ruling.get ( ), typed );

	gui::field_hint ( ui, fresh, "Add a rule: a file name such as SM_*" );

	if ( !gui::field_kept ( how ) || typed == tuning.ruling )
		return;

	tuning.ruling = stock::text ( );

	if ( !typed.empty ( ) )
		wanted = action_line ( "import_rule" ).text ( "does", "rename" ).text ( "match", typed ).text ( "with", content::ruling_stars ( typed ) == 1 ? stock::text ( "*" ) : content::ruling_stars ( typed ) == 0 ? typed : stock::path_name ( tuning.path ) ).text ( "folder", folder ).take ( );

}

bool workshop::views_importing_ruled ( shell& made, int32_t place, content::import_rule& rule ) {

	const char* const deeds [ IMPORTING_DEEDS ] = { "rename", "folder", "label", "skip" };
	const char* const titles [ IMPORTING_DEEDS ] = { "Rename to", "Put in folder", "Label", "Leave out" };
	const char* const starts [ IMPORTING_DEEDS ] = { "*", "source", "new", "" };
	const char* const hints [ IMPORTING_DEEDS ] = { "New name", "Folder", "Label", "" };
	gui::context& ui = made.ui;
	stock::list < stock::text > named;
	stock::text typed;
	int32_t now = 0;
	int32_t picked = -1;
	int32_t match = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "rule match", rule.match.get ( ), typed, place ) ) && !( typed == rule.match ) ) {

		rule.match = typed;

		return true;

	}

	gui::size ( ui, match, IMPORTING_MATCH_WIDTH, made.look.control_height );
	ui.nodes [ match ].tip = rule.match;

	for ( int32_t i = 0; i < IMPORTING_DEEDS; i++ ) {

		named.push ( stock::text ( titles [ i ] ) );
		now = rule.word == deeds [ i ] ? i : now;

	}

	for ( int32_t i = 0; i < KNOWN_SETTINGS; i++ ) {

		named.push ( stock::text ( content::known_settings [ i ].title ) );
		now = rule.word == content::known_settings [ i ].name ? IMPORTING_DEEDS + i : now;

	}

	int32_t deed = ui.nodes.count ( );

	if ( gui::choice ( ui, "rule deed", named [ now ].get ( ), named, picked, place ) && picked >= 0 && picked != now ) {

		const content::known_setting* setting = picked >= IMPORTING_DEEDS ? &content::known_settings [ picked - IMPORTING_DEEDS ] : nullptr;

		rule.word = stock::text ( setting ? setting->name : deeds [ picked ] );
		rule.value = stock::text ( setting ? setting->options [ setting->options [ 1 ] ? 1 : 0 ] : picked == 0 && content::ruling_stars ( rule.match ) == 0 ? rule.match.get ( ) : starts [ picked ] );

		return true;

	}

	gui::grow ( ui, deed, 1.0f );

	if ( rule.deed == content::rule_deed::SKIP )
		return false;

	int32_t value = ui.nodes.count ( );
	const content::known_setting* setting = rule.deed == content::rule_deed::SETTING ? content::ruling_setting_named ( rule.word ) : nullptr;

	if ( setting && !content::known_typed ( *setting ) ) {

		stock::list < stock::text > options;
		int32_t chosen = -1;
		int32_t held = content::known_option ( *setting, rule.value.get ( ) );

		for ( int32_t i = 0; i < KNOWN_OPTIONS_MOST && setting->options [ i ]; i++ )
			options.push ( naming_label ( setting->options [ i ] ) );

		if ( gui::choice ( ui, "rule value", options [ held ].get ( ), options, chosen, place ) && chosen >= 0 && chosen != held ) {

			rule.value = stock::text ( setting->options [ chosen ] );

			return true;

		}

	} else {

		if ( gui::field_kept ( gui::text_field ( ui, "rule value", rule.value.get ( ), typed, place ) ) && !( typed == rule.value ) ) {

			rule.value = typed;

			return true;

		}

		gui::field_hint ( ui, value, setting ? setting->title : hints [ now ] );
		ui.nodes [ value ].tip = rule.value;

	}

	bool browses = rule.deed == content::rule_deed::FOLDER;

	gui::size ( ui, value, browses ? IMPORTING_MATCH_WIDTH - made.look.control_height - made.look.space_small : IMPORTING_MATCH_WIDTH, made.look.control_height );

	if ( !browses )
		return false;

	int32_t browse = ui.nodes.count ( );

	if ( shell_icon_tool ( made, "Pick the folder", "import_rule", gui::glyph::FOLDER, gui::tone::NONE ) )
		made.tuning.browse = action_line ( "import_rule" ).text ( "does", "folder" ).text ( "match", rule.match ).number ( "place", place + 1 ).text ( "folder", stock::path_parent ( made.tuning.path ) ).take ( );

	gui::size ( ui, browse, made.look.control_height, made.look.control_height );

	return false;

}

void workshop::views_importing_links ( shell& made, const char* words, const stock::list < stock::text >& files, bool there ) {

	gui::context& ui = made.ui;
	stock::text root = browsing_root ( *made.at->game );

	if ( files.empty ( ) )
		return;

	int32_t title = gui::label ( ui, stock::writer ( ).add ( words ).letter ( ' ' ).number ( files.count ( ) ).add ( files.count ( ) == 1 ? " file" : " files" ).take ( ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ title ].want_height = made.look.control_height;

	for ( int32_t i = 0; i < files.count ( ) && i < IMPORTING_LINKS_MOST; i++ ) {

		const stock::text& one = files [ i ];
		stock::text relative = there ? querying_relative ( root, one ) : one;
		gui::glyph shape = gui::glyph::WARNING;
		float color [ 4 ] = { };
		bool tinted = there && views_content_mark ( one, listing_kind_of ( one, false ), shape, color );
		int32_t row = ui.nodes.count ( );

		bool picked = gui::selectable ( ui, relative.get ( ), !there && made.tuning.lost == one, i );

		if ( picked && there ) {

			made.content.folder = stock::path_parent ( one );
			views_content_pick ( made, one, listing_kind_of ( one, false ) );

		} else if ( picked ) {

			made.tuning.lost = made.tuning.lost == one ? stock::text ( ) : one;
			made.tuning.sought = stock::text ( );
			made.tuning.others.clear ( );

		}

		gui::with_icon ( ui, row, shape );
		gui::keep_end ( ui, row );
		ui.nodes [ row ].tip = relative;
		ui.nodes [ row ].tinted = tinted;

		for ( int32_t c = 0; c < 4; c++ )
			ui.nodes [ row ].color [ c ] = color [ c ];

	}

	if ( files.count ( ) > IMPORTING_LINKS_MOST )
		gui::label ( ui, stock::writer ( ).add ( "and " ).number ( files.count ( ) - IMPORTING_LINKS_MOST ).add ( " more" ).take ( ).get ( ), gui::tone::TEXT_DIM );

}

void workshop::views_importing_notes ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	tuning_state& tuning = made.tuning;
	action_line start = action_line ( "content_note" ).text ( "files", tuning.path );

	ui.nodes [ gui::label ( ui, "Notes", gui::tone::TEXT_DIM ) ].want_height = made.look.control_height;

	for ( int32_t i = 0; i < tuning.notes.count ( ); i++ ) {

		const content::asset_setting& one = tuning.notes [ i ];
		int32_t row = gui::row ( ui, one.name.get ( ), made.look.space, 0.0f, i );
		int32_t name = gui::label ( ui, one.name.get ( ) );
		stock::text typed;

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
		gui::keep_start ( ui, name );
		ui.nodes [ name ].tip = one.name;

		int32_t field = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "note", one.value.get ( ), typed ) ) && !( typed == one.value ) )
			wanted = action_line ( start ).text ( "name", one.name ).text ( "value", typed ).take ( );

		gui::grow ( ui, field, 1.0f );
		ui.nodes [ field ].tip = one.value;

		int32_t away = ui.nodes.count ( );

		if ( shell_icon_tool ( made, "Take this note away", "content_note", gui::glyph::CLOSE, gui::tone::NONE ) )
			wanted = action_line ( start ).text ( "name", one.name ).take ( );

		ui.nodes [ away ].want_width = made.look.control_height;
		ui.nodes [ away ].want_height = made.look.control_height;
		gui::end ( ui );

	}

	int32_t fresh = ui.nodes.count ( );
	stock::text typed;
	content::asset_setting asked;
	gui::field_end how = gui::text_field ( ui, "new note", tuning.noting.get ( ), typed );

	gui::field_hint ( ui, fresh, "Add a note: author = Kim" );

	if ( !gui::field_kept ( how ) || typed == tuning.noting )
		return;

	tuning.noting = typed;

	if ( remarks_split ( typed, asked ) ) {

		wanted = action_line ( start ).text ( "name", asked.name ).text ( "value", asked.value ).take ( );
		tuning.noting = stock::text ( );

	} else if ( !typed.empty ( ) ) {

		shell_say ( made, "type a note as name = what to keep, with no spaces in the name" );
		made.status_wrong = true;

	}

}

void workshop::views_importing_instead ( shell& made, const stock::text& lost, stock::text& wanted ) {

	gui::context& ui = made.ui;
	tuning_state& tuning = made.tuning;
	stock::text typed;
	int32_t field = ui.nodes.count ( );
	gui::field_end how = gui::text_field ( ui, lost.empty ( ) ? "use instead" : "find missing", tuning.lost == lost ? tuning.sought.get ( ) : "", typed );

	gui::field_hint ( ui, field, lost.empty ( ) ? "Use another file here: type its name" : "Find it: type the name of a file" );
	gui::tip ( ui, field, lost.empty ( ) ? "Every file above names the other file instead; undo puts it back" : "Every file that names the missing one names the other file instead; undo puts it back" );

	bool typing = ui.nodes [ field ].focused;

	if ( typing )
		typed = ui.editing;

	if ( ( typing || gui::field_kept ( how ) ) && !( tuning.lost == lost && typed == tuning.sought ) ) {

		tuning.lost = lost;
		tuning.sought = typed;
		tuning_seek ( *made.at, tuning );

	}

	bool here = tuning.lost == lost;

	for ( int32_t i = 0; here && i < tuning.others.count ( ); i++ ) {

		gui::glyph shape = gui::glyph::FILE;
		float color [ 4 ] = { };
		int32_t row = ui.nodes.count ( );

		views_content_mark ( tuning.others [ i ], listing_kind_of ( tuning.others [ i ], false ), shape, color );

		if ( gui::selectable ( ui, tuning.others [ i ].get ( ), false, IMPORTING_LINKS_MOST + i ) )
			wanted = action_line ( "content_replace" ).text ( "file", lost.empty ( ) ? querying_relative ( browsing_root ( *made.at->game ), tuning.path ) : lost ).text ( "with", tuning.others [ i ] ).take ( );

		gui::with_icon ( ui, row, shape );
		gui::keep_end ( ui, row );
		ui.nodes [ row ].tip = stock::writer ( ).add ( "Use " ).add ( tuning.others [ i ] ).add ( " instead" ).take ( );

	}

	if ( here && !tuning.sought.empty ( ) && tuning.others.empty ( ) )
		gui::label ( ui, "No other file of this kind has that in its name", gui::tone::TEXT_DIM );

}

void workshop::views_importing_vault ( shell& made ) {

	gui::context& ui = made.ui;
	const char* said [ VAULTING_STATES ] = { "Kept in the vault", "Missing here", "The vault has a newer one", "Changed on this PC", "Changed here and in the vault" };
	const content::vault_state* state = made.vault_states.find ( made.tuning.path );
	stock::text file = querying_relative ( browsing_root ( *made.at->game ), made.tuning.path );
	int32_t line = gui::row ( ui, "file vault", made.look.space_small );
	bool readable = content::web_is ( made.at->game->vault );
	bool gets = state && ( *state == content::vault_state::CHANGED || *state == content::vault_state::CLASH || *state == content::vault_state::OUTDATED );
	bool puts = !readable && ( !state || *state == content::vault_state::CHANGED || *state == content::vault_state::CLASH );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, state ? said [ static_cast < int32_t > ( *state ) ] : "Not in the vault", gui::tone::TEXT_DIM ), 1.0f );

	if ( gets ) {

		int32_t button = ui.nodes.count ( );

		if ( gui::button ( ui, "Get" ) )
			shell_act ( made, action_line ( "vault_get" ).text ( "files", file ) );

		gui::tip ( ui, button, "Take the vault's file; one of your own that it replaces stays in .lathe/replaced" );

	}

	if ( puts ) {

		int32_t button = ui.nodes.count ( );

		if ( gui::button ( ui, state ? "Put" : "Keep there" ) )
			shell_act ( made, action_line ( "vault_put" ).text ( "files", file ) );

		gui::tip ( ui, button, state ? "Keep this version in the vault; the others get it with the .asset file" : "Keep this file in the vault instead of in version control" );

	}

	gui::end ( ui );

}

void workshop::views_importing_edit ( shell& made ) {

	gui::context& ui = made.ui;
	stock::text where = makers_said ( *made.at, content::kinds_of ( made.tuning.path ) );
	int32_t line = gui::row ( ui, "file edit", made.look.space_small );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, stock::writer ( ).add ( "Opens in " ).add ( where ).take ( ).get ( ), gui::tone::TEXT_DIM ), 1.0f );

	int32_t button = ui.nodes.count ( );

	if ( gui::button ( ui, "Edit" ) )
		shell_act ( made, action_line ( "content_edit" ).text ( "file", querying_relative ( browsing_root ( *made.at->game ), made.tuning.path ) ) );

	gui::tip ( ui, button, "Open the file there; what you save comes back into the scene by itself. The settings pick the program" );
	gui::end ( ui );

}

void workshop::views_importing_export ( shell& made ) {

	gui::context& ui = made.ui;
	const char* const kinds [ 3 ] = { "glb", "fbx", "usdz" };
	const char* const titles [ 3 ] = { "glTF", "FBX", "USD" };
	const char* const tips [ 3 ] = { "Export as glTF, beside this file", "Export as FBX, beside this file", "Export as USD in one .usdz file, beside this file" };
	int32_t line = gui::row ( ui, "file export", made.look.space_small );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::grow ( ui, gui::label ( ui, "Export beside this file", gui::tone::TEXT_DIM ), 1.0f );

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t button = ui.nodes.count ( );

		if ( gui::button ( ui, titles [ k ] ) )
			shell_act ( made, action_line ( "model_export" ).text ( "path", querying_relative ( browsing_root ( *made.at->game ), made.tuning.path ) ).text ( "as", kinds [ k ] ) );

		gui::tip ( ui, button, tips [ k ] );

	}

	gui::end ( ui );

}