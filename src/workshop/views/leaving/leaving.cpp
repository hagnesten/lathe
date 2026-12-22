#include "workshop/views/leaving/leaving.h"
#include "workshop/views/content/content.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/icon/icon.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_leaving ( shell& made ) {

	if ( made.leaving.what == SHELL_LEAVE_NONE )
		return;

	gui::context& ui = made.ui;
	stock::list < int32_t > files;

	for ( int32_t i = 0; i < made.code.docs.count ( ); i++ )
		if ( ( made.leaving.what != SHELL_LEAVE_FILE || i == made.leaving.file ) && writing_dirty ( made.code.docs [ i ] ) )
			files.push ( i );

	if ( files.empty ( ) ) {

		shell_leave_answer ( made, false, true );

		return;

	}

	stock::writer heading;

	heading.add ( "Save the changes to " ).add ( files.count ( ) == 1 ? "this file" : "these files" );
	heading.add ( made.leaving.what == SHELL_LEAVE_FILE ? " before closing it?" : made.leaving.what == SHELL_LEAVE_PROJECT ? " before opening another project?" : " before closing Lathe?" );

	int32_t shade = gui::overlay ( ui, "leaving shade", 0.0f, 0.0f, ui.width, ui.height, gui::tone::NONE );

	gui::blocking ( ui, shade );

	int32_t box = gui::overlay ( ui, "leaving", stock::max ( 0.0f, ( ui.width - LEAVING_WIDTH ) * 0.5f ), ui.height * LEAVING_TOP, LEAVING_WIDTH, 0.0f, gui::tone::PANEL );

	ui.nodes [ box ].padding = made.look.space_large;
	ui.nodes [ box ].gap = made.look.space;
	ui.nodes [ box ].outlined = true;
	gui::blocking ( ui, box );
	gui::label ( ui, "Save changes?", gui::tone::TEXT );
	gui::label ( ui, heading.get ( ), gui::tone::TEXT_DIM );

	int32_t list = gui::panel ( ui, "files", gui::tone::BACKGROUND, made.look.space_small, made.look.space );

	ui.nodes [ list ].radius = made.look.radius;

	for ( int32_t i : files ) {

		const text_document& doc = made.code.docs [ i ];
		gui::glyph shape = gui::glyph::FILE;
		float color [ 4 ] = { };
		bool tinted = views_content_mark ( doc.path, listing_kind::CODE, shape, color );
		int32_t at = gui::label ( ui, doc.name.get ( ), gui::tone::TEXT, i );

		gui::with_icon ( ui, at, shape );
		ui.nodes [ at ].tinted = tinted;
		ui.nodes [ at ].cut_middle = true;
		ui.nodes [ at ].tip = doc.path;

		for ( int32_t c = 0; c < 4; c++ )
			ui.nodes [ at ].color [ c ] = color [ c ];

	}

	gui::end ( ui );
	gui::row ( ui, "answers", made.look.space );
	gui::space ( ui, "gap", 1.0f );

	bool save = gui::button ( ui, "Save" );
	bool drop = gui::button ( ui, "Don't save" );
	bool keep = gui::button ( ui, "Cancel" );

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

	if ( save || ui.keys.enter )
		shell_leave_answer ( made, true, true );
	else if ( drop )
		shell_leave_answer ( made, false, true );
	else if ( keep || ui.keys.escape )
		shell_leave_answer ( made, false, false );

}