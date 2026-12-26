#include "workshop/views/languages/languages.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/exchanging/exchanging.h"
#include "workshop/project/project.h"
#include "workshop/views/rows/rows.h"
#include "workshop/views/space/space.h"
#include "gui/languages/plurals/plurals.h"
#include "gui/languages/tongues/tongues.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/progress/progress.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_languages ( shell& made ) {

	gui::context& ui = made.ui;
	language_sheet& sheet = made.languages;
	int32_t box = gui::panel ( ui, "languages", gui::tone::PANEL, made.look.space_small, made.look.space );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float width = before ? before->width - made.look.space * 2.0f : 0.0f;
	stock::text folder;
	stock::text why;
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !translating_folder ( *made.at, folder, why ) ) {

		views_languages_none ( made, wanted );
		gui::end ( ui );

		if ( !wanted.empty ( ) )
			shell_act ( made, wanted.get ( ) );

		return;

	}

	translating_look ( sheet, folder, made.at->game->language );
	views_languages_bar ( made, width, wanted );

	int32_t fine = 0;

	for ( const language_file& file : sheet.files ) {

		if ( file.problem.empty ( ) )
			fine++;
		else
			gui::keep_start ( ui, gui::label ( ui, stock::writer ( ).add ( stock::path_name ( file.path ) ).add ( ", " ).add ( file.problem ).take ( ).get ( ), gui::tone::DANGER ) );

	}

	if ( fine == 0 ) {

		gui::keep_start ( ui, gui::label ( ui, "The game has no languages yet; add the one it is written in first", gui::tone::TEXT_DIM ) );

	} else {

		bool open = sheet.keys.find ( sheet.picked ) >= 0;
		float side = open ? stock::clamp ( stock::floor ( width * LANGUAGES_SIDE_SHARE ), LANGUAGES_SIDE_LEAST, LANGUAGES_SIDE_MOST ) : 0.0f;
		float gap = made.look.space_small;
		float columns = static_cast < float > ( fine );
		float room = width - side - ( open ? made.look.space : 0.0f ) - LANGUAGES_KEY_WIDTH - gap * columns - made.look.space;
		float cell = stock::clamp ( stock::floor ( room / columns ), LANGUAGES_CELL_LEAST, LANGUAGES_CELL_MOST );

		gui::grow ( ui, gui::row ( ui, "languages sides", made.look.space ), 1.0f );
		gui::grow ( ui, gui::scroller_across ( ui, "languages across" ), 1.0f );
		gui::size ( ui, gui::column ( ui, "languages body", gap ), LANGUAGES_KEY_WIDTH + ( cell + gap ) * columns + made.look.space, 0.0f );
		views_languages_header ( made, cell );
		views_languages_lines ( made, cell, wanted );
		gui::end ( ui );
		gui::end ( ui );

		if ( open )
			views_languages_side ( made, side, wanted );

		gui::end ( ui );

	}

	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_languages_none ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;

	if ( !made.at || !made.at->game ) {

		gui::keep_start ( ui, gui::label ( ui, "Open a project to see its languages", gui::tone::TEXT_DIM ) );

		return;

	}

	gui::keep_start ( ui, gui::label ( ui, "The project does not say which folder holds its texts", gui::tone::TEXT_DIM ) );
	gui::align ( ui, gui::row ( ui, "languages start", made.look.space ), gui::node_align::CENTER );

	if ( shell_button ( made, "Keep them in strings", "project_set" ) )
		wanted = action_line ( "project_set" ).text ( "field", "strings" ).text ( "value", "strings" ).take ( );

	gui::end ( ui );

}

