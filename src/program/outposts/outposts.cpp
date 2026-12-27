#include "program/outposts/outposts.h"
#include "graphics/showing/showing.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/emblem/emblem.h"

workshop::dock_box program::outposts_fit ( const workshop::dock_box& wanted, const stock::list < os::monitor >& monitors ) {

	workshop::dock_box made = wanted;
	int32_t nearest = os::monitors_nearest ( monitors, static_cast < int32_t > ( wanted.x ), static_cast < int32_t > ( wanted.y ), static_cast < int32_t > ( wanted.width ), static_cast < int32_t > ( wanted.height ) );

	if ( nearest < 0 || nearest >= monitors.count ( ) )
		return made;

	const os::monitor& on = monitors [ nearest ];
	float left = static_cast < float > ( on.work_x );
	float top = static_cast < float > ( on.work_y );

	made.width = stock::min ( stock::max ( made.width, DOCK_WINDOW_LEAST ), static_cast < float > ( on.work_width ) );
	made.height = stock::min ( stock::max ( made.height, DOCK_WINDOW_LEAST ), static_cast < float > ( on.work_height ) );
	made.x = stock::clamp ( made.x, left, left + static_cast < float > ( on.work_width ) - made.width );
	made.y = stock::clamp ( made.y, top, top + static_cast < float > ( on.work_height ) - made.height );

	return made;

}

stock::text program::outposts_title ( const workshop::dock_layout& layout, int32_t window ) {

	for ( int32_t at = 0; at < layout.parts.count ( ); at++ ) {

		if ( !layout.parts [ at ].used || layout.parts [ at ].split || workshop::dock_window_of ( layout, at ) != window )
			continue;

		int32_t view = workshop::dock_shown ( layout, at );

		if ( view != DOCK_NONE )
			return stock::writer ( ).add ( workshop::dock_view_title ( view ) ).add ( " - Lathe" ).take ( );

	}

	return stock::text ( "Lathe" );

}

int32_t program::outposts_window ( const workshop::dock_layout& layout, uint32_t key ) {

	for ( int32_t i = 0; i < layout.windows.count ( ); i++ )
		if ( layout.windows [ i ].key == key )
			return i;

	return DOCK_NONE;

}

program::outpost* program::outposts_of ( const outposts& kept, const os::window* shown ) {

	for ( outpost* one : kept.open )
		if ( one->shown == shown )
			return one;

	return nullptr;

}

os::window* program::outposts_focused ( const outposts& kept, os::window* main ) {

	for ( outpost* one : kept.open )
		if ( one->shown->focused )
			return one->shown;

	return main;

}

os::window* program::outposts_showing ( const outposts& kept, const workshop::shell& made, int32_t view, os::window* main ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( !workshop::dock_where ( made.layout, view, group, index ) )
		return main;

	int32_t window = workshop::dock_window_of ( made.layout, group );

	return window == DOCK_NONE ? main : outposts_keyed ( kept, made.layout.windows [ window ].key, main );

}

os::window* program::outposts_keyed ( const outposts& kept, uint32_t key, os::window* main ) {

	for ( outpost* one : kept.open )
		if ( one->key == key )
			return one->shown;

	return main;

}

bool program::outposts_open ( outposts& kept, workshop::shell& made, gpu::device on, int32_t window, bool quiet ) {

	stock::list < os::monitor > monitors;

	os::monitors_list ( monitors );

	workshop::dock_box place = outposts_fit ( made.layout.windows [ window ].place, monitors );
	outpost* fresh = stock::create < outpost > ( stock::memory_tag::EDITOR );
	os::window_options shape;
	gpu::surface_desc wanted;

	fresh->key = made.layout.windows [ window ].key;
	fresh->title = outposts_title ( made.layout, window );
	shape.title = fresh->title.get ( );
	shape.x = static_cast < int32_t > ( place.x );
	shape.y = static_cast < int32_t > ( place.y );
	shape.width = static_cast < int32_t > ( place.width );
	shape.height = static_cast < int32_t > ( place.height );
	shape.activate = !quiet;
	shape.focusable = !quiet;
	shape.behind = quiet;
	fresh->shown = os::window_open ( shape );

	if ( fresh->shown ) {

		stock::list < uint32_t > big;
		stock::list < uint32_t > small;
		os::window_native native = os::window_native_handle ( fresh->shown );

		workshop::emblem_pixels ( OUTPOSTS_ICON_BIG, big );
		workshop::emblem_pixels ( OUTPOSTS_ICON_SMALL, small );
		os::window_set_icon ( fresh->shown, big.data ( ), OUTPOSTS_ICON_BIG, small.data ( ), OUTPOSTS_ICON_SMALL );
		wanted.module = native.module;
		wanted.window = native.handle;
		wanted.mode = gpu::present_mode::MAILBOX;
		wanted.name = "editor window";
		fresh->screen = gpu::surface_make ( on, wanted );

	}

	if ( !fresh->screen.value || !graphics::canvas_start ( fresh->paint, on, gpu::surface_format ( on, fresh->screen ) ) ) {

		outposts_close ( fresh, on );

		return false;

	}

	fresh->paint.pictures.background = !quiet;
	kept.open.push ( fresh );
	outposts_place ( *fresh, made );

	return true;

}

