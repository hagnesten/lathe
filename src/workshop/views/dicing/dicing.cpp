#include "workshop/views/dicing/dicing.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/dicing/dicing.h"
#include "workshop/views/space/space.h"
#include "workshop/views/viewer/viewer.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "play/cels/playing/playing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_dicing ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	int32_t count = play::cel_frame_count ( *shown.sheet );

	view.picked = stock::clamp ( view.picked, 0, count - 1 );

	if ( ui.keys.escape )
		view.hold = dicing_hold::NONE;

	if ( shown.narrow )
		views_dicing_bar ( made, shown, wanted );

	gui::grow ( ui, gui::row ( ui, "dicing body", made.look.space ), 1.0f );
	views_dicing_list ( made, shown, wanted );

	int32_t middle = gui::column ( ui, "dicing sheet side", made.look.space_small );

	gui::grow ( ui, middle, 2.0f );

	if ( !shown.narrow )
		views_dicing_bar ( made, shown, wanted );

	int32_t sheet = gui::viewport ( ui, "dicing sheet", views_dicing_sheet_draw, &made );

	views_dicing_sheet_input ( made, shown, views_cels_place ( made, sheet ), wanted );
	gui::end ( ui );

	int32_t right = gui::column ( ui, "dicing preview side", made.look.space_small );

	if ( shown.narrow )
		gui::size ( ui, right, DICING_VIEW_SIDE, 0.0f );
	else
		gui::grow ( ui, right, 1.0f );

	int32_t preview = gui::viewport ( ui, "dicing preview", views_dicing_preview_draw, &made );

	views_dicing_preview_input ( made, shown, views_cels_place ( made, preview ), wanted );
	views_dicing_fields ( made, shown, wanted );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_dicing_switch ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "dicing switch", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );

	if ( views_space_mode_button ( made, "Clips", !made.dicing.open ) )
		made.dicing.open = false;

	gui::tip ( ui, ui.nodes.count ( ) - 1, "The clips of the sheet, step by step" );

	if ( views_space_mode_button ( made, "Cells", made.dicing.open ) )
		made.dicing.open = true;

	gui::tip ( ui, ui.nodes.count ( ) - 1, "The cells the picture is cut into, with their names, pivots and borders" );
	gui::end ( ui );

}

void workshop::views_dicing_list ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	int32_t side = gui::column ( ui, "dicing cells", made.look.space_small );
	int32_t count = play::cel_frame_count ( *shown.sheet );
	int32_t last = 0;

	gui::size ( ui, side, shown.narrow ? CELS_VIEW_LIST_NARROW : CELS_VIEW_LIST, 0.0f );
	views_dicing_switch ( made );

	int32_t list = gui::scroller ( ui, "dicing cell rows" );

	gui::grow ( ui, list, 1.0f );

	if ( view.shown != view.picked )
		gui::scroller_reveal ( ui, list, view.picked, DICING_VIEW_ROW );

	view.shown = view.picked;

	int32_t first = gui::scroller_rows_begin ( ui, list, count, DICING_VIEW_ROW, last );

	view.rows.clear ( );

	for ( int32_t i = first; i < last; i++ )
		view.rows.push ( { &made, i } );

	for ( int32_t i = first; i < last; i++ )
		views_dicing_line ( made, shown, i, i - first, wanted );

	gui::scroller_rows_end ( ui, count, DICING_VIEW_ROW, last );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_dicing_line ( shell& made, const cels_shown& shown, int32_t cell, int32_t row, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	play::cel_cell at = views_dicing_cell ( made, shown, cell );
	int32_t line = gui::row ( ui, "dicing cell", made.look.space_small, made.look.space_small, cell );
	bool hovered = ui.nodes [ line ].hovered;

	gui::align ( ui, line, gui::node_align::CENTER );
	ui.nodes [ line ].want_height = DICING_VIEW_ROW;
	ui.nodes [ line ].radius = made.look.radius;
	ui.nodes [ line ].ruled = true;
	ui.nodes [ line ].fill = view.picked == cell ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;

	int32_t thumb = gui::viewport ( ui, "dicing thumb", views_dicing_thumb_draw, &view.rows [ row ] );

	ui.nodes [ thumb ].grow = 0.0f;
	gui::size ( ui, thumb, DICING_VIEW_THUMB, DICING_VIEW_THUMB );

	stock::text words = views_dicing_named ( shown, cell );
	int32_t name = gui::label ( ui, words.get ( ) );

	gui::grow ( ui, name, 1.0f );
	ui.nodes [ name ].cut_end = true;
	ui.nodes [ name ].tip = stock::writer ( ).add ( words ).add ( ", " ).number ( at.width ).add ( " x " ).number ( at.height ).take ( );

	if ( !shown.narrow )
		gui::label ( ui, stock::writer ( ).number ( at.width ).add ( " x " ).number ( at.height ).get ( ), gui::tone::TEXT_DIM );

	gui::end ( ui );

	if ( !hovered || !ui.pointer.down || ui.was_down )
		return;

	view.picked = cell;
	view.shown = cell;

	if ( ui.pointer.twice && !made.play.playing )
		wanted = views_cels_line ( made, "cels_use" ).number ( "cell", cell ).take ( );

}