void workshop::views_languages_bar ( shell& made, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	language_sheet& sheet = made.languages;
	stock::list < stock::text > titles;
	stock::list < int32_t > offered;
	stock::text typed;
	int32_t picked = -1;
	bool wide = width >= LANGUAGES_BAR_WIDE;
	int32_t main = translating_file ( sheet, sheet.main.get ( ) );
	int32_t bar = gui::row ( ui, "languages bar", made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );

	int32_t find = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "languages find", sheet.find.get ( ), typed ) ) )
		sheet.find = typed;

	sheet.sought = ui.nodes [ find ].focused ? ui.editing : sheet.find;
	gui::field_hint ( ui, find, "Search" );
	gui::with_icon ( ui, find, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::size ( ui, find, wide ? LANGUAGES_KEY_WIDTH : 0.0f, made.look.control_height );
	ui.nodes [ find ].grow = wide ? 0.0f : 1.0f;

	if ( views_space_tool_button ( made, "Show only texts with something to fix", "", gui::glyph::WARNING, sheet.gaps_only ) )
		sheet.gaps_only = !sheet.gaps_only;

	if ( wide ) {

		stock::writer said;

		said.number ( sheet.keys.count ( ) ).add ( sheet.keys.count ( ) == 1 ? " text" : " texts" );

		int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ words ].cut_end = true;
		gui::grow ( ui, words, 1.0f );

	}

	if ( main >= 0 && wide )
		views_languages_new ( made, sheet.files [ main ], LANGUAGES_ADD_WIDTH, wanted );

	for ( int32_t i = 0; i < TONGUES_COUNT; i++ ) {

		if ( translating_file ( sheet, gui::tongues_table [ i ].code ) >= 0 )
			continue;

		offered.push ( i );
		titles.push ( stock::writer ( ).add ( gui::tongues_table [ i ].name ).add ( " (" ).add ( gui::tongues_table [ i ].code ).add ( ")" ).take ( ) );

	}

	int32_t chooser = ui.nodes.count ( );

	if ( gui::choice ( ui, "languages add", "Add language", titles, picked ) && picked >= 0 ) {

		const gui::tongue_row& one = gui::tongues_table [ offered [ picked ] ];

		wanted = action_line ( "strings_language_add" ).text ( "language", one.code ).text ( "name", one.own ).take ( );

	}

	ui.nodes [ chooser ].want_width = wide ? LANGUAGES_ADD_WIDTH : LANGUAGES_ADD_NARROW;

	if ( !wide ) {

		gui::end ( ui );
		gui::align ( ui, gui::row ( ui, "languages files", made.look.space_small ), gui::node_align::CENTER );

		if ( main >= 0 )
			views_languages_new ( made, sheet.files [ main ], 0.0f, wanted );

	}

	if ( main >= 0 )
		views_languages_carry ( made );

	gui::end ( ui );

}

void workshop::views_languages_new ( shell& made, const language_file& main, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	language_sheet& sheet = made.languages;
	stock::text key;
	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "languages key", "", key ) ) && !key.empty ( ) ) {

		if ( sheet.keys.find ( key ) < 0 )
			wanted = views_languages_set ( main, key, key, "" );

		sheet.picked = key;

	}

	gui::field_hint ( ui, field, "Add a text by key" );
	gui::with_icon ( ui, field, gui::glyph::ADD, gui::tone::TEXT_DIM );
	gui::size ( ui, field, width, made.look.control_height );
	ui.nodes [ field ].grow = width > 0.0f ? 0.0f : 1.0f;

}

void workshop::views_languages_carry ( shell& made ) {

	gui::context& ui = made.ui;
	const language_sheet& sheet = made.languages;
	stock::list < stock::text > titles;
	stock::list < stock::text > files;
	int32_t picked = -1;

	if ( shell_button ( made, "Gather", "strings_gather" ) )
		shell_act ( made, "strings_gather" );

	if ( shell_button ( made, "Import...", "strings_import" ) )
		made.settings_browse = stock::text ( EXCHANGING_BROWSE "import" );

	titles.push ( stock::text ( "Every language (.csv)" ) );
	files.push ( stock::text ( "strings.csv" ) );

	for ( const language_file& file : sheet.files ) {

		if ( !file.problem.empty ( ) || file.table.code == sheet.main )
			continue;

		titles.push ( stock::writer ( ).add ( file.table.name ).add ( " (.po)" ).take ( ) );
		files.push ( stock::writer ( ).add ( file.table.code ).add ( ".po" ).take ( ) );
		titles.push ( stock::writer ( ).add ( file.table.name ).add ( " (.xliff)" ).take ( ) );
		files.push ( stock::writer ( ).add ( file.table.code ).add ( ".xliff" ).take ( ) );

	}

	int32_t chooser = ui.nodes.count ( );

	if ( gui::choice ( ui, "languages export", "Export", titles, picked ) && picked >= 0 )
		made.settings_browse = stock::writer ( ).add ( EXCHANGING_BROWSE ).add ( files [ picked ] ).take ( );

	gui::tip ( ui, chooser, shell_tip ( made, "strings_export" ).get ( ) );
	ui.nodes [ chooser ].want_width = LANGUAGES_EXPORT_WIDTH;

}

