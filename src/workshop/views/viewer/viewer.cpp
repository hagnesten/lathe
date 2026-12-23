#include "workshop/views/viewer/viewer.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/space/space.h"
#include "fonts/text/layout/layout.h"
#include "graphics/pictures/pictures.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_viewer ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "viewer", gui::tone::PANEL, made.look.space, made.look.space );

	gui::grow ( ui, box, 1.0f );
	looking_look ( made.looking, made.at ? made.at->game : nullptr );
	looking_look_beside ( made.looking.beside, made.at ? made.at->game : nullptr );
	made.looking.seen = true;
	views_viewer_bar ( made );

	if ( views_viewer_compared ( made.looking ) )
		views_viewer_compare ( made );

	if ( !made.looking.problem.empty ( ) ) {

		gui::paragraph ( ui, shell_sentence ( made.looking.problem ).get ( ), gui::tone::DANGER );
		gui::end ( ui );

		return;

	}

	int32_t picture = gui::viewport ( ui, "viewer picture", views_viewer_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ picture ].id );

	gui::grow ( ui, picture, 1.0f );

	if ( views_viewer_compared ( made.looking ) )
		views_viewer_names ( made );

	if ( made.looking.film )
		views_viewer_transport ( made );

	gui::end ( ui );

	if ( !before )
		return;

	const float room [ 4 ] = { before->x, before->y, before->width, before->height };

	made.viewer_drop.seen = !made.looking.letters;
	made.viewer_drop.x = room [ 0 ];
	made.viewer_drop.y = room [ 1 ];
	made.viewer_drop.width = room [ 2 ];
	made.viewer_drop.height = room [ 3 ];

	if ( !made.looking.path.empty ( ) )
		views_viewer_pointer ( made, room );

}

void workshop::views_viewer_bar ( shell& made ) {

	gui::context& ui = made.ui;
	looking_sheet& sheet = made.looking;
	int32_t bar = gui::row ( ui, "viewer bar", made.look.space );

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::size ( ui, bar, 0.0f, made.look.control_height );

	if ( sheet.path.empty ( ) ) {

		gui::label ( ui, "Double-click a picture, a film or a font in the Content view", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	if ( sheet.letters ) {

		stock::text typed;
		int32_t field = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "viewer sample", sheet.sample.get ( ), typed ) ) )
			sheet.sample = typed.empty ( ) ? stock::text ( LOOKING_SAMPLE ) : typed;

		gui::size ( ui, field, VIEWER_SAMPLE, made.look.control_height );
		gui::tip ( ui, field, "The text to show; empty for the usual line" );

	} else {

		const char* channels [ LOOKING_CHANNELS ] = { "Color", "R", "G", "B" };
		const char* tips [ LOOKING_CHANNELS ] = { "All colors together", "Red alone", "Green alone", "Blue alone" };

		if ( views_space_mode_button ( made, "Fit", sheet.zoom == 0.0f ) ) {

			sheet.zoom = 0.0f;
			sheet.moved [ 0 ] = 0.0f;
			sheet.moved [ 1 ] = 0.0f;

		}

		gui::tip ( ui, ui.nodes.count ( ) - 1, "Show all of it; the wheel zooms and dragging moves it" );

		if ( views_space_mode_button ( made, "1:1", sheet.zoom == 1.0f ) ) {

			sheet.zoom = 1.0f;
			sheet.moved [ 0 ] = 0.0f;
			sheet.moved [ 1 ] = 0.0f;

		}

		gui::tip ( ui, ui.nodes.count ( ) - 1, "One pixel of the picture on one of the screen" );

		for ( int32_t i = 0; i < LOOKING_CHANNELS; i++ ) {

			if ( views_space_mode_button ( made, channels [ i ], sheet.channel == i ) )
				sheet.channel = i;

			gui::tip ( ui, ui.nodes.count ( ) - 1, tips [ i ] );

		}

		if ( !views_viewer_compared ( sheet ) ) {

			if ( views_space_tool_button ( made, "Compare", "content_compare", gui::glyph::LAYERS, false ) )
				shell_act ( made, action_line ( "content_compare" ).text ( "path", made.content.picked ) );

			gui::tip ( ui, ui.nodes.count ( ) - 1, "Compare with the picture or film picked in the Content view; dragging it here does the same" );

		}

	}

	stock::text facts = views_viewer_compared ( sheet ) ? stock::text ( ) : looking_facts ( sheet );
	int32_t said = gui::label ( ui, facts.get ( ), gui::tone::TEXT_DIM );

	views_mixer_fill ( ui, said );
	ui.nodes [ said ].cut_end = true;
	gui::end ( ui );

}