void workshop::views_dicing_bar ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	int32_t bar = gui::row ( ui, "dicing bar", made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::size ( ui, bar, 0.0f, made.look.control_height );

	if ( views_space_mode_button ( made, "Fit", view.zoom == 0.0f ) ) {

		view.zoom = 0.0f;
		view.moved [ 0 ] = 0.0f;
		view.moved [ 1 ] = 0.0f;

	}

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Show the whole sheet; the wheel zooms and the middle button moves it" );

	if ( views_space_mode_button ( made, "1:1", view.zoom == 1.0f ) ) {

		view.zoom = 1.0f;
		view.moved [ 0 ] = 0.0f;
		view.moved [ 1 ] = 0.0f;

	}

	gui::tip ( ui, ui.nodes.count ( ) - 1, "One pixel of the picture on one of the screen" );

	if ( !made.play.playing )
		views_dicing_ways ( made, shown, wanted );

	gui::end ( ui );

	if ( !shown.narrow || made.play.playing )
		return;

	int32_t second = gui::row ( ui, "dicing bar numbers", made.look.space_small );

	gui::align ( ui, second, gui::node_align::CENTER );
	gui::size ( ui, second, 0.0f, made.look.control_height );
	views_dicing_numbers ( made );
	gui::end ( ui );

}

void workshop::views_dicing_ways ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	stock::list < stock::text > ways;
	int32_t picked = -1;

	ways.push ( stock::text ( "At gaps" ) );
	ways.push ( stock::text ( "By a grid" ) );
	gui::space ( ui, "dicing bar rest", 1.0f );

	int32_t way = ui.nodes.count ( );

	if ( gui::choice ( ui, "dicing way", ways [ view.gaps ? 0 : 1 ].get ( ), ways, picked ) && picked >= 0 )
		view.gaps = picked == 0;

	gui::size ( ui, way, DICING_VIEW_WAY, made.look.control_height );
	gui::tip ( ui, way, "How Cut finds the cells: at the clear gaps between what is drawn, or by a grid" );

	if ( !shown.narrow )
		views_dicing_numbers ( made );

	if ( !shell_button ( made, "Cut", "cels_cut" ) )
		return;

	action_line line = views_cels_line ( made, "cels_cut" );

	if ( view.gaps )
		line.text ( "way", "gaps" ).number ( "apart", view.apart ).number ( "least", view.least );
	else
		line.text ( "way", "grid" ).number ( "width", view.width ).number ( "height", view.height ).number ( "margin", view.margin ).number ( "spacing", view.spacing );

	wanted = line.take ( );

}

void workshop::views_dicing_numbers ( shell& made ) {

	dicing_view& view = made.dicing;
	int32_t typed = 0;

	if ( view.gaps ) {

		if ( views_dicing_number ( made, "dicing apart", "Apart", "Parts with fewer clear pixels than this between them become one cell", view.apart, 0.0f, typed ) )
			view.apart = stock::min ( typed, 256 );

		if ( views_dicing_number ( made, "dicing least", "Least", "What is smaller than this both ways is left out", view.least, 0.0f, typed ) )
			view.least = stock::clamp ( typed, 1, 1024 );

		return;

	}

	if ( views_dicing_number ( made, "dicing width", "Cell", "A cell's width in pixels", view.width, 0.0f, typed ) )
		view.width = stock::clamp ( typed, 1, CEL_PIXELS_MOST );

	if ( views_dicing_number ( made, "dicing height", "", "A cell's height in pixels", view.height, 0.0f, typed ) )
		view.height = stock::clamp ( typed, 1, CEL_PIXELS_MOST );

	if ( views_dicing_number ( made, "dicing margin", "Margin", "Pixels before the first cell, across and down", view.margin, 0.0f, typed ) )
		view.margin = stock::min ( typed, CEL_PIXELS_MOST );

	if ( views_dicing_number ( made, "dicing spacing", "Gap", "Pixels between the cells", view.spacing, 0.0f, typed ) )
		view.spacing = stock::min ( typed, CEL_PIXELS_MOST );

}

