#include "workshop/views/parameters/parameters.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/inspector/inspector.h"
#include "play/characters/characters.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/number/number.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_parameters ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	play::character_work read;

	if ( !play::characters_work_read ( in, one, read ) || !read.made || read.made->parameters.empty ( ) )
		return;

	views_parameters_title ( made, made.chosen.count ( ) > 1 ? "Select one character to see its parameters" : "Parameters" );

	if ( made.chosen.count ( ) > 1 )
		return;

	for ( int32_t p = 0; p < read.made->parameters.count ( ); p++ ) {

		const animation::machine_parameter& parameter = read.made->parameters [ p ];
		value_row row;

		row.name = parameter.name;
		row.value = animation::animators_value ( read.input, *read.made, p );
		row.own = animation::animators_value_own ( read.input, parameter.key );
		row.trigger = parameter.kind ==animation::machine_value::TRIGGER;
		row.index = p;
		row.action = "character_value_set";
		row.reset = "Start at the machine's own value";
		views_parameters_row ( made, row, pending );

	}

}

void workshop::views_parameters_title ( shell& made, const char* words ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "parameters title", made.look.space );
	int32_t title = gui::label ( ui, words, gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;
	gui::end ( ui );

}

void workshop::views_parameters_row ( shell& made, const value_row& shown, stock::text& pending ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "parameter", made.look.space, 0.0f, shown.index );
	int32_t name = gui::label_name ( ui, shown.name.get ( ), shown.own ? gui::tone::TEXT : gui::tone::TEXT_DIM, shown.index );
	stock::text clear = stock::writer ( ).add ( shown.action ).add ( " id=@" ).natural ( made.selected ).add ( " name=" ).add ( actions_quoted ( shown.name ) ).take ( );
	stock::writer words;

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small + made.look.space;
	words.real ( shown.value );

	if ( made.play.playing ) {

		stock::list < stock::text > parts;

		parts.push ( stock::text ( shown.trigger ? shown.value != 0.0f ? "set" : "not set" : words.get ( ) ) );

		stock::text brief = views_inspector_brief ( parts );
		int32_t value = gui::label ( ui, brief.get ( ), gui::tone::TEXT, shown.index );

		gui::grow ( ui, value, 1.0f );

		if ( !( brief == parts [ 0 ] ) )
			gui::tip ( ui, value, parts [ 0 ].get ( ) );

	} else if ( shown.trigger ) {

		if ( gui::check ( ui, "parameter set", shown.value != 0.0f, shown.index ) )
			pending = stock::writer ( ).add ( clear ).add ( shown.value != 0.0f ? " value=0" : " value=1" ).take ( );

		gui::space ( ui, "after", 1.0f );

	} else {

		double changed = static_cast < double > ( shown.value );
		int32_t place = ui.nodes.count ( );
		int32_t done = gui::number ( ui, "parameter value", words.get ( ), changed, INSPECTOR_STEP, changed, shown.index );

		gui::grow ( ui, place, 1.0f );
		ui.nodes [ place ].padding = made.look.space;

		if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_WRONG )
			pending = stock::writer ( ).add ( clear ).add ( " value=" ).add ( actions_quoted ( ui.editing ) ).take ( );
		else if ( done != NUMBER_NONE )
			views_inspector_apply ( made, stock::writer ( ).add ( clear ).add ( " value=" ).real ( stock::round ( changed * 1000.0 ) / 1000.0 ).take ( ), done, pending );

	}

	if ( shown.own && !made.play.playing ) {

		int32_t reset = ui.nodes.count ( );

		if ( shell_icon_tool ( made, shown.reset, shown.action, gui::glyph::REPLAY, gui::tone::TEXT_DIM ) )
			pending = clear;

		gui::size ( ui, reset, made.look.control_height, made.look.control_height );

	}

	if ( !shown.field.empty ( ) )
		views_inspector_key_tool ( made, shown.field.get ( ), shown.keyed, pending );

	if ( !shown.brush.empty ( ) && shell_icon_tool ( made, shown.brushing ? "Put the brush down" : "Pull its points", "morph_brush", gui::glyph::BRUSH, shown.brushing ? gui::tone::ACCENT : gui::tone::TEXT_DIM ) )
		pending = shown.brush;

	if ( !shown.drop.empty ( ) && shell_icon_tool ( made, "Remove this shape", "morph_drop", gui::glyph::REMOVE, gui::tone::TEXT_DIM ) )
		pending = shown.drop;

	gui::end ( ui );

}