void workshop::views_viewer_compare ( shell& made ) {

	gui::context& ui = made.ui;
	looking_sheet& sheet = made.looking;

	int32_t row = gui::row ( ui, "viewer compare", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	if ( views_space_mode_button ( made, "Beside", !sheet.slider ) )
		shell_act ( made, action_line ( "content_compare" ).text ( "by", "side" ) );

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Show the two next to each other" );

	if ( views_space_mode_button ( made, "Slider", sheet.slider ) )
		shell_act ( made, action_line ( "content_compare" ).text ( "by", "slider" ) );

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Show the second in the place of the first, right of a line you drag" );

	if ( views_space_mode_button ( made, "Stop comparing", false ) )
		shell_act ( made, action_line ( "content_compare" ).truth ( "stop", true ) );

	gui::end ( ui );

}

void workshop::views_viewer_names ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "viewer names", made.look.space );
	int32_t first = gui::label ( ui, looking_facts ( made.looking ).get ( ), gui::tone::TEXT_DIM );

	views_mixer_fill ( ui, first );
	ui.nodes [ first ].cut_middle = true;

	int32_t second = gui::label ( ui, looking_facts_beside ( made.looking.beside ).get ( ), made.looking.beside.problem.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::DANGER );

	views_mixer_fill ( ui, second );
	ui.nodes [ second ].cut_middle = true;
	gui::align ( ui, row, gui::node_align::CENTER );
	gui::end ( ui );

}

bool workshop::views_viewer_compared ( const looking_sheet& sheet ) {

	return !sheet.path.empty ( ) && !sheet.letters && !sheet.beside.path.empty ( );

}

void workshop::views_viewer_rooms ( const looking_sheet& sheet, const float* room, float* first, float* second ) {

	float half = stock::floor ( ( room [ 2 ] - VIEWER_GAP ) * 0.5f );
	bool halved = views_viewer_compared ( sheet ) && !sheet.slider;

	for ( int32_t i = 0; i < 4; i++ )
		first [ i ] = second [ i ] = room [ i ];

	if ( !halved )
		return;

	first [ 2 ] = half;
	second [ 0 ] = room [ 0 ] + room [ 2 ] - half;
	second [ 2 ] = half;

}

workshop::viewer_box workshop::views_viewer_box ( const looking_sheet& sheet, float x, float y, float width, float height ) {

	viewer_box made;
	float wide = static_cast < float > ( stock::max ( sheet.width, 1 ) );
	float high = static_cast < float > ( stock::max ( sheet.height, 1 ) );
	float taller = views_viewer_compared ( sheet ) && sheet.beside.width > 0 ? stock::max ( high, static_cast < float > ( sheet.beside.height ) * wide / static_cast < float > ( sheet.beside.width ) ) : high;
	float fit = stock::min ( width / wide, height / taller );

	made.zoom = sheet.zoom > 0.0f ? sheet.zoom : fit >= 1.0f ? stock::min ( stock::floor ( fit ), 8.0f ) : fit;
	made.width = wide * made.zoom;
	made.height = high * made.zoom;
	made.x = stock::round ( x + ( width - made.width ) * 0.5f + sheet.moved [ 0 ] );
	made.y = stock::round ( y + ( height - made.height ) * 0.5f + sheet.moved [ 1 ] );

	return made;

}

