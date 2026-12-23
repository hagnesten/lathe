#include "workshop/views/body/body.h"
#include "workshop/calling/calling.h"
#include "workshop/fleshing/fleshing.h"
#include "workshop/views/faces/faces.h"
#include "workshop/views/fits/fits.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_body ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < BODY_NARROW;
	const animation::shelf_face* face = animation::shelf_face_find ( model, made.animation.face.path.get ( ) );
	int32_t columns = gui::row ( ui, "body", made.look.space_small );

	auto middle = [ & ] {

		if ( face )
			views_faces_sources ( made, id, model, *face, wanted );
		else if ( model.body.borrowed.find ( made.animation.fit ) >= 0 )
			views_fits ( made, id, model, wanted );
		else
			views_body_joints ( made, id, model, wanted );

	};

	gui::grow ( ui, columns, 1.0f );

	if ( face )
		views_faces_controls ( made, model, *face );
	else
		views_body_parts ( made, model );

	if ( narrow ) {

		gui::grow ( ui, gui::column ( ui, "body side", made.look.space_small ), 1.0f );
		gui::column ( ui, "body borrowed", made.look.space_small, made.look.space_small );
		views_body_borrowed ( made, id, model, wanted );
		gui::end ( ui );
		middle ( );
		gui::end ( ui );

	} else {

		middle ( );
		gui::scroller ( ui, "body borrowed", made.look.space_small, made.look.space_small );
		views_body_borrowed ( made, id, model, wanted );
		gui::end ( ui );

	}

	gui::end ( ui );

}

const char* workshop::views_body_joint ( const animation::shelf_model& model, int32_t joint ) {

	const char* name = model.bones.joints [ joint ].name.get ( );
	const char* start = name;

	for ( const char* at = name; *at; at++ )
		if ( *at == ':' && at [ 1 ] )
			start = at + 1;

	return start;

}

stock::text workshop::views_body_title ( const stock::text& part ) {

	return stock::writer ( ).letter ( stock::upper ( part [ 0 ] ) ).add ( part.part ( 1, part.size ( ) - 1 ) ).take ( );

}

void workshop::views_body_note ( shell& made, const stock::text& words, gui::tone tone ) {

	gui::context& ui = made.ui;
	const gui::node* last = ui.open.empty ( ) ? nullptr : gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	float room = last && last->width > 0.0f ? last->width - made.look.space_small * 3.0f : BODY_NOTE_WIDTH;

	gui::label ( ui, gui::floating_wrap ( ui, words, stock::min ( room, BODY_NOTE_WIDTH ) ).get ( ), tone );

}