void workshop::views_languages_header ( shell& made, float cell ) {

	gui::context& ui = made.ui;
	const language_sheet& sheet = made.languages;
	float all = static_cast < float > ( stock::max ( 1, sheet.keys.count ( ) ) );
	int32_t header = gui::row ( ui, "languages header", made.look.space_small );

	gui::align ( ui, header, gui::node_align::CENTER );

	int32_t name = gui::label ( ui, "Key", gui::tone::TEXT_DIM );

	gui::size ( ui, name, LANGUAGES_KEY_WIDTH, 0.0f );
	ui.nodes [ name ].inset = made.look.space_small;

	for ( int32_t i = 0; i < sheet.files.count ( ); i++ ) {

		const language_file& file = sheet.files [ i ];

		if ( !file.problem.empty ( ) )
			continue;

		int32_t have = file.table.strings.count ( );
		stock::writer said;
		int32_t box = gui::column ( ui, "languages head", made.look.space_small, made.look.space_small, i );

		gui::size ( ui, box, cell, 0.0f );
		ui.nodes [ box ].grow = 0.0f;
		gui::align ( ui, gui::row ( ui, "languages named", made.look.space ), gui::node_align::CENTER );

		int32_t own = gui::label_name ( ui, file.table.name.get ( ) );

		ui.nodes [ own ].cut_end = true;
		gui::grow ( ui, own, 1.0f );
		gui::tip ( ui, own, stock::writer ( ).add ( file.table.name ).add ( " (" ).add ( file.table.code ).add ( ")" ).take ( ).get ( ) );
		said.number ( have ).add ( " of " ).number ( sheet.keys.count ( ) );
		gui::label ( ui, said.get ( ), have < sheet.keys.count ( ) ? gui::tone::WARNING : gui::tone::TEXT_DIM );
		gui::end ( ui );
		ui.nodes [ gui::progress ( ui, "languages done", static_cast < float > ( have ) / all ) ].want_width = cell - made.look.space_small * 2.0f;
		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_languages_lines ( shell& made, float cell, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const language_sheet& sheet = made.languages;
	stock::list < language_entry > entries;
	int32_t list = gui::scroller ( ui, "languages lines", made.look.space_small );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ list ].id );
	float step = made.look.control_height + made.look.space_small;

	gui::grow ( ui, list, 1.0f );
	views_languages_entries ( sheet, entries );

	int32_t first = before ? stock::clamp ( static_cast < int32_t > ( before->scroll / step ) - LANGUAGES_AHEAD, 0, entries.count ( ) ) : 0;
	int32_t last = stock::min ( entries.count ( ), first + static_cast < int32_t > ( ( before ? before->height : 0.0f ) / step ) + LANGUAGES_AHEAD * 2 + 1 );

	if ( first > 0 )
		views_rows_gap ( made, "languages above", static_cast < float > ( first ) * step - made.look.space_small );

	for ( int32_t i = first; i < last; i++ ) {

		if ( entries [ i ].count > 0 )
			views_languages_group ( made, entries [ i ] );
		else
			views_languages_line ( made, entries [ i ].key, cell, wanted );

	}

	if ( last < entries.count ( ) )
		views_rows_gap ( made, "languages below", static_cast < float > ( entries.count ( ) - last ) * step - made.look.space_small );

	if ( entries.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, sheet.keys.empty ( ) ? "No texts yet" : sheet.gaps_only ? "Nothing needs fixing" : "Nothing matches", gui::tone::TEXT_DIM ) );

	gui::end ( ui );

}

