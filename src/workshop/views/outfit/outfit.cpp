#include "workshop/views/outfit/outfit.h"
#include "workshop/outfitting/outfitting.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/picker/picker.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "play/characters/characters.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_outfit ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text path = outfitting_path ( in, one );

	if ( made.chosen.count ( ) > 1 || !models::outfits_is ( path ) )
		return;

	const animation::shelf_model* model = play::characters_model ( in, one );

	if ( !model || model->worn.choices.count ( ) != model->outfit.slots.count ( ) )
		return;

	for ( int32_t i = 0; i < model->outfit.slots.count ( ); i++ )
		views_outfit_slot ( made, *model, i, pending );

	for ( int32_t i = 0; i < model->outfit.shapes.count ( ); i++ )
		views_outfit_shape ( made, *model, i, pending );

	for ( int32_t i = 0; i < model->outfit.tints.count ( ); i++ )
		views_outfit_tint ( made, *model, i, pending );

	if ( made.animation.outfit_open ) {

		views_outfit_new ( made, "New slot, such as Hat", "outfit_piece", "slot", 0, pending );
		views_outfit_new ( made, "New shape, such as Belly", "outfit_shape", "name", 1, pending );
		views_outfit_new ( made, "New tint, such as Skin", "outfit_tint", "name", 2, pending );

	}

	views_outfit_line ( made, "outfit tools", "Outfit", 0 );

	int32_t edit = ui.nodes.count ( );

	if ( gui::button ( ui, "Edit" ) )
		made.animation.outfit_open = !made.animation.outfit_open;

	if ( made.animation.outfit_open )
		ui.nodes [ edit ].fill = gui::tone::ACCENT_SOFT;

	gui::tip ( ui, edit, "Change what the outfit offers, for all who wear it" );

	int32_t keep = ui.nodes.count ( );

	if ( gui::button ( ui, "Keep as usual" ) )
		pending = action_line ( "outfit_usual" ).entity ( "id", made.selected ).take ( );

	gui::tip ( ui, keep, "Make this what the outfit usually looks like" );
	gui::end ( ui );

	if ( !model->outfit_problem.empty ( ) || model->failed ) {

		int32_t note = gui::column ( ui, "outfit problem", 0.0f );

		ui.nodes [ note ].inset = PAINT_ARROW + made.look.space_small;
		gui::label ( ui, gui::floating_wrap ( ui, model->failed ? model->problem : model->outfit_problem, INSPECTOR_NAME_WIDTH * 2.0f ).get ( ), gui::tone::WARNING );
		gui::end ( ui );

	}

}

int32_t workshop::views_outfit_line ( shell& made, const char* key, const char* title, int32_t index, bool under ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space_small, 0.0f, index );
	int32_t name = gui::label ( ui, title, gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH + made.look.space - made.look.space_small, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + ( under ? made.look.space_small + made.look.space : made.look.space_small );

	return row;

}

void workshop::views_outfit_wear ( const shell& made, const stock::text& name, const stock::text& value, stock::text& pending ) {

	pending = action_line ( "outfit_wear" ).entity ( "id", made.selected ).text ( "name", name ).text ( "value", value ).take ( );

}

bool workshop::views_outfit_names ( shell& made, const char* key, const char* title, const char* hint, const stock::list < stock::text >& names, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;

	views_outfit_line ( made, key, title, index, true );

	int32_t place = ui.nodes.count ( );
	bool changed = views_machine_typed ( made, "outfit names", outfitting_joined ( names ).get ( ), false, index, typed );

	gui::field_hint ( ui, place, hint );
	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	return changed;

}

void workshop::views_outfit_remove ( shell& made, const stock::text& name, const stock::text& choice, const char* words, stock::text& pending ) {

	if ( !gui::button ( made.ui, words ) )
		return;

	action_line line = action_line ( "outfit_remove" ).entity ( "id", made.selected ).text ( "name", name );

	pending = choice.empty ( ) ? line.take ( ) : line.text ( "choice", choice ).take ( );

}

