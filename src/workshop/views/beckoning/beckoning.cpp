#include "workshop/views/beckoning/beckoning.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"

void workshop::views_beckoning ( shell& made ) {

	gui::context& ui = made.ui;
	lead_state& link = made.leads;

	if ( !link.copied.empty ( ) && ui.clipboard.write )
		ui.clipboard.write ( ui.clipboard.given, link.copied );

	link.copied = stock::text ( );

	if ( link.asks == lead_kind::FILE ) {

		stock::text path = link.line;

		link = lead_state ( );
		views_beckoning_file ( made, path );

		return;

	}

	if ( link.asks == lead_kind::NONE ) {

		views_beckoning_arrive ( made );

		return;

	}

	bool runs = link.asks == lead_kind::RUN;
	int32_t shade = gui::overlay ( ui, "link shade", 0.0f, 0.0f, ui.width, ui.height, gui::tone::NONE );

	gui::blocking ( ui, shade );

	int32_t box = gui::overlay ( ui, "link asks", stock::max ( 0.0f, ( ui.width - BECKONING_WIDTH ) * 0.5f ), ui.height * BECKONING_TOP, BECKONING_WIDTH, 0.0f, gui::tone::PANEL );

	ui.nodes [ box ].padding = made.look.space_large;
	ui.nodes [ box ].gap = made.look.space;
	ui.nodes [ box ].outlined = true;
	gui::blocking ( ui, box );
	gui::label ( ui, runs ? "Run this from a link?" : "Open this scene from a link?", gui::tone::TEXT );
	gui::label_name ( ui, link.shown.get ( ), gui::tone::TEXT_DIM );

	if ( runs ) {

		int32_t panel = gui::panel ( ui, "line", gui::tone::BACKGROUND, made.look.space_small, made.look.space );

		ui.nodes [ panel ].radius = made.look.radius;
		gui::label_name ( ui, gui::floating_wrap ( ui, link.line, BECKONING_WIDTH - made.look.space_large * 4.0f ).get ( ), gui::tone::TEXT );
		gui::end ( ui );

	}

	gui::row ( ui, "answers", made.look.space );
	gui::space ( ui, "gap", 1.0f );

	bool yes = gui::button ( ui, runs ? "Run" : "Open" );
	bool no = gui::button ( ui, "Cancel" );

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

	if ( no || ui.keys.escape ) {

		link = lead_state ( );

		return;

	}

	if ( !yes )
		return;

	stock::text line = link.line;

	link.asks = lead_kind::NONE;

	if ( runs ) {

		link = lead_state ( );
		shell_act ( made, line.get ( ) );

	} else {

		shell_act ( made, action_line ( "scene_open" ).text ( "path", line ) );

		if ( made.status_wrong )
			link = lead_state ( );

	}

}

void workshop::views_beckoning_file ( shell& made, const stock::text& path ) {

	made.content.folder = stock::path_parent ( path );
	made.content.picked = path;
	shell_show ( made, dock_view::CONTENT );

}

void workshop::views_beckoning_arrive ( shell& made ) {

	lead_state& link = made.leads;

	if ( link.id == 0 || !made.at || !made.at->game || !made.doc || !( beckoning_name ( *made.at, made.doc->name ) == link.scene ) )
		return;

	if ( journal_entity ( *made.doc, link.id ).valid ( ) ) {

		made.selected = link.id;

		if ( made.at->handles )
			made.at->handles->frame = true;

	} else {

		made.status = stock::text ( "The scene has no such entity" );

	}

	link = lead_state ( );

}