void workshop::views_languages_group ( shell& made, const language_entry& entry ) {

	gui::context& ui = made.ui;
	const stock::text& key = made.languages.keys [ entry.key ];
	int32_t prefix = views_languages_prefix ( key );
	int32_t bar = gui::row ( ui, "languages group", made.look.space, made.look.space_small, entry.key );

	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].fill = gui::tone::RAISED;
	ui.nodes [ bar ].radius = made.look.radius;
	gui::size ( ui, bar, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, prefix > 0 ? key.part ( 0, prefix ).get ( ) : "General" );

	gui::with_icon ( ui, name, gui::glyph::FOLDER, gui::tone::TEXT_DIM );
	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );
	gui::label ( ui, stock::writer ( ).number ( entry.count ).take ( ).get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::views_languages_line ( shell& made, int32_t at, float cell, stock::text& wanted ) {

	gui::context& ui = made.ui;
	language_sheet& sheet = made.languages;
	const stock::text& key = sheet.keys [ at ];
	bool counted = views_languages_counted ( sheet, key );
	int32_t line = gui::row ( ui, "languages line", made.look.space_small, 0.0f, at );
	int32_t prefix = views_languages_prefix ( key );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::size ( ui, line, 0.0f, made.look.control_height );

	int32_t name = ui.nodes.count ( );
	stock::text shown = prefix > 0 ? key.part ( prefix + 1, key.size ( ) - prefix - 1 ) : key;

	if ( gui::selectable ( ui, shown.get ( ), sheet.picked == key ) )
		sheet.picked = sheet.picked == key ? stock::text ( ) : key;

	gui::with_icon ( ui, name, counted ? gui::glyph::LIST : gui::glyph::SPEECH, gui::tone::TEXT_DIM );
	gui::tip ( ui, name, stock::writer ( ).add ( key ).add ( counted ? ", changes with a count" : "" ).take ( ).get ( ) );
	gui::size ( ui, name, LANGUAGES_KEY_WIDTH, made.look.control_height );
	ui.nodes [ name ].cut_end = true;
	ui.nodes [ name ].grow = 0.0f;

	for ( int32_t i = 0; i < sheet.files.count ( ); i++ ) {

		if ( !sheet.files [ i ].problem.empty ( ) )
			continue;

		int32_t field = ui.nodes.count ( );

		gui::align ( ui, gui::row ( ui, "languages cell", 0.0f, 0.0f, i ), gui::node_align::CENTER );
		gui::size ( ui, field, cell, made.look.control_height );
		ui.nodes [ field ].grow = 0.0f;

		stock::text kept = sheet.picked;

		sheet.picked = key;
		views_languages_words ( made, sheet.files [ i ], counted ? gui::plurals_name ( PLURALS_OTHER ) : "", 0, wanted );
		sheet.picked = kept;
		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_languages_words ( shell& made, const language_file& file, const char* form, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const language_sheet& sheet = made.languages;
	const stock::text& key = sheet.picked;
	const gui::language_string* own = translating_find ( file, key );
	int32_t main = translating_file ( sheet, sheet.main.get ( ) );
	const gui::language_string* from = main >= 0 ? translating_find ( sheet.files [ main ], key ) : nullptr;
	int32_t which = *form ? gui::plurals_named ( form ) : PLURALS_OTHER;
	stock::text shown = own ? own->forms [ which ] : stock::text ( );
	stock::text typed;
	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "languages words", shown.get ( ), typed, index ) ) && !( typed == shown ) )
		wanted = views_languages_set ( file, key, typed, form );

	gui::size ( ui, field, 0.0f, made.look.control_height );
	gui::grow ( ui, field, 1.0f );

	if ( shown.empty ( ) && from )
		gui::field_hint ( ui, field, from->forms [ from->forms [ which ].empty ( ) ? PLURALS_OTHER : which ].get ( ) );

	if ( !own ) {

		gui::with_icon ( ui, field, gui::glyph::WARNING, gui::tone::WARNING );
		gui::tip ( ui, field, stock::writer ( ).add ( "Missing in " ).add ( file.table.name ).take ( ).get ( ) );

	} else if ( translating_differs ( sheet, file, key ) ) {

		gui::with_icon ( ui, field, gui::glyph::WARNING, gui::tone::WARNING );
		gui::tip ( ui, field, "This uses other {0} places than the project's language" );

	}

}