void workshop::views_outfit_slot ( shell& made, const animation::shelf_model& model, int32_t slot, stock::text& pending ) {

	gui::context& ui = made.ui;
	const models::outfit_slot& one = model.outfit.slots [ slot ];
	int32_t worn = model.worn.choices [ slot ];
	stock::list < stock::text > names;
	int32_t picked = worn + 1;

	names.push ( stock::text ( "None" ) );

	for ( const models::outfit_choice& choice : one.choices )
		names.push ( choice.name );

	views_outfit_line ( made, "outfit slot", one.name.get ( ), slot );

	int32_t place = ui.nodes.count ( );

	if ( gui::choice ( ui, "outfit choice", names [ worn + 1 ].get ( ), names, picked, slot ) && picked != worn + 1 && picked >= 0 && picked < names.count ( ) )
		views_outfit_wear ( made, one.name, picked > 0 ? names [ picked ] : stock::text ( ), pending );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	if ( !made.animation.outfit_open )
		return;

	if ( worn >= 0 ) {

		stock::text typed;

		if ( views_outfit_names ( made, "outfit hides", "Hides", "Materials it covers", one.choices [ worn ].hides, slot, typed ) )
			pending = action_line ( "outfit_piece" ).entity ( "id", made.selected ).text ( "slot", one.name ).text ( "choice", one.choices [ worn ].name ).text ( "hides", typed ).take ( );

	}

	views_outfit_line ( made, "outfit slot tools", "", slot, true );

	int32_t add = ui.nodes.count ( );

	if ( gui::button ( ui, "Add..." ) )
		made.animation.outfit_browse = one.name;

	gui::tip ( ui, add, "Pick a model that can be worn here" );

	if ( worn >= 0 )
		views_outfit_remove ( made, one.name, one.choices [ worn ].name, "Remove piece", pending );

	gui::end ( ui );
	views_outfit_line ( made, "outfit slot end", "", slot, true );
	views_outfit_remove ( made, one.name, stock::text ( ), "Remove slot", pending );
	gui::end ( ui );

}

bool workshop::views_outfit_number ( shell& made, const char* key, float value, float low, float high, int32_t index, double& changed ) {

	gui::context& ui = made.ui;
	stock::text shown = stock::writer ( ).real ( stock::round ( static_cast < double > ( value ) * 1000.0 ) / 1000.0 ).take ( );
	int32_t place = ui.nodes.count ( );

	changed = static_cast < double > ( value );

	int32_t done = gui::number ( ui, key, shown.get ( ), static_cast < double > ( value ), OUTFIT_STEP, changed, index );

	changed = stock::clamp ( changed, static_cast < double > ( low ), static_cast < double > ( high ) );
	gui::grow ( ui, place, 1.0f );
	ui.nodes [ place ].padding = made.look.space;

	if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	if ( done == NUMBER_DRAGGING )
		ui.nodes [ place ].words = stock::writer ( ).real ( stock::round ( changed * 1000.0 ) / 1000.0 ).take ( );

	return done == NUMBER_DONE;

}

void workshop::views_outfit_shape ( shell& made, const animation::shelf_model& model, int32_t shape, stock::text& pending ) {

	gui::context& ui = made.ui;
	const models::outfit_shape& one = model.outfit.shapes [ shape ];
	stock::text typed;
	double changed = 0.0;

	views_outfit_line ( made, "outfit shape", one.name.get ( ), shape );

	if ( views_outfit_number ( made, "outfit shape worn", model.worn.shapes [ shape ], one.low, one.high, shape, changed ) )
		views_outfit_wear ( made, one.name, stock::writer ( ).fixed ( changed, 3 ).take ( ), pending );

	gui::end ( ui );

	if ( !made.animation.outfit_open )
		return;

	if ( views_outfit_names ( made, "outfit morphs", "Morph targets", "Targets it moves", one.morphs, OUTFIT_SLOTS_MOST + shape, typed ) )
		pending = action_line ( "outfit_shape" ).entity ( "id", made.selected ).text ( "name", one.name ).text ( "morphs", typed ).take ( );

	views_outfit_line ( made, "outfit limits", "Least and most", shape, true );

	if ( views_outfit_number ( made, "outfit low", one.low, -OUTFIT_FAR, one.usual, shape, changed ) )
		pending = action_line ( "outfit_shape" ).entity ( "id", made.selected ).text ( "name", one.name ).real ( "low", changed ).take ( );

	if ( views_outfit_number ( made, "outfit high", one.high, one.usual, OUTFIT_FAR, shape, changed ) )
		pending = action_line ( "outfit_shape" ).entity ( "id", made.selected ).text ( "name", one.name ).real ( "high", changed ).take ( );

	gui::end ( ui );
	views_outfit_line ( made, "outfit shape tools", "", shape, true );
	views_outfit_remove ( made, one.name, stock::text ( ), "Remove shape", pending );
	gui::end ( ui );

}

