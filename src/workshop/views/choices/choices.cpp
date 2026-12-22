#include "workshop/views/choices/choices.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/spread/spread.h"
#include "workshop/machining/machining.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/strings/writer/writer.h"

void workshop::views_choices ( shell& made, const animation::machine& shown, const animation::machine_state& state, int32_t playing, bool held, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;

	gui::label ( ui, "Plays the first that holds" );

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		stock::text words = views_choices_words ( shown, state, i );

		if ( i == playing )
			words = stock::writer ( ).add ( "Playing: " ).add ( words ).take ( );

		if ( gui::selectable ( ui, words.get ( ), sheet.point == i, CHOICES_KEYS + i ) )
			sheet.point = i;

	}

	if ( !held && sheet.point >= 0 && sheet.point < state.points.count ( ) )
		views_choices_picked ( made, shown, state, wanted );

}

void workshop::views_choices_picked ( shell& made, const animation::machine& shown, const animation::machine_state& state, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine_point& one = state.points [ sheet.point ];
	stock::text line = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_choice_set", state.name ) ).add ( " index=" ).number ( sheet.point ).take ( );
	stock::list < stock::text > names;
	stock::writer when;
	stock::text typed;
	int32_t picked = 0;

	views_spread_clips ( made, shown, names );
	machining_conditions_write ( shown, one.conditions, when );
	gui::label ( ui, "Selected choice" );

	if ( gui::choice ( ui, "choice clip", one.clip.get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::writer ( ).add ( line ).add ( " clip=" ).add ( actions_quoted ( names [ picked ] ) ).take ( );

	gui::label ( ui, "When, empty for always", gui::tone::TEXT_DIM, CHOICES_KEYS );

	if ( views_machine_typed ( made, "choice when", when.get ( ), false, CHOICES_KEYS, typed ) )
		wanted = stock::writer ( ).add ( line ).add ( " when=" ).add ( typed.empty ( ) ? stock::text ( "none" ) : actions_quoted ( typed ) ).take ( );

	views_spread_field ( made, "Speed", "speed", one.speed, CHOICES_KEYS, line, wanted );

	int32_t mirror = gui::row ( ui, "choice mirror", made.look.space_small );

	gui::align ( ui, mirror, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Mirrored", gui::tone::TEXT_DIM, CHOICES_KEYS ), CHOICES_LABEL, 0.0f );

	if ( gui::check ( ui, "choice mirrored", one.mirror ) )
		wanted = stock::writer ( ).add ( line ).add ( one.mirror ? " mirror=false" : " mirror=true" ).take ( );

	gui::end ( ui );
	gui::row ( ui, "choice buttons", made.look.space_small );

	int32_t place = sheet.point;

	if ( place > 0 && gui::button ( ui, "Move up" ) )
		sheet.point = place - 1;

	if ( place + 1 < state.points.count ( ) && gui::button ( ui, "Move down" ) )
		sheet.point = place + 1;

	if ( sheet.point != place )
		wanted = stock::writer ( ).add ( line ).add ( " place=" ).number ( sheet.point ).take ( );

	gui::end ( ui );
	gui::row ( ui, "choice remove", made.look.space_small );

	if ( state.points.count ( ) > 1 && gui::button ( ui, "Remove choice" ) ) {

		wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_choice_remove", state.name ) ).add ( " index=" ).number ( sheet.point ).take ( );
		sheet.point = -1;

	}

	gui::end ( ui );

}

stock::text workshop::views_choices_words ( const animation::machine& shown, const animation::machine_state& state, int32_t index ) {

	const animation::machine_point& one = state.points [ index ];
	stock::writer words;

	words.add ( one.clip ).add ( one.mirror ? " mirrored" : "" );

	if ( one.conditions.empty ( ) )
		return words.add ( index + 1 == state.points.count ( ) ? " otherwise" : " always" ).take ( );

	words.add ( " when " );
	machining_conditions_write ( shown, one.conditions, words );

	return words.take ( );

}