void workshop::views_languages_side ( shell& made, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	language_sheet& sheet = made.languages;
	bool counted = views_languages_counted ( sheet, sheet.picked );
	int32_t main = translating_file ( sheet, sheet.main.get ( ) );
	bool closing = false;
	int32_t side = gui::column ( ui, "languages side", made.look.space_small );

	gui::size ( ui, side, width, 0.0f );
	ui.nodes [ side ].grow = 0.0f;
	gui::align ( ui, gui::row ( ui, "languages side head", made.look.space_small ), gui::node_align::CENTER );

	int32_t name = gui::label ( ui, sheet.picked.get ( ) );

	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );

	const gui::language_string* own = main >= 0 ? translating_find ( sheet.files [ main ], sheet.picked ) : nullptr;

	if ( own && !counted && views_space_tool_button ( made, "Let it change with a count", "strings_set", gui::glyph::LIST, false ) )
		wanted = views_languages_set ( sheet.files [ main ], sheet.picked, own->forms [ PLURALS_OTHER ], gui::plurals_name ( PLURALS_OTHER ) );

	if ( views_space_tool_button ( made, "Remove it from every language", "strings_remove", gui::glyph::REMOVE, false ) )
		wanted = action_line ( "strings_remove" ).text ( "key", sheet.picked ).take ( );

	closing = views_space_tool_button ( made, "Close", "", gui::glyph::CLOSE, false );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "languages forms", made.look.space_small ), 1.0f );

	for ( int32_t i = 0; i < sheet.files.count ( ); i++ ) {

		const language_file& file = sheet.files [ i ];

		if ( !file.problem.empty ( ) )
			continue;

		int32_t bar = gui::row ( ui, "languages side bar", made.look.space, made.look.space_small, i );

		gui::align ( ui, bar, gui::node_align::CENTER );
		ui.nodes [ bar ].fill = gui::tone::RAISED;
		ui.nodes [ bar ].radius = made.look.radius;
		gui::size ( ui, bar, 0.0f, made.look.control_height );

		int32_t title = gui::label_name ( ui, file.table.name.get ( ) );

		ui.nodes [ title ].cut_end = true;
		gui::grow ( ui, title, 1.0f );
		gui::label ( ui, file.table.code.get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		for ( int32_t form = 0; form < PLURALS_FORMS; form++ ) {

			if ( counted ? !views_languages_speaks ( file, form ) : form != PLURALS_OTHER )
				continue;

			int32_t line = gui::row ( ui, "languages form", made.look.space_small, 0.0f, i * PLURALS_FORMS + form );

			gui::align ( ui, line, gui::node_align::CENTER );
			gui::size ( ui, line, 0.0f, made.look.control_height );

			if ( counted ) {

				int32_t label = gui::label ( ui, gui::plurals_name ( form ), gui::tone::TEXT_DIM );

				gui::size ( ui, label, LANGUAGES_FORM_WIDTH, 0.0f );
				ui.nodes [ label ].inset = made.look.space_small;

			}

			views_languages_words ( made, file, counted ? gui::plurals_name ( form ) : "", form, wanted );
			gui::end ( ui );

		}

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( closing )
		sheet.picked = stock::text ( );

}

void workshop::views_languages_entries ( const language_sheet& sheet, stock::list < language_entry >& out ) {

	bool narrowed = sheet.gaps_only || !sheet.sought.empty ( );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		int32_t group = -1;

		for ( int32_t i = 0; i < sheet.keys.count ( ); i++ ) {

			const stock::text& key = sheet.keys [ i ];
			int32_t prefix = views_languages_prefix ( key );

			if ( ( prefix > 0 ) != ( pass > 0 ) || ( narrowed && !views_languages_fits ( sheet, key ) ) )
				continue;

			const stock::text* head = group >= 0 ? &sheet.keys [ out [ group ].key ] : nullptr;
			bool same = head && views_languages_prefix ( *head ) == prefix && head->part ( 0, prefix ) == key.part ( 0, prefix );

			if ( !same ) {

				group = out.count ( );
				out.push ( { i, 0 } );

			}

			out [ group ].count++;
			out.push ( { i, 0 } );

		}

	}

}

bool workshop::views_languages_fits ( const language_sheet& sheet, const stock::text& key ) {

	if ( sheet.gaps_only && !translating_gap ( sheet, key ) )
		return false;

	if ( sheet.sought.empty ( ) || stock::contains_folded ( key.get ( ), sheet.sought.get ( ) ) )
		return true;

	for ( const language_file& file : sheet.files ) {

		const gui::language_string* one = translating_find ( file, key );

		for ( int32_t form = 0; one && form < PLURALS_FORMS; form++ )
			if ( stock::contains_folded ( one->forms [ form ].get ( ), sheet.sought.get ( ) ) )
				return true;

	}

	return false;

}

int32_t workshop::views_languages_prefix ( const stock::text& key ) {

	return stock::max ( 0, key.find ( "." ) );

}

bool workshop::views_languages_counted ( const language_sheet& sheet, const stock::text& key ) {

	for ( const language_file& file : sheet.files ) {

		const gui::language_string* one = translating_find ( file, key );

		if ( one && one->counted )
			return true;

	}

	return false;

}

bool workshop::views_languages_speaks ( const language_file& file, int32_t form ) {

	if ( form == PLURALS_OTHER || gui::plurals_form ( file.table.rule, PLURALS_MILLION ) == form )
		return true;

	for ( int32_t count = 0; count < LANGUAGES_COUNTS; count++ )
		if ( gui::plurals_form ( file.table.rule, count ) == form )
			return true;

	return false;

}

stock::text workshop::views_languages_set ( const language_file& file, const stock::text& key, const stock::text& words, const char* form ) {

	action_line made ( "strings_set" );

	made.text ( "language", file.table.code ).text ( "key", key ).text ( "text", words );

	if ( *form )
		made.text ( "form", form );

	return made.take ( );

}