void workshop::views_dicing_fields ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t cell = made.dicing.picked;
	const char* keys [ 2 ] [ 2 ] = { { "x", "y" }, { "width", "height" } };
	const char* names [ 2 ] = { "Place", "Size" };
	const char* letters [ 2 ] [ 2 ] = { { "x", "y" }, { "w", "h" } };
	const char* tips [ 2 ] [ 2 ] = { { "Its left in the picture, in pixels", "Its top in the picture, in pixels" }, { "Its width in pixels", "Its height in pixels" } };
	stock::text typed;

	if ( made.play.playing )
		return;

	stock::text name = cell < shown.sheet->frames.count ( ) ? shown.sheet->frames [ cell ].name : stock::text ( );
	int32_t row = gui::row ( ui, "dicing name", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Name", gui::tone::TEXT_DIM ), DICING_VIEW_NAME, 0.0f );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "dicing name field", name.get ( ), typed ) ) && !( typed == name ) )
		wanted = views_cels_line ( made, "cels_cell" ).number ( "cell", cell ).text ( "name", typed ).take ( );

	gui::grow ( ui, field, 1.0f );
	gui::field_hint ( ui, field, stock::writer ( ).add ( "Cell " ).number ( cell ).get ( ) );
	gui::tip ( ui, field, "The name a script, a picture field and the inspector call the cell by" );
	gui::end ( ui );

	play::cel_cell at = views_dicing_cell ( made, shown, cell );
	const int32_t values [ 2 ] [ 2 ] = { { at.x, at.y }, { at.width, at.height } };

	for ( int32_t r = 0; r < 2; r++ ) {

		int32_t value = 0;
		int32_t line = gui::row ( ui, names [ r ], made.look.space_small );

		gui::align ( ui, line, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, names [ r ], gui::tone::TEXT_DIM ), DICING_VIEW_NAME, 0.0f );

		for ( int32_t i = 0; i < 2; i++ )
			if ( views_dicing_number ( made, keys [ r ] [ i ], letters [ r ] [ i ], tips [ r ] [ i ], values [ r ] [ i ], 1.0f, value ) )
				wanted = views_cels_line ( made, "cels_cell" ).number ( "cell", cell ).number ( keys [ r ] [ i ], value ).take ( );

		gui::end ( ui );

	}

	views_dicing_border ( made, shown, wanted );
	views_dicing_acts ( made, shown, wanted );

}

void workshop::views_dicing_border ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const char* sides [ 4 ] = { "left", "bottom", "right", "top" };
	const char* letters [ 4 ] = { "L", "B", "R", "T" };
	const char* tips [ 4 ] = { "Pixels at the left that keep their size when the sprite is stretched", "Pixels at the bottom that keep their size when the sprite is stretched", "Pixels at the right that keep their size when the sprite is stretched", "Pixels at the top that keep their size when the sprite is stretched" };
	stock::vector4 border = views_dicing_edges ( made, shown );
	const float values [ 4 ] = { border.x, border.y, border.z, border.w };
	int32_t value = 0;
	int32_t row = gui::row ( ui, "dicing border", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Border", gui::tone::TEXT_DIM ), DICING_VIEW_NAME, 0.0f );

	for ( int32_t i = 0; i < 4; i++ )
		if ( views_dicing_number ( made, sides [ i ], shown.narrow ? "" : letters [ i ], tips [ i ], static_cast < int32_t > ( values [ i ] ), 1.0f, value ) )
			wanted = views_cels_line ( made, "cels_border" ).number ( "cell", made.dicing.picked ).number ( sides [ i ], value ).take ( );

	gui::end ( ui );

}

void workshop::views_dicing_acts ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t cell = made.dicing.picked;
	int32_t row = gui::row ( ui, "dicing acts", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );

	bool place = shown.narrow ? shell_icon_tool ( made, "Place it in the scene", "cels_place", gui::glyph::ADD, gui::tone::NONE ) : shell_button ( made, "Place in scene", "cels_place" );

	if ( place )
		wanted = views_cels_line ( made, "cels_place" ).number ( "cell", cell ).take ( );

	bool shows = shown.narrow ? shell_icon_tool ( made, "Show it on the sprite", "cels_use", gui::glyph::PIN, gui::tone::NONE ) : shell_button ( made, "Show", "cels_use" );

	if ( shows )
		wanted = views_cels_line ( made, "cels_use" ).number ( "cell", cell ).take ( );

	bool traces = shown.narrow ? shell_icon_tool ( made, "Trace its shape", "cels_trace", gui::glyph::SHAPES, gui::tone::NONE ) : shell_button ( made, "Trace shape", "cels_trace" );

	if ( traces )
		wanted = views_cels_line ( made, "cels_trace" ).text ( "frames", stock::writer ( ).number ( cell ).take ( ) ).take ( );

	gui::space ( ui, "dicing acts rest", 1.0f );

	if ( shell_icon_tool ( made, "Remove the cell", "cels_remove", gui::glyph::REMOVE, gui::tone::NONE, play::cel_frame_count ( *shown.sheet ) > 1 ) )
		wanted = views_cels_line ( made, "cels_remove" ).text ( "part", "cell" ).number ( "name", cell ).take ( );

	gui::end ( ui );

}

