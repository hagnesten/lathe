#include "workshop/views/fits/fits.h"
#include "workshop/calling/calling.h"
#include "workshop/views/body/body.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_fits_field ( shell& made, const fit_field& field, int32_t index, const stock::text& line, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::writer shown;
	stock::text typed;
	int32_t row = gui::row ( ui, "fit field", made.look.space_small, 0.0f, index );
	int32_t title = gui::label ( ui, field.title );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, title, FITS_TITLE_WIDTH, 0.0f );
	gui::tip ( ui, title, field.tip );
	shown.real ( field.value );

	int32_t held = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "fit value", shown.get ( ), typed, index ) ) && !typed.empty ( ) && !( typed == shown.get ( ) ) )
		wanted = stock::writer ( ).add ( line ).add ( action_line ( "" ).text ( field.name, typed ).take ( ) ).take ( );

	gui::grow ( ui, held, 1.0f );
	gui::end ( ui );

}

void workshop::views_fits ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const stock::text& path = made.animation.fit;
	int32_t found = animation::fits_find ( model.body.fits, path.get ( ) );
	animation::body_fit fit = found >= 0 ? model.body.fits [ found ] : animation::body_fit ( );
	int32_t held = animation::fits_part_find ( fit, made.animation.body_part );
	animation::body_fit_part part = held >= 0 ? fit.parts [ held ] : animation::body_fit_part ( );
	stock::text name = animation::anatomy_part_name ( made.animation.body_part );
	stock::text whole = action_line ( "body_fit_set" ).entity ( "id", id ).text ( "path", path ).take ( );
	stock::text one = action_line ( "body_fit_part_set" ).entity ( "id", id ).text ( "path", path ).text ( "part", name ).take ( );

	const fit_field body [ 4 ] = {
		{ "Travel", "travel", "Times the hips and feet travel along the ground; 1 goes by the length of the legs", fit.travel },
		{ "Hips up", "rise", "Meters the hips are higher, the feet staying where they are", fit.rise },
		{ "Feet apart", "apart", "Meters the feet are farther apart", fit.apart },
		{ "Touch", "touch", "How much of the way hands are moved to touch this body where they touch the other, 0 to 1", fit.touch }
	};

	const fit_field turns [ 4 ] = {
		{ "Follows", "weight", "How much of the movement the part takes, 0 to 1", part.weight },
		{ "Turn x", "x", "Degrees the part and all below it are turned about the model's x axis", part.turn.x },
		{ "Turn y", "y", "Degrees the part and all below it are turned about the model's y axis", part.turn.y },
		{ "Turn z", "z", "Degrees the part and all below it are turned about the model's z axis", part.turn.z }
	};

	gui::scroller ( ui, "body fit", made.look.space_small, made.look.space_small );
	gui::label ( ui, "Whole body", gui::tone::TEXT_DIM );

	for ( int32_t f = 0; f < 4; f++ )
		views_fits_field ( made, body [ f ], f, whole, wanted );

	gui::label ( ui, views_body_title ( name ).get ( ), gui::tone::TEXT_DIM );

	for ( int32_t f = 0; f < 4; f++ )
		views_fits_field ( made, turns [ f ], f + 4, one, wanted );

	gui::end ( ui );

}