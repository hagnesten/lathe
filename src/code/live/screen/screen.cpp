#include "code/live/screen/screen.h"
#include "fonts/text/layout/layout.h"
#include "gui/game/prompting/prompting.h"
#include "stock/math/scalar/scalar.h"

void code::screen_output ( live_screen& screen, module_output& out ) {

	out.given = &screen;
	out.shape = screen_shape;
	out.line = screen_line;
	out.text = screen_text;
	out.push = screen_push;
	out.pop = screen_pop;
	out.clip = screen_clip;
	out.unclip = screen_unclip;
	out.scene = screen_scene;
	out.picture = screen_picture;
	out.sheaf = screen_sheaf;
	out.stencil_open = screen_stencil_open;
	out.stencil_close = screen_stencil_close;
	out.cut = screen_cut;
	out.coat = screen_coat;
	out.coarse_open = screen_coarse_open;
	out.coarse_close = screen_coarse_close;
	out.lights = screen_lights;
	out.mesh = screen_mesh;
	out.stage = screen.stage;
	out.ui_add = screen.stage ? gui::stage_output_add : nullptr;
	out.ui_set = screen.stage ? gui::stage_output_set : nullptr;
	out.ui_press = screen.stage ? gui::stage_output_press : nullptr;
	out.ui_style = screen.stage ? gui::stage_output_style : nullptr;
	out.ui_stack = screen.stage ? gui::stage_output_stack : nullptr;
	out.ui_say = screen.stage ? gui::stage_output_say : nullptr;
	out.ui_language = screen.stage ? gui::stage_output_language : nullptr;
	out.ui_case = screen.stage ? gui::stage_output_case : nullptr;
	out.ui_prompt = screen.stage ? gui::prompting_output : nullptr;
	out.ui_order = screen.stage ? gui::stage_output_order : nullptr;

}

void code::screen_clip ( void* given, float x, float y, float width, float height ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_clip_push ( *screen.paint, x, y, width, height );

}

void code::screen_unclip ( void* given ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_clip_pop ( *screen.paint );

}

void code::screen_mesh ( void* given, const module_mesh& one ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint && one.path && one.path [ 0 ] )
		graphics::canvas_game_mesh ( *screen.paint, stock::text ( one.path ), one.points, one.corners, one.count, one.color, one.crisp );

}

void code::screen_lights ( void* given, const graphics::flat_lighting& lighting, float width, float height ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_lights ( *screen.paint, lighting, 0.0f, 0.0f, width, height );

}

void code::screen_picture ( void* given, const module_picture& one ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( !screen.paint || !one.path || !one.path [ 0 ] )
		return;

	if ( one.pixels )
		graphics::canvas_picture_feed ( *screen.paint, stock::text ( one.path ), one.width, one.height, one.pixels, one.version );

	graphics::canvas_game_picture ( *screen.paint, stock::text ( one.path ), one.center, one.size, one.angle, one.window, one.color, one.flip_x, one.flip_y, one.crisp, one.normals );

}

void code::screen_sheaf ( void* given, const graphics::sprite_sheaf& from, const float* affine, const graphics::sheaf_run* runs, int32_t count ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_sheaf ( *screen.paint, from, affine, runs, count );

}

bool code::screen_stencil_open ( void* given ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	return screen.paint && graphics::canvas_stencil_open ( *screen.paint );

}

int32_t code::screen_stencil_close ( void* given ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	return screen.paint ? graphics::canvas_stencil_close ( *screen.paint ) : STENCIL_NONE;

}

void code::screen_cut ( void* given, int32_t stencil, bool outside, float edge ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_cut_by ( *screen.paint, stencil, outside, edge );

}

void code::screen_coat ( void* given, const graphics::coat_wish* wish ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_coat ( *screen.paint, wish );

}

bool code::screen_coarse_open ( void* given, float x, float y, float step, int32_t across, int32_t down ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	return screen.paint && graphics::canvas_coarse_open ( *screen.paint, x, y, step, across, down );

}

void code::screen_coarse_close ( void* given ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_coarse_close ( *screen.paint );

}

void code::screen_scene ( void* given, const graphics::scene_view& view, float x, float y, float width, float height ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_scene ( *screen.paint, view, x, y, width, height );

}

graphics::shape code::screen_convert ( const lathe::shape& one ) {

	graphics::shape made;

	made.kind = one.kind == lathe::shape_kind::ELLIPSE ? graphics::shape_kind::ELLIPSE : graphics::shape_kind::BOX;
	made.fill = one.fill == lathe::shape_fill::LINEAR ? graphics::shape_fill::LINEAR : one.fill == lathe::shape_fill::RADIAL ? graphics::shape_fill::RADIAL : graphics::shape_fill::SOLID;
	made.angle = one.angle;
	made.radius = one.radius;
	made.outline = one.outline;

	for ( int32_t i = 0; i < 2; i++ ) {

		made.center [ i ] = one.center [ i ];
		made.size [ i ] = one.size [ i ];

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		made.color [ i ] = one.color [ i ];
		made.second [ i ] = one.second [ i ];
		made.gradient [ i ] = one.gradient [ i ];

	}

	return made;

}

void code::screen_shape ( void* given, const lathe::shape& one ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_shape ( *screen.paint, screen_convert ( one ) );

}

void code::screen_line ( void* given, float x0, float y0, float x1, float y1, float width, const float* color ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_line ( *screen.paint, x0, y0, x1, y1, width, color );

}

float code::screen_text ( void* given, const char* words, float size, float x, float y, lathe::align how, const float* color ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( !screen.font )
		return 0.0f;

	fonts::text_layout layout;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( *screen.font, words, stock::length ( words ), style, layout );

	float start = how == lathe::align::CENTER ? x - layout.width * 0.5f : how == lathe::align::RIGHT ? x - layout.width : x;

	if ( screen.paint )
		graphics::canvas_text ( *screen.paint, *screen.font, screen.face, size, layout, stock::round ( start ), stock::round ( y ), color );

	return layout.width;

}

void code::screen_push ( void* given, const float* affine ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_transform_push ( *screen.paint, affine );

}

void code::screen_pop ( void* given ) {

	live_screen& screen = *static_cast < live_screen* > ( given );

	if ( screen.paint )
		graphics::canvas_transform_pop ( *screen.paint );

}