bool workshop::views_dicing_number ( shell& made, const char* key, const char* name, const char* tip, int32_t value, float label, int32_t& typed ) {

	gui::context& ui = made.ui;
	double got = 0.0;

	if ( name [ 0 ] )
		gui::label ( ui, name, gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	int32_t done = gui::number ( ui, key, stock::writer ( ).number ( value ).get ( ), static_cast < double > ( value ), 1.0, got );

	gui::size ( ui, field, DICING_VIEW_NUMBER, made.look.control_height );
	gui::tip ( ui, field, tip );

	if ( label > 0.0f )
		gui::grow ( ui, field, label );

	if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	typed = static_cast < int32_t > ( stock::clamp ( stock::round ( got ), 0.0, static_cast < double > ( CEL_PIXELS_MOST ) ) );

	return done != NUMBER_NONE && done != NUMBER_WRONG && typed != value;

}

bool workshop::views_dicing_shortcut ( shell& made, const char* chord ) {

	cels_shown shown;
	dicing_view& view = made.dicing;

	if ( !view.open || made.play.playing || made.ui.frame - view.over_at > 1 || !stock::equal ( chord, "Delete" ) || !views_cels_read ( made, shown ) || play::cel_frame_count ( *shown.sheet ) < 2 )
		return false;

	shell_act ( made, views_cels_line ( made, "cels_remove" ).text ( "part", "cell" ).number ( "name", view.picked ) );

	return true;

}

stock::text workshop::views_dicing_named ( const cels_shown& shown, int32_t cell ) {

	if ( cell < shown.sheet->frames.count ( ) && !shown.sheet->frames [ cell ].name.empty ( ) )
		return shown.sheet->frames [ cell ].name;

	return stock::writer ( ).add ( "Cell " ).number ( cell ).take ( );

}

play::cel_cell workshop::views_dicing_cell ( const shell& made, const cels_shown& shown, int32_t cell ) {

	const play::cel_sheet& sheet = *shown.sheet;
	const dicing_view& view = made.dicing;
	play::cel_cell at;

	if ( cell == view.picked && ( view.hold == dicing_hold::MOVE ) )
		return view.cell;

	if ( sheet.width > 0 )
		return play::cel_cell_at ( sheet, cell );

	at.width = stock::max ( view.sized [ 0 ] / sheet.columns, 1 );
	at.height = stock::max ( view.sized [ 1 ] / sheet.rows, 1 );
	at.x = cell % sheet.columns * at.width;
	at.y = cell / sheet.columns * at.height;

	return at;

}

bool workshop::views_dicing_measure ( const shell& made, const cels_shown& shown, int32_t& width, int32_t& height ) {

	width = shown.sheet->width > 0 ? shown.sheet->width : made.dicing.sized [ 0 ];
	height = shown.sheet->width > 0 ? shown.sheet->height : made.dicing.sized [ 1 ];

	return width > 0 && height > 0 && !shown.picture.empty ( );

}

bool workshop::views_dicing_sheet ( const shell& made, const cels_shown& shown, const cels_box& room, cels_box& out, float& zoom ) {

	const dicing_view& view = made.dicing;
	int32_t width = 0;
	int32_t height = 0;

	if ( !views_dicing_measure ( made, shown, width, height ) || room.width <= 2.0f * DICING_VIEW_MARGIN || room.height <= 2.0f * DICING_VIEW_MARGIN )
		return false;

	float fit = stock::min ( ( room.width - 2.0f * DICING_VIEW_MARGIN ) / static_cast < float > ( width ), ( room.height - 2.0f * DICING_VIEW_MARGIN ) / static_cast < float > ( height ) );

	zoom = view.zoom > 0.0f ? view.zoom : stock::min ( fit, DICING_VIEW_FIT_MOST );
	out.width = static_cast < float > ( width ) * zoom;
	out.height = static_cast < float > ( height ) * zoom;
	out.x = stock::round ( room.x + ( room.width - out.width ) * 0.5f + view.moved [ 0 ] );
	out.y = stock::round ( room.y + ( room.height - out.height ) * 0.5f + view.moved [ 1 ] );

	return true;

}

workshop::cels_box workshop::views_dicing_screen ( const play::cel_cell& cell, const cels_box& sheet, float zoom ) {

	float left = stock::round ( sheet.x + static_cast < float > ( cell.x ) * zoom );
	float top = stock::round ( sheet.y + static_cast < float > ( cell.y ) * zoom );

	return { left, top, stock::round ( sheet.x + static_cast < float > ( cell.x + cell.width ) * zoom ) - left, stock::round ( sheet.y + static_cast < float > ( cell.y + cell.height ) * zoom ) - top };

}

int32_t workshop::views_dicing_sides ( const shell& made, const cels_box& box ) {

	float x = made.ui.pointer.x;
	float y = made.ui.pointer.y;
	int32_t sides = 0;

	if ( x < box.x - DICING_VIEW_REACH || y < box.y - DICING_VIEW_REACH || x > box.x + box.width + DICING_VIEW_REACH || y > box.y + box.height + DICING_VIEW_REACH )
		return 0;

	float across = stock::min ( DICING_VIEW_REACH, box.width * 0.25f );
	float down = stock::min ( DICING_VIEW_REACH, box.height * 0.25f );

	if ( x <= box.x + across )
		sides |= DICING_VIEW_LEFT;
	else if ( x >= box.x + box.width - across )
		sides |= DICING_VIEW_RIGHT;

	if ( y <= box.y + down )
		sides |= DICING_VIEW_TOP;
	else if ( y >= box.y + box.height - down )
		sides |= DICING_VIEW_BOTTOM;

	return sides;

}

int32_t workshop::views_dicing_under ( const shell& made, const cels_shown& shown, float x, float y ) {

	int32_t found = CEL_NONE;
	int64_t least = 0;

	for ( int32_t i = 0; i < play::cel_frame_count ( *shown.sheet ); i++ ) {

		play::cel_cell cell = views_dicing_cell ( made, shown, i );

		if ( x < static_cast < float > ( cell.x ) || y < static_cast < float > ( cell.y ) || x >= static_cast < float > ( cell.x + cell.width ) || y >= static_cast < float > ( cell.y + cell.height ) )
			continue;

		if ( found != CEL_NONE && dicing_area ( cell ) >= least )
			continue;

		found = i;
		least = dicing_area ( cell );

	}

	return found;

}

void workshop::views_dicing_cursor ( shell& made, int32_t sides ) {

	bool across = ( sides & ( DICING_VIEW_LEFT | DICING_VIEW_RIGHT ) ) != 0;
	bool down = ( sides & ( DICING_VIEW_TOP | DICING_VIEW_BOTTOM ) ) != 0;
	bool falls = sides == ( DICING_VIEW_LEFT | DICING_VIEW_TOP ) || sides == ( DICING_VIEW_RIGHT | DICING_VIEW_BOTTOM );

	made.cursor = across && down ? falls ? SHELL_CURSOR_SLANT_DOWN : SHELL_CURSOR_SLANT_UP : across ? SHELL_CURSOR_ACROSS : down ? SHELL_CURSOR_DOWN : SHELL_CURSOR_MOVE;

}

void workshop::views_dicing_sheet_input ( shell& made, const cels_shown& shown, const cels_box& room, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	bool over = gui::input_hits ( ui.pointer, room.x, room.y, room.width, room.height ) && !gui::nodes_over_block ( ui );
	cels_box sheet;
	float zoom = 1.0f;
	int32_t width = 0;
	int32_t height = 0;

	if ( over )
		view.over_at = ui.frame;

	if ( over && ui.pointer.middle && !view.panning ) {

		view.panning = true;
		view.last [ 0 ] = ui.pointer.x;
		view.last [ 1 ] = ui.pointer.y;

	}

	view.panning = view.panning && ui.pointer.middle;

	if ( view.panning ) {

		view.moved [ 0 ] += ui.pointer.x - view.last [ 0 ];
		view.moved [ 1 ] += ui.pointer.y - view.last [ 1 ];
		view.last [ 0 ] = ui.pointer.x;
		view.last [ 1 ] = ui.pointer.y;

	}

	if ( !views_dicing_measure ( made, shown, width, height ) || !views_dicing_sheet ( made, shown, room, sheet, zoom ) )
		return;

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		ui.wheel_used = true;
		views_dicing_zoom ( made, room, zoom );
		views_dicing_sheet ( made, shown, room, sheet, zoom );

	}

	if ( made.play.playing )
		return;

	if ( over && ui.pointer.down && !ui.was_down && view.hold == dicing_hold::NONE )
		views_dicing_press ( made, shown, sheet, zoom );

	bool shaping = view.hold == dicing_hold::MOVE || view.hold == dicing_hold::DRAW;

	if ( shaping )
		views_dicing_drag ( made, ( ui.pointer.x - sheet.x ) / zoom, ( ui.pointer.y - sheet.y ) / zoom, width, height );

	if ( shaping && !ui.pointer.down )
		views_dicing_release ( made, shown, wanted );

	if ( shaping )
		views_dicing_cursor ( made, view.hold == dicing_hold::DRAW ? DICING_VIEW_RIGHT | DICING_VIEW_BOTTOM : view.sides );

	if ( shaping || !over )
		return;

	cels_box box = views_dicing_screen ( views_dicing_cell ( made, shown, view.picked ), sheet, zoom );
	int32_t sides = views_dicing_sides ( made, box );

	if ( sides || gui::input_hits ( ui.pointer, box.x, box.y, box.width, box.height ) )
		views_dicing_cursor ( made, sides );
	else
		made.cursor = SHELL_CURSOR_AIM;

}

