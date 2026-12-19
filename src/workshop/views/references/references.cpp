#include "workshop/views/references/references.h"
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
	stock::writer heading;
	stock::text opening;
	int32_t files = 0;

	gui::grow ( ui, box, 1.0f );

	for ( int32_t i = 0; i < made.references.count ( ); i++ )
		files += i == 0 || !( made.references [ i ].file == made.references [ i - 1 ].file ) ? 1 : 0;

	if ( made.references_name.empty ( ) )
		heading.add ( "Put the caret on a name in the code editor and press Shift+F12 to find every place it is used" );
	else
		heading.add ( "'" ).add ( made.references_name ).add ( "': " ).number ( made.references.count ( ) ).add ( made.references.count ( ) == 1 ? " reference in " : " references in " ).number ( files ).add ( files == 1 ? " file" : " files" );

	gui::keep_start ( ui, gui::label ( ui, heading.get ( ), made.references_name.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::TEXT ) );

	int32_t list = gui::scroller ( ui, "reference rows", 0.0f );
	bool started = ui.pointer.down && !ui.was_down;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < made.references.count ( ); i++ ) {

		const reference_hit& one = made.references [ i ];

		if ( i == 0 || !( one.file == made.references [ i - 1 ].file ) ) {

			gui::glyph shape = gui::glyph::FILE;
			float color [ 4 ] = { };
			bool tinted = views_content_mark ( one.file, listing_kind::CODE, shape, color );
			int32_t at = gui::label ( ui, stock::path_name ( one.file ).get ( ), gui::tone::TEXT, i );

			gui::with_icon ( ui, at, shape );
			ui.nodes [ at ].tinted = tinted;
			ui.nodes [ at ].tip = one.file;
			ui.nodes [ at ].want_height = made.look.control_height;

			for ( int32_t c = 0; c < 4; c++ )
				ui.nodes [ at ].color [ c ] = color [ c ];

		}

		stock::writer key;
		stock::writer where;

		key.add ( "reference " ).number ( i );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = made.references_picked == i ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		gui::size ( ui, gui::row ( ui, "lead" ), made.look.space_large, 0.0f );
		gui::end ( ui );
		where.number ( one.line );

		int32_t number = gui::label ( ui, where.get ( ), gui::tone::TEXT_DIM );
		int32_t text = gui::label ( ui, one.text.get ( ), gui::tone::TEXT );

		gui::size ( ui, number, REFERENCES_LINE_WIDTH, 0.0f );
		gui::grow ( ui, text, 1.0f );
		ui.nodes [ text ].cut_end = true;
		gui::end ( ui );

		if ( started && hovered ) {

			made.references_picked = i;

			if ( ui.pointer.twice )
				opening = stock::text ( stock::writer ( ).add ( "code_edit file=" ).add ( actions_quoted ( one.file ) ).add ( " line=" ).number ( one.line ).get ( ) );

		}

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}