#include "workshop/views/auditing/auditing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/calling/calling.h"
#include "workshop/toolbar/toolbar.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_auditing ( shell& made ) {

	gui::context& ui = made.ui;
	audit_sheet& sheet = made.auditing;
	int32_t box = gui::panel ( ui, "checkup", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !made.at->game || !made.doc ) {

		gui::label ( ui, "No project is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	stock::text root = browsing_root ( *made.at->game );
	bool ready = !made.play.playing;

	if ( !( sheet.root == root ) ) {

		sheet = audit_sheet ( );
		sheet.root = root;
		sheet.renewed = auditing_renewed ( *made.at->game );

	}

	views_auditing_bar ( made, ready, wanted );

	int32_t list = gui::scroller ( ui, "checkup rows", 0.0f );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ list ].id );
	float width = stock::clamp ( stock::round ( ( room ? room->width : 0.0f ) * CHECKUP_TITLE_SHARE ), CHECKUP_TITLE_LEAST, CHECKUP_TITLE_MOST );

	gui::grow ( ui, list, 1.0f );

	if ( sheet.found.empty ( ) )
		gui::label ( ui, sheet.ran ? "Nothing to fix" : sheet.renewed ? "The engine has changed since the last checkup" : "Not checked yet", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < sheet.found.count ( ); i++ )
		views_auditing_row ( made, sheet.found [ i ], i, width, ready, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_auditing_bar ( shell& made, bool ready, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const audit_sheet& sheet = made.auditing;
	int32_t bar = gui::row ( ui, "checkup bar", made.look.space_small );
	int32_t fixes = 0;

	gui::align ( ui, bar, gui::node_align::CENTER );

	for ( const audit_finding& one : sheet.found )
		fixes += one.fix.empty ( ) ? 0 : 1;

	int32_t name = gui::label_name ( ui, sheet.found.empty ( ) ? "" : stock::writer ( ).number ( sheet.found.count ( ) ).get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, name, 1.0f );

	if ( shell_icon_tool ( made, "Fix all", "checkup", gui::glyph::HAMMER, gui::tone::NONE, ready && fixes > 0 ) ) {

		for ( const audit_finding& one : sheet.found )
			if ( !one.fix.empty ( ) )
				made.later.push ( one.fix );

		made.later.push ( stock::text ( "checkup" ) );

	}

	if ( shell_icon_tool ( made, "Check the project", "checkup", gui::glyph::SCAN, gui::tone::NONE, ready ) )
		wanted = stock::text ( "checkup" );

	gui::end ( ui );

}

stock::text workshop::views_auditing_open ( const audit_finding& one ) {

	if ( one.id )
		return action_line ( "selection_set" ).entity ( "ids", one.id ).take ( );

	if ( one.kind == audit_kind::CODE )
		return action_line ( "code_edit" ).text ( "file", one.place ).number ( "line", one.line ).take ( );

	stock::text folder = stock::path_parent ( one.place );

	return action_line ( "content_show" ).text ( "folder", folder.empty ( ) ? stock::text ( "." ) : folder ).take ( );

}

void workshop::views_auditing_row ( shell& made, const audit_finding& one, int32_t index, float width, bool ready, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "finding " ).number ( index ).get ( ), made.look.space, made.look.space_small );
	bool clicked = gui::nodes_press ( ui, row );
	stock::text place = one.line > 0 ? stock::writer ( ).add ( one.place ).letter ( ':' ).number ( one.line ).take ( ) : one.place;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = one.id && made.selected == one.id ? gui::tone::ACCENT_SOFT : ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::icon ( ui, "kind", one.kind == audit_kind::SCENE ? gui::glyph::ENTITY : one.kind == audit_kind::FILES ? gui::glyph::FILE : gui::glyph::CODE, ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t title = gui::label ( ui, one.title );

	gui::size ( ui, title, width, 0.0f );
	ui.nodes [ title ].cut_end = true;

	int32_t where = gui::label_name ( ui, place.get ( ), gui::tone::TEXT );

	gui::grow ( ui, where, 1.0f );
	ui.nodes [ where ].cut_end = true;
	ui.nodes [ where ].tip = place;

	int32_t words = gui::label_name ( ui, one.words.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	ui.nodes [ words ].tip = one.words;

	bool fixes = shell_icon_tool ( made, "Fix this", "checkup", gui::glyph::HAMMER, gui::tone::NONE, ready && !one.fix.empty ( ) );

	gui::end ( ui );

	if ( fixes ) {

		made.later.push ( one.fix );
		made.later.push ( stock::text ( "checkup" ) );

	} else if ( clicked ) {

		wanted = views_auditing_open ( one );

		if ( one.id )
			made.later.push ( stock::text ( "view_frame" ) );

	}

}