void workshop::views_dicing_zoom ( shell& made, const cels_box& room, float zoom ) {

	dicing_view& view = made.dicing;
	float next = stock::clamp ( zoom * stock::pow ( DICING_VIEW_ZOOM, made.ui.pointer.wheel ), DICING_VIEW_ZOOM_LEAST, DICING_VIEW_ZOOM_MOST );
	float grown = next / zoom;

	view.moved [ 0 ] = ( made.ui.pointer.x - room.x - room.width * 0.5f ) * ( 1.0f - grown ) + view.moved [ 0 ] * grown;
	view.moved [ 1 ] = ( made.ui.pointer.y - room.y - room.height * 0.5f ) * ( 1.0f - grown ) + view.moved [ 1 ] * grown;
	view.zoom = next;

}

void workshop::views_dicing_press ( shell& made, const cels_shown& shown, const cels_box& sheet, float zoom ) {

	dicing_view& view = made.dicing;
	play::cel_cell cell = views_dicing_cell ( made, shown, view.picked );
	int32_t sides = views_dicing_sides ( made, views_dicing_screen ( cell, sheet, zoom ) );
	float x = ( made.ui.pointer.x - sheet.x ) / zoom;
	float y = ( made.ui.pointer.y - sheet.y ) / zoom;
	int32_t under = views_dicing_under ( made, shown, x, y );

	view.from [ 0 ] = x;
	view.from [ 1 ] = y;
	view.sides = sides;

	if ( sides == 0 && under < 0 ) {

		view.hold = dicing_hold::DRAW;
		view.cell = play::cel_cell ( );

		return;

	}

	if ( sides == 0 )
		view.picked = under;

	view.cell = views_dicing_cell ( made, shown, view.picked );
	view.border = { static_cast < float > ( view.cell.x ), static_cast < float > ( view.cell.y ), static_cast < float > ( view.cell.width ), static_cast < float > ( view.cell.height ) };
	view.hold = dicing_hold::MOVE;

}

