#include "workshop/views/parameters/parameters.h"
#include "workshop/views/inspector/inspector.h"
#include "play/characters/characters.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/number/number.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_parameters ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	play::character_work read;

	if ( !play::characters_work_read ( in, one, read ) || !read.made || read.made->parameters.empty ( ) )
		return;

	int32_t title = gui::label ( ui, made.chosen.count ( ) > 1 ? "Select one character to see its parameters" : "Parameters", gui::tone::TEXT_DIM );

	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;

	if ( made.chosen.count ( ) > 1 )
		return;

	for ( int32_t p = 0; p < read.made->parameters.count ( ); p++ ) {

		const animation::machine_parameter& shown = read.made->parameters [ p ];

		views_parameters_row ( made, shown, animation::animators_value ( read.input, *read.made, p ), animation::animators_value_own ( read.input, shown.key ), p, pending );

	}

}

void workshop::views_parameters_row ( shell& made, const animation::machine_parameter& shown, float value, bool own, int32_t index, stock::text& pending ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "parameter", made.look.space, 0.0f, index );
	int32_t name = gui::label ( ui, shown.name.get ( ), own ? gui::tone::TEXT : gui::tone::TEXT_DIM, index );
	bool trigger = shown.kind == animation::machine_value::TRIGGER;
	stock::text clear = stock::writer ( ).add ( "character_value_set id=@" ).natural ( made.selected ).add ( " name=" ).add ( actions_quoted ( shown.name ) ).take ( );
	stock::writer words;

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small + made.look.space;
	words.real ( value );

	if ( made.play.playing ) {

		gui::grow ( ui, gui::label ( ui, trigger ? value != 0.0f ? "set" : "not set" : words.get ( ), gui::tone::TEXT, index ), 1.0f );

	} else if ( trigger ) {

		if ( gui::check ( ui, "parameter set", value != 0.0f, index ) )
			pending = stock::writer ( ).add ( clear ).add ( value != 0.0f ? " value=0" : " value=1" ).take ( );

		gui::space ( ui, "after", 1.0f );

	} else {

		double changed = static_cast < double > ( value );
		int32_t place = ui.nodes.count ( );
		int32_t done = gui::number ( ui, "parameter value", words.get ( ), changed, INSPECTOR_STEP, changed, index );

		gui::grow ( ui, place, 1.0f );

		if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_WRONG )
			pending = stock::writer ( ).add ( clear ).add ( " value=" ).add ( actions_quoted ( ui.editing ) ).take ( );
		else if ( done != NUMBER_NONE )
			views_inspector_apply ( made, stock::writer ( ).add ( clear ).add ( " value=" ).real ( stock::round ( changed * 1000.0 ) / 1000.0 ).take ( ), done, pending );

	}

	if ( own && !made.play.playing && shell_icon_tool ( made, "Start at the machine's own value", "character_value_set", gui::glyph::REPLAY, gui::tone::TEXT_DIM ) )
		pending = clear;

	gui::end ( ui );

}