void program::outposts_close ( outpost* closing, gpu::device on ) {

	gpu::wait_idle ( on );

	if ( closing->paint.on.value )
		graphics::canvas_stop ( closing->paint );

	if ( closing->screen.value )
		gpu::surface_destroy ( on, closing->screen );

	if ( closing->shown )
		os::window_close ( closing->shown );

	stock::destroy ( closing );

}

void program::outposts_follow ( outposts& kept, workshop::shell& made, gpu::device on, bool quiet ) {

	for ( int32_t i = kept.open.count ( ) - 1; i >= 0; i-- ) {

		if ( !made.hub && outposts_window ( made.layout, kept.open [ i ]->key ) != DOCK_NONE )
			continue;

		kept.over = nullptr;
		outposts_close ( kept.open [ i ], on );
		kept.open.remove ( i );

	}

	for ( int32_t i = made.hub ? -1 : made.layout.windows.count ( ) - 1; i >= 0; i-- ) {

		outpost* found = nullptr;

		for ( outpost* one : kept.open )
			found = one->key == made.layout.windows [ i ].key ? one : found;

		if ( !found && !outposts_open ( kept, made, on, i, quiet ) ) {

			stock::text why;

			workshop::dock_attach ( made.layout, i, why );
			workshop::shell_say ( made, "a window of its own could not be opened, so the view stays in the main window" );
			made.status_wrong = true;

			continue;

		}

		if ( !found )
			continue;

		const workshop::dock_box& place = made.layout.windows [ i ].place;
		stock::text title = outposts_title ( made.layout, i );

		if ( place.x != found->asked.x || place.y != found->asked.y )
			os::window_move ( found->shown, static_cast < int32_t > ( place.x ), static_cast < int32_t > ( place.y ) );

		if ( place.width != found->asked.width || place.height != found->asked.height )
			os::window_resize ( found->shown, static_cast < int32_t > ( place.width ), static_cast < int32_t > ( place.height ) );

		found->asked = place;

		if ( !( title == found->title ) ) {

			found->title = title;
			os::window_set_title ( found->shown, title.get ( ) );

		}

		if ( !found->looked || found->dark != made.dark ) {

			found->looked = true;
			found->dark = made.dark;
			os::window_frame_look ( found->shown, made.dark, gui::style_color ( made.look, gui::tone::BORDER ) );

		}

		if ( found->cursor != made.cursor ) {

			found->cursor = made.cursor;
			os::window_set_cursor ( found->shown, outposts_cursor ( made.cursor ) );

		}

	}

}

os::cursor_shape program::outposts_cursor ( int32_t cursor ) {

	const os::cursor_shape shapes [ ] = { os::cursor_shape::ARROW, os::cursor_shape::RESIZE_HORIZONTAL, os::cursor_shape::RESIZE_VERTICAL, os::cursor_shape::TEXT, os::cursor_shape::RESIZE_ALL, os::cursor_shape::HAND, os::cursor_shape::RESIZE_DIAGONAL_DOWN, os::cursor_shape::RESIZE_DIAGONAL_UP, os::cursor_shape::CROSSHAIR };

	return shapes [ cursor ];

}

void program::outposts_place ( outpost& one, workshop::shell& made ) {

	int32_t window = outposts_window ( made.layout, one.key );

	if ( window == DOCK_NONE || one.shown->minimized || one.shown->width <= 0 || one.shown->height <= 0 )
		return;

	workshop::dock_box place;

	place.x = static_cast < float > ( one.shown->x );
	place.y = static_cast < float > ( one.shown->y );
	place.width = static_cast < float > ( one.shown->width );
	place.height = static_cast < float > ( one.shown->height );
	workshop::dock_place_window ( made.layout, window, place );
	one.asked = made.layout.windows [ window ].place;

}