workshop::viewer_box workshop::views_viewer_box_beside ( const looking_sheet& sheet, const float* room ) {

	viewer_box first = views_viewer_box ( sheet, room [ 0 ], room [ 1 ], room [ 2 ], room [ 3 ] );
	viewer_box made = first;

	made.zoom = first.width / static_cast < float > ( stock::max ( sheet.beside.width, 1 ) );
	made.height = static_cast < float > ( stock::max ( sheet.beside.height, 1 ) ) * made.zoom;
	made.y = stock::round ( first.y + ( first.height - made.height ) * 0.5f );

	return made;

}

void workshop::views_viewer_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	looking_sheet& sheet = made.looking;
	const float room [ 4 ] = { x, y, width, height };
	float first [ 4 ];
	float second [ 4 ];

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( sheet.path.empty ( ) || width <= 0.0f || height <= 0.0f )
		return;

	bool compared = views_viewer_compared ( sheet );
	float line = stock::round ( x + width * sheet.split );

	views_viewer_rooms ( sheet, room, first, second );

	if ( sheet.film )
		views_viewer_roll ( made, paint );

	graphics::canvas_clip_push ( paint, first [ 0 ], y, compared && sheet.slider ? line - x : first [ 2 ], height );

	if ( sheet.letters )
		views_viewer_letters ( made, paint, room );
	else if ( sheet.film ? views_viewer_rolled ( made, LOOKING_SCREEN ) : views_viewer_measured ( paint, sheet.path, sheet.width, sheet.height, sheet.problem ) )
		views_viewer_shown ( made, paint, views_viewer_box ( sheet, first [ 0 ], y, first [ 2 ], height ), first, sheet.film ? stock::text ( LOOKING_SCREEN ) : sheet.path );

	graphics::canvas_clip_pop ( paint );

	if ( !compared )
		return;

	looking_beside& beside = sheet.beside;

	graphics::canvas_clip_push ( paint, sheet.slider ? line : second [ 0 ], y, sheet.slider ? x + width - line : second [ 2 ], height );

	if ( beside.problem.empty ( ) && ( beside.film ? views_viewer_rolled ( made, LOOKING_SCREEN_BESIDE ) : views_viewer_measured ( paint, beside.path, beside.width, beside.height, beside.problem ) ) )
		views_viewer_shown ( made, paint, views_viewer_box_beside ( sheet, second ), second, beside.film ? stock::text ( LOOKING_SCREEN_BESIDE ) : beside.path );

	graphics::canvas_clip_pop ( paint );

	if ( sheet.slider )
		graphics::canvas_rectangle ( paint, line - VIEWER_LINE * 0.5f, y, VIEWER_LINE, height, gui::style_color ( made.look, gui::tone::ACCENT ) );
	else
		graphics::canvas_rectangle ( paint, first [ 0 ] + first [ 2 ], y, second [ 0 ] - first [ 0 ] - first [ 2 ], height, gui::style_color ( made.look, gui::tone::PANEL ) );

}

