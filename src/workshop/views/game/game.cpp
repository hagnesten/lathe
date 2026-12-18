#include "workshop/views/game/game.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"

void workshop::views_game ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t at = gui::viewport ( ui, "game", views_game_draw, &made );
	bool started = ui.pointer.down && !ui.was_down;

	if ( started )
		shell_capture ( made, ui.nodes [ at ].hovered );

	ui.nodes [ at ].focused = made.captured;

}

void workshop::views_game_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	bool playing = made.play.playing && made.play.in;
	world::world* in = playing ? made.play.in : made.doc ? made.doc->in : nullptr;
	world::schedule* plan = playing ? &made.play.plan : made.authoring_plan;
	code::module_host* host = playing ? &made.play.host : made.authoring_host;

	if ( !in || !plan || !host )
		return;

	const workshop::project* game = made.at ? made.at->game : nullptr;
	float aspect = game && game->height > 0 ? static_cast < float > ( game->width ) / static_cast < float > ( game->height ) : GAME_ASPECT;
	float fit_width = width;
	float fit_height = width / aspect;

	if ( fit_height > height ) {

		fit_height = height;
		fit_width = height * aspect;

	}

	fit_width = stock::round ( fit_width );
	fit_height = stock::round ( fit_height );

	float fit_x = stock::round ( x + ( width - fit_width ) * 0.5f );
	float fit_y = stock::round ( y + ( height - fit_height ) * 0.5f );
	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	graphics::canvas_rectangle ( paint, fit_x, fit_y, fit_width, fit_height, black );
	graphics::canvas_clip_push ( paint, fit_x, fit_y, fit_width, fit_height );
	made.screen.font = made.game_font ? made.game_font : made.font;
	made.screen.face = made.game_font && made.game_font != made.font ? GAME_FACE : SCREEN_FACE;
	play::play_draw ( *in, *plan, *host, made.screen, paint, fit_x, fit_y, fit_width, fit_height, static_cast < double > ( made.play.ticks ) / 60.0 );
	graphics::canvas_clip_pop ( paint );

}