void workshop::views_dicing_drag ( shell& made, float x, float y, int32_t width, int32_t height ) {

	dicing_view& view = made.dicing;
	const int32_t most [ 2 ] = { width, height };
	const float now [ 2 ] = { x, y };
	const int32_t start [ 2 ] = { static_cast < int32_t > ( view.border.x ), static_cast < int32_t > ( view.border.y ) };
	const int32_t long_ago [ 2 ] = { static_cast < int32_t > ( view.border.z ), static_cast < int32_t > ( view.border.w ) };
	const int32_t low [ 2 ] = { DICING_VIEW_LEFT, DICING_VIEW_TOP };
	const int32_t high [ 2 ] = { DICING_VIEW_RIGHT, DICING_VIEW_BOTTOM };
	int32_t from [ 2 ] = { };
	int32_t to [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( view.hold == dicing_hold::DRAW ) {

			from [ i ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( stock::min ( now [ i ], view.from [ i ] ), 0.0f, static_cast < float > ( most [ i ] - 1 ) ) ) );
			to [ i ] = static_cast < int32_t > ( stock::ceil ( stock::clamp ( stock::max ( now [ i ], view.from [ i ] ), 1.0f, static_cast < float > ( most [ i ] ) ) ) );

			continue;

		}

		int32_t gone = static_cast < int32_t > ( stock::round ( stock::clamp ( now [ i ] - view.from [ i ], -static_cast < float > ( CEL_PIXELS_MOST ), static_cast < float > ( CEL_PIXELS_MOST ) ) ) );

		from [ i ] = start [ i ];
		to [ i ] = start [ i ] + long_ago [ i ];

		if ( view.sides == 0 ) {

			from [ i ] = stock::clamp ( start [ i ] + gone, 0, stock::max ( most [ i ] - long_ago [ i ], 0 ) );
			to [ i ] = from [ i ] + long_ago [ i ];

		}

		if ( view.sides & low [ i ] )
			from [ i ] = stock::clamp ( from [ i ] + gone, 0, to [ i ] - 1 );

		if ( view.sides & high [ i ] )
			to [ i ] = stock::clamp ( to [ i ] + gone, from [ i ] + 1, most [ i ] );

	}

	view.cell = { from [ 0 ], from [ 1 ], stock::max ( to [ 0 ] - from [ 0 ], 1 ), stock::max ( to [ 1 ] - from [ 1 ], 1 ) };

}

void workshop::views_dicing_release ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	dicing_view& view = made.dicing;
	const play::cel_cell cell = view.cell;
	bool draws = view.hold == dicing_hold::DRAW;
	bool moved = static_cast < float > ( cell.x ) != view.border.x || static_cast < float > ( cell.y ) != view.border.y || static_cast < float > ( cell.width ) != view.border.z || static_cast < float > ( cell.height ) != view.border.w;

	view.hold = dicing_hold::NONE;

	if ( draws ? cell.width < 2 || cell.height < 2 : !moved )
		return;

	action_line line = views_cels_line ( made, "cels_cell" );

	if ( draws )
		view.picked = play::cel_frame_count ( *shown.sheet );
	else
		line.number ( "cell", view.picked );

	wanted = line.number ( "x", cell.x ).number ( "y", cell.y ).number ( "width", cell.width ).number ( "height", cell.height ).take ( );

}