void workshop::views_outfit_tint ( shell& made, const animation::shelf_model& model, int32_t tint, stock::text& pending ) {

	gui::context& ui = made.ui;
	const models::outfit_tint& one = model.outfit.tints [ tint ];
	uint32_t worn = model.worn.tints [ tint ];
	float shade [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	stock::text typed;

	for ( int32_t a = 0; a < 3; a++ )
		shade [ a ] = static_cast < float > ( ( worn >> ( 16 - a * 8 ) ) & 255u ) / 255.0f;

	views_outfit_line ( made, "outfit tint", one.name.get ( ), tint );

	int32_t swatch = gui::swatch ( ui, "outfit swatch", shade, CHECK_SIZE + 4.0f, tint );

	if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered )
		views_inspector_toggle_picker ( made, views_inspector_picking ( made, one.name.get ( ) ) );

	int32_t place = ui.nodes.count ( );

	if ( views_machine_typed ( made, "outfit color", models::outfits_color_words ( worn ).get ( ), false, tint, typed ) )
		views_outfit_wear ( made, one.name, typed, pending );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	if ( made.picking.open && made.picking.key == views_inspector_picking ( made, one.name.get ( ) ) )
		views_outfit_picker ( made, one.name, shade, pending );

	if ( !made.animation.outfit_open )
		return;

	if ( views_outfit_names ( made, "outfit materials", "Materials", "Materials it colors", one.materials, OUTFIT_SLOTS_MOST + OUTFIT_SHAPES_MOST + tint, typed ) )
		pending = action_line ( "outfit_tint" ).entity ( "id", made.selected ).text ( "name", one.name ).text ( "materials", typed ).take ( );

	views_outfit_line ( made, "outfit tint tools", "", tint, true );
	views_outfit_remove ( made, one.name, stock::text ( ), "Remove tint", pending );
	gui::end ( ui );

}

void workshop::views_outfit_picker ( shell& made, const stock::text& name, const float* shade, stock::text& pending ) {

	double rgba [ 4 ] = { static_cast < double > ( shade [ 0 ] ), static_cast < double > ( shade [ 1 ] ), static_cast < double > ( shade [ 2 ] ), 1.0 };
	uint32_t color = 0;

	if ( made.picking.active != PICKING_NONE )
		picking_to_rgba ( made.picking, rgba );

	if ( views_picker ( made, rgba ) != PICKER_DONE )
		return;

	for ( int32_t a = 0; a < 3; a++ )
		color = ( color << 8 ) | static_cast < uint32_t > ( stock::clamp ( stock::round_to_int32 ( rgba [ a ] * 255.0 ), 0, 255 ) );

	views_outfit_wear ( made, name, models::outfits_color_words ( color ), pending );

}

void workshop::views_outfit_new ( shell& made, const char* hint, const char* action, const char* name, int32_t index, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text typed;

	views_outfit_line ( made, "outfit new", "", index );

	int32_t place = ui.nodes.count ( );

	if ( gui::text_field ( ui, "outfit new name", "", typed, index ) == gui::field_end::ENTERED && !typed.empty ( ) )
		pending = action_line ( action ).entity ( "id", made.selected ).text ( name, typed ).take ( );

	gui::field_hint ( ui, place, hint );
	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

}