#include "workshop/views/assistant/assistant.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_assistant ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "assistant", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;
	stock::text typed;

	gui::grow ( ui, box, 1.0f );

	if ( !made.doc || !made.at->game ) {

		gui::keep_start ( ui, gui::label ( ui, "Open a project to work on it with an assistant", gui::tone::TEXT_DIM ) );
		gui::end ( ui );

		return;

	}

	int32_t head = gui::row ( ui, "assistant head", made.look.space );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Program", gui::tone::TEXT_DIM ), ASSISTANT_LABEL_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "assistant command", made.assistant.command.get ( ), typed ) ) && !( typed == made.assistant.command ) )
		wanted = stock::writer ( ).add ( "assistant_command command=" ).add ( actions_quoted ( typed ) ).take ( );

	gui::grow ( ui, field, 1.0f );
	gui::field_hint ( ui, field, "A program that reads a request, with {tools} where it takes its tools file" );
	gui::tip ( ui, field, "The program that answers, with its arguments. {tools} becomes the path of a file that names Lathe's tools as an MCP server" );
	gui::end ( ui );
	views_assistant_lines ( made );
	views_assistant_request ( made, wanted );
	gui::end ( ui );

	if ( wanted.empty ( ) )
		return;

	int64_t before = made.assistant.added;

	shell_act ( made, wanted.get ( ) );

	if ( made.assistant.added != before )
		made.assistant_typed = stock::text ( );

}

void workshop::views_assistant_lines ( shell& made ) {

	gui::context& ui = made.ui;
	const assistant_session& of = made.assistant;
	const gui::tone tones [ 4 ] = { gui::tone::TEXT_DIM, gui::tone::TEXT_DIM, gui::tone::TEXT, gui::tone::DANGER };
	const char* names [ 4 ] = { "You", "Tool", "", "" };
	int32_t list = gui::scroller ( ui, "assistant lines", made.look.space_small );

	gui::grow ( ui, list, 1.0f );

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ list ].id );
	float most = last && last->width > 0.0f ? last->width - ASSISTANT_LABEL_WIDTH - made.look.space * 3.0f : ASSISTANT_TEXT_MOST;

	if ( made.assistant_seen != of.added ) {

		ui.nodes [ list ].scroll = NODES_FAR;
		made.assistant_seen = of.added;

	}

	for ( int32_t i = 0; i < of.lines.count ( ); i++ ) {

		const assistant_line& one = of.lines [ i ];
		int32_t voice = static_cast < int32_t > ( one.voice );

		gui::row ( ui, stock::writer ( ).add ( "assistant line " ).number ( of.added - of.lines.count ( ) + i ).take ( ).get ( ), made.look.space );
		gui::size ( ui, gui::label ( ui, names [ voice ], gui::tone::TEXT_DIM ), ASSISTANT_LABEL_WIDTH, 0.0f );
		gui::label ( ui, gui::floating_wrap ( ui, one.words, most ).get ( ), tones [ voice ] );
		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_assistant_request ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	bool working = made.assistant.run.started ( );
	stock::text typed;
	int32_t row = gui::row ( ui, "assistant request row", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Request", gui::tone::TEXT_DIM ), ASSISTANT_LABEL_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );
	gui::field_end how = gui::text_field ( ui, "assistant request", made.assistant_typed.get ( ), typed );

	if ( gui::field_kept ( how ) )
		made.assistant_typed = typed;

	gui::grow ( ui, field, 1.0f );
	gui::field_hint ( ui, field, "What to do in the open scene; the selected entities are named to it" );

	stock::text request = ui.nodes [ field ].focused ? ui.editing : made.assistant_typed;

	if ( working ) {

		if ( gui::button ( ui, "Stop" ) )
			wanted = stock::text ( "assistant_stop" );

	} else if ( ( gui::button ( ui, "Ask" ) || how == gui::field_end::ENTERED ) && !request.empty ( ) ) {

		made.assistant_typed = request;
		wanted = stock::writer ( ).add ( "assistant_ask request=" ).add ( actions_quoted ( request ) ).take ( );

	}

	gui::end ( ui );

}