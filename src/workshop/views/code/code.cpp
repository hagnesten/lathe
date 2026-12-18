#include "workshop/views/code/code.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/icon/icon.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_code ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "code", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text opening;
	stock::writer head;

	gui::grow ( ui, box, 1.0f );

	if ( made.problems.items.empty ( ) )
		head.add ( "No build problems" );
	else
		head.number ( made.problems.errors ).add ( made.problems.errors == 1 ? " error, " : " errors, " ).number ( made.problems.warnings ).add ( made.problems.warnings == 1 ? " warning in the last build" : " warnings in the last build" );

	int32_t top = gui::row ( ui, "top", made.look.space );
	int32_t said = gui::label ( ui, head.get ( ), gui::tone::TEXT_DIM );

	gui::align ( ui, top, gui::node_align::CENTER );
	gui::grow ( ui, said, 1.0f );
	gui::keep_start ( ui, said );

	if ( made.at && !made.at->studio.empty ( ) && shell_icon_tool ( made, "Open in Visual Studio", "code_open", gui::glyph::CODE, gui::tone::NONE ) )
		opening = stock::text ( "code_open" );

	gui::end ( ui );

	if ( made.problems.items.empty ( ) ) {

		gui::end ( ui );

		if ( !opening.empty ( ) )
			shell_act ( made, opening.get ( ) );

		return;

	}

	gui::scroller ( ui, "problems", made.look.space_small );

	for ( int32_t i = 0; i < made.problems.items.count ( ); i++ ) {

		const code::problem& one = made.problems.items [ i ];
		stock::writer row;

		row.add ( stock::path_name ( one.file ) ).letter ( ':' ).number ( one.line ).letter ( ':' ).number ( one.column ).add ( "  " ).add ( code::problem_level_name ( one.level ) ).add ( ": " ).add ( one.message );

		int32_t at = ui.nodes.count ( );
		bool started = ui.pointer.down && !ui.was_down;

		if ( gui::selectable ( ui, row.get ( ), made.problem_picked == i, i ) )
			made.problem_picked = i;

		if ( started && ui.pointer.twice && ui.nodes [ at ].hovered )
			opening = stock::text ( stock::writer ( ).add ( "code_open file=" ).add ( actions_quoted ( one.file ) ).add ( " line=" ).number ( one.line ).get ( ) );

	}

	gui::end ( ui );

	if ( made.problem_picked >= 0 && made.problem_picked < made.problems.items.count ( ) )
		views_code_source ( made, made.problems.items [ made.problem_picked ] );

	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

void workshop::views_code_source ( shell& made, const code::problem& one ) {

	gui::context& ui = made.ui;

	if ( !( one.file == made.source_path ) )
		views_code_read ( made, one.file );

	gui::label ( ui, one.file.get ( ), gui::tone::TEXT_DIM );

	if ( made.source_lines.empty ( ) ) {

		gui::label ( ui, "The file cannot be read", gui::tone::TEXT_DIM );

		return;

	}

	int32_t first = one.line - CODE_AROUND < 1 ? 1 : one.line - CODE_AROUND;
	int32_t last = one.line + CODE_AROUND > made.source_lines.count ( ) ? made.source_lines.count ( ) : one.line + CODE_AROUND;

	gui::column ( ui, "source" );

	for ( int32_t line = first; line <= last; line++ ) {

		stock::writer shown;

		shown.number ( line ).add ( "  " ).add ( made.source_lines [ line - 1 ] );

		if ( line == one.line )
			gui::selectable ( ui, shown.get ( ), true, line );
		else
			gui::label ( ui, shown.get ( ), gui::tone::TEXT_DIM, line );

	}

	gui::end ( ui );

}

void workshop::views_code_read ( shell& made, const stock::text& path ) {

	stock::list < uint8_t > bytes;

	made.source_path = path;
	made.source_lines.clear ( );

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return;

	int32_t start = 0;
	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

	for ( int32_t at = 0; at <= bytes.count ( ); at++ ) {

		if ( at < bytes.count ( ) && letters [ at ] != '\n' )
			continue;

		int32_t end = at;

		if ( end > start && letters [ end - 1 ] == '\r' )
			end--;

		stock::writer line;

		for ( int32_t i = start; i < end; i++ ) {

			if ( letters [ i ] == '\t' )
				line.add ( "    " );
			else
				line.letter ( letters [ i ] );

		}

		made.source_lines.push ( stock::text ( line.get ( ), line.size ( ) ) );
		start = at + 1;

	}

}