#include "workshop/views/references/references.h"
#include "workshop/views/coding/coding.h"
#include "workshop/views/code/code.h"
#include "workshop/views/content/content.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_references ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "references", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text opening;
	int32_t files = 0;

	gui::grow ( ui, box, 1.0f );
	views_references_color ( made );

	for ( int32_t i = 0; i < made.references.hits.count ( ); i++ )
		files += i == 0 || !( made.references.hits [ i ].file == made.references.hits [ i - 1 ].file ) ? 1 : 0;

	views_references_heading ( made, files );

	int32_t list = gui::scroller ( ui, "reference rows", 0.0f );
	bool started = ui.pointer.down && !ui.was_down;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < made.references.hits.count ( ); i++ ) {

		const reference_hit& one = made.references.hits [ i ];

		if ( i == 0 || !( one.file == made.references.hits [ i - 1 ].file ) )
			views_references_file ( made, i );

		stock::writer key;

		key.add ( "reference " ).number ( i );

		int32_t row = gui::row ( ui, key.get ( ), 0.0f, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = made.references.picked == i ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		views_references_code ( made, i );
		gui::end ( ui );

		if ( started && hovered ) {

			made.references.picked = i;

			if ( ui.pointer.twice )
				opening = action_line ( "code_edit" ).text ( "file", one.file ).number ( "line", one.line ).take ( );

		}

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

void workshop::views_references_color ( shell& made ) {

	references_view& view = made.references;
	int32_t count = view.hits.count ( );
	bool same = view.colored.count ( ) == count;

	for ( int32_t i = 0; i < count && same; i++ )
		same = view.colored [ i ] == view.hits [ i ].text;

	if ( same )
		return;

	view.colored.clear ( );
	view.colors.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < stock::text > line;
		stock::list < code_line > read;

		line.push ( view.hits [ i ].text );
		coloring_lines ( line, &made.code.index.names, read );
		view.colored.push ( view.hits [ i ].text );
		view.colors.push ( read.empty ( ) ? code_line ( ) : read [ 0 ] );

	}

}

void workshop::views_references_heading ( shell& made, int32_t files ) {

	gui::context& ui = made.ui;
	const references_view& view = made.references;

	if ( view.name.empty ( ) ) {

		gui::keep_start ( ui, gui::label ( ui, "Put the caret on a name in the code editor and press Shift+F12 to find every place it is used", gui::tone::TEXT_DIM ) );

		return;

	}

	stock::writer told;

	told.number ( view.hits.count ( ) ).add ( view.hits.count ( ) == 1 ? " reference in " : " references in " ).number ( files ).add ( files == 1 ? " file" : " files" );

	int32_t row = gui::row ( ui, "reference heading", made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].want_height = made.look.control_height;
	views_references_piece ( made, view.name, code_tone::PLAIN, false, 0 );
	gui::label ( ui, told.get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::views_references_file ( shell& made, int32_t first ) {

	gui::context& ui = made.ui;
	const stock::list < reference_hit >& hits = made.references.hits;
	const stock::text& file = hits [ first ].file;
	gui::glyph shape = gui::glyph::FILE;
	float color [ 4 ] = { };
	bool tinted = views_content_mark ( file, listing_kind::CODE, shape, color );
	int32_t count = 0;
	stock::writer key;
	stock::writer total;

	while ( first + count < hits.count ( ) && hits [ first + count ].file == file )
		count++;

	key.add ( "reference file " ).number ( first );
	total.number ( count );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].fill = gui::tone::RAISED;
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].want_height = made.look.control_height;
	ui.nodes [ row ].tip = file;

	int32_t name = gui::label ( ui, stock::path_name ( file ).get ( ), gui::tone::TEXT );

	gui::with_icon ( ui, name, shape );
	ui.nodes [ name ].tinted = tinted;

	for ( int32_t c = 0; c < 4; c++ )
		ui.nodes [ name ].color [ c ] = color [ c ];

	int32_t folder = gui::label ( ui, stock::path_name ( stock::path_parent ( file ) ).get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, folder, 1.0f );
	ui.nodes [ folder ].cut_end = true;
	gui::label ( ui, total.get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::views_references_code ( shell& made, int32_t at ) {

	gui::context& ui = made.ui;
	const references_view& view = made.references;
	const stock::text& text = view.hits [ at ].text;
	stock::writer digits;
	stock::writer number;
	float advance = 0.0f;
	float line = 0.0f;
	int32_t done = 0;
	int32_t index = 1;

	digits.number ( view.hits [ at ].line );

	for ( int32_t i = digits.size ( ); i < REFERENCES_DIGITS; i++ )
		number.letter ( ' ' );

	number.add ( digits.get ( ) );
	views_code_metrics ( made, advance, line );
	views_references_piece ( made, number.take ( ), code_tone::EXCLUDED, false, 0 );
	gui::size ( ui, gui::row ( ui, "gap" ), made.look.space_large, 0.0f );
	gui::end ( ui );

	for ( const code_run& run : view.colors [ at ].runs ) {

		stock::text words = text.part ( run.from, run.to - run.from );

		if ( run.from > done ) {

			stock::writer key;

			key.add ( "space " ).number ( index );
			gui::size ( ui, gui::row ( ui, key.get ( ) ), advance * COLORING_TEXT / made.code_paint.text * static_cast < float > ( run.from - done ), 0.0f );
			gui::end ( ui );

		}

		views_references_piece ( made, words, run.tone, words == view.name, index++ );
		done = run.to;

	}

}

void workshop::views_references_piece ( shell& made, const stock::text& words, code_tone tone, bool found, int32_t index ) {

	gui::context& ui = made.ui;
	int32_t at = gui::label ( ui, words.get ( ), gui::tone::TEXT, index );
	gui::node& one = ui.nodes [ at ];

	one.font = views_code_font ( made, one.face );
	one.text_size = COLORING_TEXT;
	one.inked = true;
	views_coding_color ( made, tone, one.color );

	if ( !found )
		return;

	one.fill = gui::tone::ACCENT_SOFT;
	one.radius = 2.0f;

}