bool program::outposts_event ( outposts& kept, workshop::shell& made, const os::window* main, bool held, os::event& got ) {

	outpost* from = outposts_of ( kept, got.from );
	bool mouse = got.kind == os::event_kind::MOUSE_MOVED || got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP;

	if ( got.kind == os::event_kind::MOUSE_LEFT )
		return kept.over && got.from != kept.over;

	if ( mouse ) {

		kept.over = got.from;
		outposts_point ( kept, made, main, held, got );

		return false;

	}

	if ( !from )
		return false;

	if ( got.kind == os::event_kind::CLOSE_REQUESTED ) {

		stock::text why;

		if ( !workshop::dock_attach ( made.layout, outposts_window ( made.layout, from->key ), why ) )
			workshop::shell_say ( made, why.get ( ) );

		return true;

	}

	if ( got.kind == os::event_kind::MOVED || got.kind == os::event_kind::RESIZED ) {

		outposts_place ( *from, made );

		return true;

	}

	return got.kind == os::event_kind::DPI_CHANGED || got.kind == os::event_kind::MONITOR_CHANGED || got.kind == os::event_kind::MONITORS_CHANGED;

}

void program::outposts_point ( const outposts& kept, const workshop::shell& made, const os::window* main, bool held, os::event& got ) {

	const os::window* on = got.from ? got.from : main;

	if ( !on )
		return;

	int32_t x = got.x + on->x;
	int32_t y = got.y + on->y;
	const os::window* under = on;

	if ( held && ( got.x < 0 || got.y < 0 || got.x >= on->width || got.y >= on->height ) ) {

		if ( main && on != main && x >= main->x && y >= main->y && x < main->x + main->width && y < main->y + main->height )
			under = main;

		for ( const outpost* one : kept.open )
			if ( one->shown != on && !one->shown->minimized && x >= one->shown->x && y >= one->shown->y && x < one->shown->x + one->shown->width && y < one->shown->y + one->shown->height )
				under = one->shown;

	}

	const outpost* at = outposts_of ( kept, under );

	got.x = x - under->x;
	got.y = y - under->y;

	if ( at )
		got.x += static_cast < int32_t > ( stock::round ( SHELL_WINDOW_APART * static_cast < float > ( at->key ) * workshop::shell_scale ( made ) ) );

}

graphics::canvas_mark program::outposts_mark ( const outposts& kept, const graphics::canvas& paint ) {

	graphics::canvas_mark made = graphics::noticing_canvas ( paint );

	for ( const outpost* one : kept.open ) {

		graphics::canvas_mark own = graphics::noticing_canvas ( one->paint );

		made.flat = stock::hash_fold ( made.flat + 1, own.flat + 1 );
		made.scenes = stock::hash_fold ( made.scenes + 1, own.scenes + 1 );

	}

	return made;

}

void program::outposts_draw ( outposts& kept, workshop::shell& made, gpu::device on, gpu::commands list ) {

	const float* clear = gui::style_color ( made.look, gui::tone::BACKGROUND );

	for ( outpost* one : kept.open ) {

		const workshop::shell_window* area = nullptr;

		for ( const workshop::shell_window& found : made.windows )
			area = found.key == one->key ? &found : area;

		if ( !area || one->shown->minimized )
			continue;

		gpu::texture image = gpu::surface_acquire ( on, one->screen );

		if ( image.value == 0 )
			continue;

		int32_t width = gpu::surface_width ( on, one->screen );
		int32_t height = gpu::surface_height ( on, one->screen );

		graphics::canvas_begin ( one->paint, width, height );
		outposts_paint ( made, *area, one->paint );
		graphics::canvas_upload ( one->paint, list );
		graphics::showing_draw ( one->paint, list, image, clear, "editor window" );

	}

}

void program::outposts_paint ( workshop::shell& made, const workshop::shell_window& area, graphics::canvas& paint ) {

	float factor = workshop::shell_scale ( made );
	const float moved [ 6 ] = { factor, 0.0f, 0.0f, factor, -area.x * factor, 0.0f };
	gui::block inside;

	if ( made.at && made.at->game && !made.at->game->file.empty ( ) && paint.content_root.empty ( ) )
		paint.content_root = workshop::browsing_root ( *made.at->game );

	inside.x = area.x;
	inside.width = area.width;
	inside.height = area.height;
	graphics::canvas_transform_push ( paint, moved );
	gui::paint_area ( made.ui, inside, paint );
	graphics::canvas_transform_pop ( paint );

}

int32_t program::outposts_reload ( outposts& kept, const stock::text& path ) {

	int32_t done = 0;

	for ( outpost* one : kept.open )
		done += stock::max ( graphics::canvas_reload ( one->paint, path ), 0 );

	return done;

}

void program::outposts_stop ( outposts& kept, gpu::device on ) {

	for ( outpost* one : kept.open )
		outposts_close ( one, on );

	kept.open.clear ( );
	kept.over = nullptr;

}