void workshop::views_body_parts ( shell& made, const animation::shelf_model& model ) {

	gui::context& ui = made.ui;

	gui::scroller ( ui, "body parts", 0.0f, made.look.space_small );
	gui::label ( ui, "Body part and its joint", gui::tone::TEXT_DIM );

	for ( int32_t p = 0; p < ANATOMY_PARTS; p++ ) {

		int32_t joint = model.body.parts [ p ];
		bool chosen = made.animation.body_part == p;

		int32_t row = gui::row ( ui, "body part", made.look.space, made.look.space_small, p );

		if ( gui::nodes_press ( ui, row ) )
			made.animation.body_part = p;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = chosen ? gui::tone::ACCENT_SOFT : ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;

		int32_t part = gui::label ( ui, views_body_title ( animation::anatomy_part_name ( p ) ).get ( ) );

		ui.nodes [ part ].inset = made.look.space_small;
		gui::size ( ui, part, BODY_PART_WIDTH, 0.0f );

		int32_t held = gui::label ( ui, joint >= 0 ? views_body_joint ( model, joint ) : "None", joint >= 0 ? gui::tone::TEXT : gui::tone::TEXT_DIM, 1 );

		gui::grow ( ui, held, 1.0f );
		gui::keep_start ( ui, held );
		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_body_joints ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text part = animation::anatomy_part_name ( made.animation.body_part );
	int32_t held = model.body.parts [ made.animation.body_part ];
	action_line line = action_line ( "body_part_set" ).entity ( "id", id ).text ( "part", part );

	gui::scroller ( ui, "body joints", 0.0f, made.look.space_small );
	gui::label ( ui, stock::writer ( ).add ( "Joint of the " ).add ( part ).get ( ), gui::tone::TEXT_DIM );

	if ( gui::selectable ( ui, "None", held < 0, model.bones.joints.count ( ) ) && held >= 0 )
		wanted = line.text ( "joint", "" ).take ( );

	for ( int32_t j = 0; j < model.bones.joints.count ( ); j++ )
		if ( gui::selectable ( ui, views_body_joint ( model, j ), held == j, j ) && held != j )
			wanted = line.text ( "joint", model.bones.joints [ j ].name ).take ( );

	gui::end ( ui );

}

void workshop::views_body_borrowed ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;

	gui::label ( ui, "Clips borrowed from", gui::tone::TEXT_DIM );

	for ( int32_t b = 0; b < model.body.borrowed.count ( ); b++ ) {

		const stock::text& path = model.body.borrowed [ b ];
		int32_t line = gui::row ( ui, "body borrow", made.look.space_small, 0.0f, b );
		int32_t name = gui::label ( ui, path.get ( ) );

		gui::align ( ui, line, gui::node_align::CENTER );
		gui::grow ( ui, name, 1.0f );
		gui::keep_end ( ui, name );

		const animation::shelf_face* face = animation::shelf_face_find ( model, path.get ( ) );
		bool shown = face && made.animation.face.path == path;
		bool fitted = made.animation.fit == path;
		int32_t fit = ui.nodes.count ( );

		if ( model.body.parts [ ANATOMY_HIPS ] >= 0 && gui::button ( ui, "Fit" ) )
			wanted = action_line ( "body_fit_edit" ).text ( "path", fitted ? stock::text ( ) : path ).take ( );

		if ( fitted && fit < ui.nodes.count ( ) )
			ui.nodes [ fit ].fill = gui::tone::ACCENT_SOFT;

		int32_t button = ui.nodes.count ( );

		if ( face && gui::button ( ui, "Face" ) )
			wanted = action_line ( "face_map_edit" ).text ( "path", shown ? stock::text ( ) : path ).take ( );

		if ( shown )
			ui.nodes [ button ].fill = gui::tone::ACCENT_SOFT;

		if ( gui::button ( ui, "Remove" ) )
			wanted = action_line ( "body_borrow_stop" ).entity ( "id", id ).text ( "path", path ).take ( );

		gui::end ( ui );

		if ( !shown && !fitted )
			continue;

		bool own = shown ? face->own : animation::fits_find ( model.body.fits, path.get ( ) ) >= 0;
		int32_t state = gui::row ( ui, "body borrow state", made.look.space_small, 0.0f, b );
		int32_t how = gui::label ( ui, shown ? ( own ? "Face set by hand" : "Face paired by names" ) : ( own ? "Fit set by hand" : "Fitted by size" ), gui::tone::TEXT_DIM );

		gui::align ( ui, state, gui::node_align::CENTER );
		gui::grow ( ui, how, 1.0f );

		if ( own && gui::button ( ui, shown ? "Pair by names" : "Reset fit" ) )
			wanted = action_line ( shown ? "face_map_reset" : "body_fit_reset" ).entity ( "id", id ).text ( "path", path ).take ( );

		gui::end ( ui );

	}

	gui::row ( ui, "body borrow add", made.look.space_small );

	int32_t field = ui.nodes.count ( );

	if ( gui::text_field ( ui, "body borrow path", "", typed ) == gui::field_end::ENTERED && !typed.empty ( ) )
		wanted = action_line ( "body_borrow" ).entity ( "id", id ).text ( "path", typed ).take ( );

	gui::field_hint ( ui, field, "Model with clips" );
	gui::grow ( ui, field, 1.0f );

	int32_t browse = ui.nodes.count ( );

	if ( gui::button ( ui, "Browse..." ) )
		made.animation.body_browse = true;

	gui::tip ( ui, browse, "Pick a model with the system's file dialog" );
	gui::end ( ui );

	if ( !model.body_problem.empty ( ) )
		views_body_note ( made, model.body_problem, gui::tone::WARNING );

	views_body_flesh ( made, id, model, wanted );

}

void workshop::views_body_flesh ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	bool has = model.flesh_stamp != 0;

	if ( model.skins.empty ( ) )
		return;

	gui::label ( ui, "Flesh", gui::tone::TEXT_DIM );

	int32_t said = gui::label ( ui, model.flesh.regions.empty ( ) ? "Skin follows joints only" : fleshing_counts ( model.flesh ).get ( ) );

	gui::tip ( ui, said, "How the skin bulges and creases at each joint, learned from bending it" );

	if ( !model.flesh.regions.empty ( ) )
		gui::label ( ui, fleshing_kept ( model.flesh ).get ( ) );

	gui::row ( ui, "body flesh", made.look.space_small );

	int32_t button = ui.nodes.count ( );

	if ( gui::button ( ui, has ? "Make again" : "Make flesh" ) )
		wanted = action_line ( "flesh_make" ).entity ( "id", id ).take ( );

	gui::tip ( ui, button, "Bend every joint many ways, let the skin settle and learn its shapes" );

	if ( has && gui::button ( ui, "Remove" ) )
		wanted = action_line ( "flesh_remove" ).entity ( "id", id ).take ( );

	gui::end ( ui );
	if ( !model.flesh_problem.empty ( ) )
		views_body_note ( made, model.flesh_problem, gui::tone::WARNING );

}