void workshop::views_viewer_squares ( const shell& made, graphics::canvas& paint, const viewer_box& box, const float* room ) {

	const float* light = gui::style_color ( made.look, gui::tone::CONTROL );
	float left = stock::max ( box.x, room [ 0 ] );
	float top = stock::max ( box.y, room [ 1 ] );
	float right = stock::min ( box.x + box.width, room [ 0 ] + room [ 2 ] );
	float bottom = stock::min ( box.y + box.height, room [ 1 ] + room [ 3 ] );

	if ( right <= left || bottom <= top )
		return;

	graphics::canvas_rectangle ( paint, left, top, right - left, bottom - top, gui::style_color ( made.look, gui::tone::PANEL ) );

	for ( int32_t r = static_cast < int32_t > ( ( top - box.y ) / VIEWER_SQUARE ); box.y + static_cast < float > ( r ) * VIEWER_SQUARE < bottom; r++ ) {

		int32_t first = static_cast < int32_t > ( ( left - box.x ) / VIEWER_SQUARE );

		for ( int32_t c = first + ( ( first + r ) & 1 ); box.x + static_cast < float > ( c ) * VIEWER_SQUARE < right; c += 2 ) {

			float from_x = stock::max ( box.x + static_cast < float > ( c ) * VIEWER_SQUARE, left );
			float from_y = stock::max ( box.y + static_cast < float > ( r ) * VIEWER_SQUARE, top );
			float to_x = stock::min ( box.x + static_cast < float > ( c + 1 ) * VIEWER_SQUARE, right );
			float to_y = stock::min ( box.y + static_cast < float > ( r + 1 ) * VIEWER_SQUARE, bottom );

			if ( to_x > from_x && to_y > from_y )
				graphics::canvas_rectangle ( paint, from_x, from_y, to_x - from_x, to_y - from_y, light );

		}

	}

}

bool workshop::views_viewer_measured ( graphics::canvas& paint, const stock::text& path, int32_t& width, int32_t& height, stock::text& problem ) {

	int32_t at = graphics::pictures_named ( paint.pictures, paint.on, path, paint.content_root );

	if ( at < 0 )
		return false;

	if ( paint.pictures.slots [ at ].failed ) {

		problem = paint.pictures.slots [ at ].problem;

		return false;

	}

	const graphics::picture_slot& slot = paint.pictures.slots [ at ];

	width = slot.inked ? slot.plain_width : slot.width;
	height = slot.inked ? slot.plain_height : slot.height;

	return true;

}

void workshop::views_viewer_shown ( const shell& made, graphics::canvas& paint, const viewer_box& box, const float* room, const stock::text& name ) {

	const float tints [ LOOKING_CHANNELS ] [ 4 ] = { { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f } };
	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float center [ 2 ] = { box.x + box.width * 0.5f, box.y + box.height * 0.5f };
	const float size [ 2 ] = { box.width, box.height };

	views_viewer_squares ( made, paint, box, room );
	graphics::canvas_game_picture ( paint, name, center, size, 0.0f, whole, tints [ stock::clamp ( made.looking.channel, 0, LOOKING_CHANNELS - 1 ) ], false, false, box.zoom >= 1.0f );

}

void workshop::views_viewer_roll ( shell& made, graphics::canvas& paint ) {

	looking_sheet& sheet = made.looking;
	looking_cinema& cinema = made.cinema;

	if ( cinema.full.empty ( ) || sheet.width <= 0 )
		return;

	play::screening_show_begin ( cinema.films, paint );
	play::screening_show_one ( cinema.films, sheet.path, stock::text ( LOOKING_SCREEN ), sheet.reel, paint );

	if ( views_viewer_compared ( sheet ) && sheet.beside.film && sheet.beside.width > 0 )
		play::screening_show_one ( cinema.films, sheet.beside.path, stock::text ( LOOKING_SCREEN_BESIDE ), sheet.reel, paint );

	play::screening_show_end ( cinema.films, paint );

}

bool workshop::views_viewer_rolled ( const shell& made, const char* name ) {

	for ( const play::screening_screen& one : made.cinema.films.screens )
		if ( one.name == name )
			return one.sent;

	return false;

}

