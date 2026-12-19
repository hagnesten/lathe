#include "workshop/views/tutorial/tutorial.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "stock/strings/writer/writer.h"

void workshop::views_tutorial ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "tutorial", gui::tone::PANEL, made.look.space, made.look.space );
	tutoring_state& state = made.tutoring;
	stock::text wanted;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float most = last && last->width > 0.0f ? last->width - made.look.space * 2.0f : TUTORIAL_TEXT_MOST;

	gui::grow ( ui, box, 1.0f );

	if ( state.active && state.at < state.running.steps.count ( ) ) {

		const tutorial_step& step = state.running.steps [ state.at ];
		const action_definition* waits = made.registry ? actions_find ( *made.registry, step.waits.get ( ) ) : nullptr;
		stock::writer count;
		stock::writer target;

		if ( state.shown != state.at ) {

			dock_show ( made.layout, dock_view_find ( step.view.get ( ) ) );
			state.shown = state.at;

		}

		count.add ( state.running.title ).add ( ", step " ).number ( state.at + 1 ).add ( " of " ).number ( state.running.steps.count ( ) );
		target.add ( "In the " ).add ( dock_view_title ( dock_view_find ( step.view.get ( ) ) ) ).add ( " view; goes on when " ).add ( waits ? waits->title : step.waits ).add ( " runs" );
		gui::label ( ui, count.get ( ), gui::tone::TEXT_DIM );
		gui::label ( ui, gui::floating_wrap ( ui, step.words, most ).get ( ), gui::tone::TEXT );
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( target.get ( ), target.size ( ) ), most ).get ( ), gui::tone::ACCENT );

		int32_t bar = gui::row ( ui, "tutorial bar", made.look.space );

		gui::align ( ui, bar, gui::node_align::CENTER );

		if ( shell_button ( made, "Skip step", "tutorial_skip" ) )
			wanted = stock::text ( "tutorial_skip" );

		if ( shell_button ( made, "Stop", "tutorial_stop" ) )
			wanted = stock::text ( "tutorial_stop" );

		gui::end ( ui );

	} else {

		if ( state.finished ) {

			stock::writer done;

			done.add ( state.running.title ).add ( ": finished. Start it again or another below." );
			gui::label ( ui, done.get ( ), gui::tone::ACCENT );

		} else {

			gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "A tutorial walks through the editor a step at a time: each step points at a view and goes on when you do what it asks." ), most ).get ( ), gui::tone::TEXT_DIM );

		}

		views_tutorial_choices ( made, wanted );

	}

	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_tutorial_choices ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::list < tutorial > all;

	if ( made.at )
		tutoring_list ( *made.at, all );

	int32_t list = gui::scroller ( ui, "tutorial rows", made.look.space_small );

	gui::grow ( ui, list, 1.0f );

	for ( const tutorial& one : all ) {

		stock::writer key;
		stock::writer steps;

		key.add ( "tutorial " ).add ( one.name );
		steps.number ( one.steps.count ( ) ).add ( one.steps.count ( ) == 1 ? " step" : " steps" );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space );

		gui::align ( ui, row, gui::node_align::CENTER );

		int32_t named = gui::label ( ui, one.title.empty ( ) ? one.name.get ( ) : one.title.get ( ), gui::tone::TEXT );

		gui::grow ( ui, named, 1.0f );
		ui.nodes [ named ].cut_end = true;
		gui::label ( ui, steps.get ( ), gui::tone::TEXT_DIM );

		if ( shell_button ( made, "Start", "tutorial_start" ) )
			wanted = stock::text ( stock::writer ( ).add ( "tutorial_start name=" ).add ( actions_quoted ( one.name ) ).get ( ) );

		gui::end ( ui );

	}

	gui::end ( ui );

}