void workshop::views_dicing_preview_input ( shell& made, const cels_shown& shown, const cels_box& room, stock::text& wanted ) {

	gui::context& ui = made.ui;
	dicing_view& view = made.dicing;
	play::cel_cell cell = views_dicing_cell ( made, shown, view.picked );
	cels_box box = views_cels_fit ( room, static_cast < float > ( cell.width ), static_cast < float > ( cell.height ) );
	bool over = gui::input_hits ( ui.pointer, room.x, room.y, room.width, room.height ) && !gui::nodes_over_block ( ui );

	if ( made.play.playing || !( box.width > 0.0f ) || !( box.height > 0.0f ) )
		return;

	float across = ( ui.pointer.x - box.x ) / box.width;
	float up = 1.0f - ( ui.pointer.y - box.y ) / box.height;
	stock::vector4 border = views_dicing_edges ( made, shown );
	stock::vector2 pivot = views_dicing_pivot ( made, shown );
	const float wide = static_cast < float > ( cell.width );
	const float high = static_cast < float > ( cell.height );
	const float places [ 4 ] = { border.x / wide, border.y / high, 1.0f - border.z / wide, 1.0f - border.w / high };

	if ( view.hold == dicing_hold::PIVOT )
		view.pivot = { stock::clamp ( across, -1.0f, 2.0f ), stock::clamp ( up, -1.0f, 2.0f ) };

	if ( view.hold == dicing_hold::BORDER ) {

		float* sides [ 4 ] = { &view.border.x, &view.border.y, &view.border.z, &view.border.w };
		const float asked [ 4 ] = { across * wide, up * high, ( 1.0f - across ) * wide, ( 1.0f - up ) * high };
		float most = ( view.sides & 1 ? high : wide ) - *sides [ ( view.sides + 2 ) & 3 ];

		*sides [ view.sides ] = stock::clamp ( stock::round ( asked [ view.sides ] ), 0.0f, stock::max ( most, 0.0f ) );
		made.cursor = view.sides & 1 ? SHELL_CURSOR_DOWN : SHELL_CURSOR_ACROSS;

	}

	if ( view.hold == dicing_hold::PIVOT || view.hold == dicing_hold::BORDER ) {

		if ( ui.pointer.down )
			return;

		wanted = view.hold == dicing_hold::PIVOT ? views_cels_line ( made, "cels_pivot" ).number ( "frame", view.picked ).real ( "x", static_cast < double > ( view.pivot.x ) ).real ( "y", static_cast < double > ( view.pivot.y ) ).take ( ) : views_cels_line ( made, "cels_border" ).number ( "cell", view.picked ).number ( "left", static_cast < int32_t > ( view.border.x ) ).number ( "bottom", static_cast < int32_t > ( view.border.y ) ).number ( "right", static_cast < int32_t > ( view.border.z ) ).number ( "top", static_cast < int32_t > ( view.border.w ) ).take ( );
		view.hold = dicing_hold::NONE;

		return;

	}

	if ( !over || view.hold != dicing_hold::NONE )
		return;

	bool pressed = ui.pointer.down && !ui.was_down;

	if ( stock::abs ( across - pivot.x ) * box.width <= CELS_VIEW_GRIP && stock::abs ( up - pivot.y ) * box.height <= CELS_VIEW_GRIP ) {

		made.cursor = SHELL_CURSOR_MOVE;

		if ( pressed ) {

			view.pivot = pivot;
			view.hold = dicing_hold::PIVOT;

		}

		return;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		float off = i & 1 ? stock::abs ( up - places [ i ] ) * box.height : stock::abs ( across - places [ i ] ) * box.width;

		if ( off > DICING_VIEW_REACH )
			continue;

		made.cursor = i & 1 ? SHELL_CURSOR_DOWN : SHELL_CURSOR_ACROSS;

		if ( pressed ) {

			view.border = border;
			view.sides = i;
			view.hold = dicing_hold::BORDER;

		}

		return;

	}

}

stock::vector4 workshop::views_dicing_edges ( const shell& made, const cels_shown& shown ) {

	const dicing_view& view = made.dicing;

	if ( view.hold == dicing_hold::BORDER )
		return view.border;

	return view.picked < shown.sheet->frames.count ( ) ? shown.sheet->frames [ view.picked ].border : stock::vector4 { 0.0f, 0.0f, 0.0f, 0.0f };

}

stock::vector2 workshop::views_dicing_pivot ( const shell& made, const cels_shown& shown ) {

	const dicing_view& view = made.dicing;

	if ( view.hold == dicing_hold::PIVOT )
		return view.pivot;

	if ( view.picked < shown.sheet->frames.count ( ) && shown.sheet->frames [ view.picked ].pivoted )
		return shown.sheet->frames [ view.picked ].pivot;

	return { shown.sprite.pivot.x, shown.sprite.pivot.y };

}

void workshop::views_dicing_sheet_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	dicing_view& view = made.dicing;
	const float* line = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float room [ 4 ] = { x, y, width, height };
	cels_shown shown;
	cels_box sheet;
	stock::text problem;
	float zoom = 1.0f;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !views_cels_read ( made, shown ) || shown.picture.empty ( ) )
		return;

	views_viewer_measured ( paint, shown.picture, view.sized [ 0 ], view.sized [ 1 ], problem );

	if ( !views_dicing_sheet ( made, shown, { x, y, width, height }, sheet, zoom ) )
		return;

	const float center [ 2 ] = { sheet.x + sheet.width * 0.5f, sheet.y + sheet.height * 0.5f };
	const float size [ 2 ] = { sheet.width, sheet.height };
	viewer_box squares;

	squares.x = sheet.x;
	squares.y = sheet.y;
	squares.width = sheet.width;
	squares.height = sheet.height;
	graphics::canvas_clip_push ( paint, x, y, width, height );
	views_viewer_squares ( made, paint, squares, room );
	graphics::canvas_game_picture ( paint, shown.picture, center, size, 0.0f, whole, white, false, false, zoom >= 1.0f );

	for ( int32_t i = 0; i < play::cel_frame_count ( *shown.sheet ); i++ ) {

		cels_box cell = views_dicing_screen ( views_dicing_cell ( made, shown, i ), sheet, zoom );

		if ( i != view.picked && cell.x < x + width && cell.y < y + height && cell.x + cell.width > x && cell.y + cell.height > y )
			graphics::canvas_frame ( paint, cell.x, cell.y, cell.width, cell.height, 0.0f, 1.0f, line );

	}

	cels_box cell = views_dicing_screen ( view.hold == dicing_hold::DRAW ? view.cell : views_dicing_cell ( made, shown, view.picked ), sheet, zoom );

	graphics::canvas_frame ( paint, cell.x - 1.0f, cell.y - 1.0f, cell.width + 2.0f, cell.height + 2.0f, 0.0f, 2.0f, mark );

	for ( int32_t i = 0; i < 4 && !made.play.playing; i++ )
		graphics::canvas_rectangle ( paint, ( i & 1 ? cell.x + cell.width : cell.x ) - DICING_VIEW_HANDLE * 0.5f, ( i & 2 ? cell.y + cell.height : cell.y ) - DICING_VIEW_HANDLE * 0.5f, DICING_VIEW_HANDLE, DICING_VIEW_HANDLE, mark );

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_dicing_thumb_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const dicing_row& row = *static_cast < const dicing_row* > ( given );
	shell& made = *static_cast < shell* > ( row.owner );
	cels_shown shown;

	if ( !views_cels_read ( made, shown ) || row.cell >= play::cel_frame_count ( *shown.sheet ) )
		return;

	play::cel_cell cell = views_dicing_cell ( made, shown, row.cell );
	float scale = stock::min ( width / static_cast < float > ( cell.width ), height / static_cast < float > ( cell.height ) );
	float wide = static_cast < float > ( cell.width ) * scale;
	float high = static_cast < float > ( cell.height ) * scale;

	views_cels_picture ( paint, shown, row.cell, { x + ( width - wide ) * 0.5f, y + ( height - high ) * 0.5f, wide, high } );

}