void workshop::views_viewer_transport ( shell& made ) {

	gui::context& ui = made.ui;
	looking_sheet& sheet = made.looking;
	int32_t row = gui::row ( ui, "viewer film", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	if ( views_space_tool_button ( made, sheet.reel.playing ? "Pause" : "Play", "content_watch", sheet.reel.playing ? gui::glyph::PAUSE : gui::glyph::PLAY, false ) )
		shell_act ( made, action_line ( "content_watch" ).truth ( "playing", !sheet.reel.playing ).take ( ).get ( ) );

	if ( views_space_mode_button ( made, "Loop", sheet.reel.loop ) )
		shell_act ( made, action_line ( "content_watch" ).truth ( "loop", !sheet.reel.loop ).take ( ).get ( ) );

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Start again at the end" );

	int32_t track = gui::viewport ( ui, "viewer time", views_viewer_transport_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ track ].id );

	gui::grow ( ui, track, 1.0f );
	gui::size ( ui, track, 0.0f, made.look.control_height );

	stock::text said = stock::writer ( ).fixed ( sheet.reel.time, 2 ).add ( " / " ).fixed ( sheet.reel.length, 2 ).add ( " s" ).take ( );
	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, words, VIEWER_TIME, 0.0f );

	if ( !sheet.unheard.empty ( ) )
		gui::tip ( ui, gui::label ( ui, "No sound", gui::tone::TEXT_DIM ), stock::writer ( ).add ( "The film plays, but " ).add ( sheet.unheard ).take ( ).get ( ) );

	gui::end ( ui );

	if ( !ui.pointer.down )
		sheet.dragged = false;

	if ( !before || before->width <= VIEWER_KNOB )
		return;

	if ( ui.pointer.down && !ui.was_down && gui::input_hits ( ui.pointer, before->x, before->y, before->width, before->height ) && !gui::nodes_over_block ( ui ) )
		sheet.dragged = true;

	if ( !sheet.dragged )
		return;

	double along = static_cast < double > ( ui.pointer.x - before->x - VIEWER_KNOB * 0.5f ) / static_cast < double > ( before->width - VIEWER_KNOB );

	sheet.reel.time = stock::clamp ( along, 0.0, 1.0 ) * sheet.reel.length;
	sheet.reel.ended = false;

}

void workshop::views_viewer_transport_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const shell& made = *static_cast < const shell* > ( given );
	const lathe::film& reel = made.looking.reel;
	float along = reel.length > 0.0 ? static_cast < float > ( stock::clamp ( reel.time / reel.length, 0.0, 1.0 ) ) : 0.0f;
	float left = x + VIEWER_KNOB * 0.5f;
	float room = stock::max ( width - VIEWER_KNOB, 0.0f );
	float top = stock::round ( y + ( height - VIEWER_TRACK ) * 0.5f );

	graphics::canvas_rounded ( paint, left, top, room, VIEWER_TRACK, VIEWER_TRACK * 0.5f, gui::style_color ( made.look, gui::tone::CONTROL ) );
	graphics::canvas_rounded ( paint, left, top, room * along, VIEWER_TRACK, VIEWER_TRACK * 0.5f, gui::style_color ( made.look, gui::tone::ACCENT ) );
	graphics::canvas_circle ( paint, left + room * along, y + height * 0.5f, VIEWER_KNOB * 0.5f, gui::style_color ( made.look, gui::tone::TEXT ) );

}

