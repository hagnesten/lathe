#include "workshop/shell/shell.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "stock/strings/writer/writer.h"

void workshop::shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark ) {

	made.doc = doc;
	made.registry = &registry;
	made.at = &at;
	made.font = font;
	made.dark = dark;
	made.look = dark ? gui::style_dark ( ) : gui::style_light ( );
	made.status = stock::text ( doc ? "Ready" : "No scene is open" );

}

void workshop::shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer ) {

	gui::context& ui = made.ui;

	gui::nodes_begin ( ui, made.look, made.font, width, height, pointer );
	shell_bar ( made );

	int32_t middle = gui::row ( ui, "middle", made.look.space, made.look.space );

	gui::grow ( ui, middle, 1.0f );
	views_hierarchy ( made );
	views_inspector ( made );
	gui::end ( ui );
	shell_status ( made );
	gui::nodes_end ( ui );
	ui.keys = gui::keyboard_state ( );

}

void workshop::shell_bar ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "bar", made.look.space, made.look.space );

	ui.nodes [ bar ].fill = gui::tone::PANEL;
	gui::size ( ui, bar, 0.0f, SHELL_BAR_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, "Lathe" );
	gui::label ( ui, made.doc ? made.doc->name.get ( ) : "", gui::tone::TEXT_DIM );
	gui::space ( ui, "gap", 1.0f );

	if ( gui::button ( ui, "Create" ) ) {

		stock::writer line;

		line.add ( "entity_create" );

		if ( made.selected )
			line.add ( " parent=@" ).natural ( made.selected );

		shell_act ( made, line.get ( ) );

	}

	if ( gui::button ( ui, "Undo" ) )
		shell_act ( made, "edit_undo" );

	if ( gui::button ( ui, "Redo" ) )
		shell_act ( made, "edit_redo" );

	gui::end ( ui );

}

void workshop::shell_status ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "status", made.look.space, 0.0f );
	stock::writer steps;

	ui.nodes [ bar ].fill = gui::tone::PANEL;
	ui.nodes [ bar ].padding = made.look.space_small;
	ui.nodes [ bar ].inset = made.look.space_small;
	gui::size ( ui, bar, 0.0f, SHELL_STATUS_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, made.status.get ( ), gui::tone::TEXT_DIM );
	gui::space ( ui, "gap", 1.0f );

	if ( made.doc ) {

		steps.number ( made.doc->at ).add ( made.doc->at == 1 ? " step" : " steps" );

		if ( journal_dirty ( *made.doc ) )
			steps.add ( ", not saved" );

	}

	gui::label ( ui, steps.get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::shell_act ( shell& made, const char* line ) {

	action_result done = actions_command ( *made.registry, *made.at, line );

	made.status = done.message;

	if ( done.fine && !done.value.empty ( ) )
		made.selected = actions_id ( done.value.get ( ) );

	if ( made.selected && made.doc && !journal_entity ( *made.doc, made.selected ).valid ( ) )
		made.selected = 0;

}