void workshop::views_dicing_preview_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const dicing_view& view = made.dicing;
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* under = gui::style_color ( made.look, gui::tone::BACKGROUND );
	const float room [ 4 ] = { x, y, width, height };
	cels_shown shown;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !views_cels_read ( made, shown ) || view.picked >= play::cel_frame_count ( *shown.sheet ) )
		return;

	play::cel_cell cell = views_dicing_cell ( made, shown, view.picked );
	cels_box box = views_cels_fit ( { x, y, width, height }, static_cast < float > ( cell.width ), static_cast < float > ( cell.height ) );
	stock::vector4 border = views_dicing_edges ( made, shown );
	stock::vector2 pivot = views_dicing_pivot ( made, shown );
	const play::cel_frame* marks = view.picked < shown.sheet->frames.count ( ) ? &shown.sheet->frames [ view.picked ] : nullptr;
	viewer_box squares;

	if ( !( box.width > 0.0f ) || !( box.height > 0.0f ) )
		return;

	squares.x = box.x;
	squares.y = box.y;
	squares.width = box.width;
	squares.height = box.height;
	graphics::canvas_clip_push ( paint, x, y, width, height );
	views_viewer_squares ( made, paint, squares, room );
	views_cels_picture ( paint, shown, view.picked, box );

	for ( int32_t i = 0; marks && i < marks->shape.count ( ); i++ ) {

		stock::vector2 from = marks->shape [ i ];
		stock::vector2 to = marks->shape [ ( i + 1 ) % marks->shape.count ( ) ];

		graphics::canvas_line ( paint, box.x + from.x * box.width, box.y + ( 1.0f - from.y ) * box.height, box.x + to.x * box.width, box.y + ( 1.0f - to.y ) * box.height, 1.0f, mark );

	}

	float left = stock::round ( box.x + border.x / static_cast < float > ( cell.width ) * box.width );
	float right = stock::round ( box.x + box.width - border.z / static_cast < float > ( cell.width ) * box.width );
	float bottom = stock::round ( box.y + box.height - border.y / static_cast < float > ( cell.height ) * box.height );
	float top = stock::round ( box.y + border.w / static_cast < float > ( cell.height ) * box.height );

	float corner_x = stock::round ( box.x );
	float corner_y = stock::round ( box.y );
	float across = stock::round ( box.x + box.width ) - corner_x;
	float down = stock::round ( box.y + box.height ) - corner_y;

	graphics::canvas_rectangle ( paint, left, corner_y, 1.0f, down, mark );
	graphics::canvas_rectangle ( paint, right - 1.0f, corner_y, 1.0f, down, mark );
	graphics::canvas_rectangle ( paint, corner_x, bottom - 1.0f, across, 1.0f, mark );
	graphics::canvas_rectangle ( paint, corner_x, top, across, 1.0f, mark );

	float stands_x = box.x + pivot.x * box.width;
	float stands_y = box.y + ( 1.0f - pivot.y ) * box.height;

	graphics::canvas_line ( paint, stands_x - CELS_VIEW_GRIP - 1.0f, stands_y, stands_x + CELS_VIEW_GRIP + 1.0f, stands_y, 3.0f, under );
	graphics::canvas_line ( paint, stands_x, stands_y - CELS_VIEW_GRIP - 1.0f, stands_x, stands_y + CELS_VIEW_GRIP + 1.0f, 3.0f, under );
	graphics::canvas_line ( paint, stands_x - CELS_VIEW_GRIP, stands_y, stands_x + CELS_VIEW_GRIP, stands_y, 1.0f, text );
	graphics::canvas_line ( paint, stands_x, stands_y - CELS_VIEW_GRIP, stands_x, stands_y + CELS_VIEW_GRIP, 1.0f, text );
	graphics::canvas_clip_pop ( paint );

}