void workshop::views_viewer_letters ( shell& made, graphics::canvas& paint, const float* room ) {

	const float sizes [ VIEWER_SIZES ] = { 12.0f, 16.0f, 20.0f, 28.0f, 40.0f, 56.0f, 80.0f, 112.0f };
	looking_sheet& sheet = made.looking;
	const float* bright = gui::style_color ( made.look, gui::tone::TEXT );
	const float* soft = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float edge = made.look.space * 2.0f;
	float y = room [ 1 ] + edge + sheet.moved [ 1 ];
	float tall = edge;

	for ( float size : sizes ) {

		fonts::text_layout line;
		fonts::text_layout mark;
		stock::text words = stock::writer ( ).fixed ( static_cast < double > ( size ), 0 ).take ( );

		fonts::layout_text ( sheet.font.face, sheet.sample.get ( ), sheet.sample.size ( ), fonts::text_style { .size = size, .wrap = stock::max ( room [ 2 ] - edge * 2.0f - VIEWER_MARK, size ) }, line );
		fonts::layout_text ( *made.font, words.get ( ), words.size ( ), fonts::text_style { .size = made.look.text }, mark );

		if ( y + line.height > room [ 1 ] && y < room [ 1 ] + room [ 3 ] ) {

			graphics::canvas_text ( paint, *made.font, made.ui.face, made.look.text, mark, room [ 0 ] + edge, stock::round ( y + line.ascent - mark.ascent ), soft );
			graphics::canvas_text ( paint, sheet.font.face, sheet.font.id, size, line, room [ 0 ] + edge + VIEWER_MARK, stock::round ( y ), bright );

		}

		y += stock::ceil ( line.height ) + edge;
		tall += stock::ceil ( line.height ) + edge;

	}

	sheet.moved [ 1 ] = stock::clamp ( sheet.moved [ 1 ], stock::min ( room [ 3 ] - tall, 0.0f ), 0.0f );

}

void workshop::views_viewer_pointer ( shell& made, const float* room ) {

	gui::context& ui = made.ui;
	looking_sheet& sheet = made.looking;
	bool over = gui::input_hits ( ui.pointer, room [ 0 ], room [ 1 ], room [ 2 ], room [ 3 ] ) && !gui::nodes_over_block ( ui );
	bool slides = views_viewer_compared ( sheet ) && sheet.slider;
	bool near = slides && over && stock::abs ( ui.pointer.x - room [ 0 ] - room [ 2 ] * sheet.split ) <= VIEWER_REACH;
	float first [ 4 ];
	float second [ 4 ];

	views_viewer_rooms ( sheet, room, first, second );

	const float* under = ui.pointer.x >= second [ 0 ] ? second : first;

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		ui.wheel_used = true;

		if ( sheet.letters ) {

			sheet.moved [ 1 ] += ui.pointer.wheel * VIEWER_SCROLL;

			return;

		}

		viewer_box box = views_viewer_box ( sheet, under [ 0 ], under [ 1 ], under [ 2 ], under [ 3 ] );
		float zoom = stock::clamp ( box.zoom * stock::pow ( VIEWER_ZOOM, ui.pointer.wheel ), LOOKING_ZOOM_LEAST, LOOKING_ZOOM_MOST );
		float grown = zoom / box.zoom;

		sheet.moved [ 0 ] = ( ui.pointer.x - under [ 0 ] - under [ 2 ] * 0.5f ) * ( 1.0f - grown ) + sheet.moved [ 0 ] * grown;
		sheet.moved [ 1 ] = ( ui.pointer.y - under [ 1 ] - under [ 3 ] * 0.5f ) * ( 1.0f - grown ) + sheet.moved [ 1 ] * grown;
		sheet.zoom = zoom;

	}

	if ( !ui.pointer.down ) {

		sheet.grabbed = false;
		sheet.split_held = false;

	}

	bool pressed = over && ui.pointer.down && !ui.was_down && !sheet.letters;

	if ( near || sheet.split_held )
		made.cursor = SHELL_CURSOR_ACROSS;

	if ( pressed && near )
		sheet.split_held = true;
	else if ( pressed )
		sheet.grabbed = true;
	else if ( sheet.grabbed ) {

		sheet.moved [ 0 ] += ui.pointer.x - sheet.grab [ 0 ];
		sheet.moved [ 1 ] += ui.pointer.y - sheet.grab [ 1 ];

	}

	if ( sheet.split_held && room [ 2 ] > 0.0f )
		sheet.split = stock::clamp ( ( ui.pointer.x - room [ 0 ] ) / room [ 2 ], 0.0f, 1.0f );

	sheet.grab [ 0 ] = ui.pointer.x;
	sheet.grab [ 1 ] = ui.pointer.y;

}