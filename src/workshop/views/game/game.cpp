#include "workshop/views/game/game.h"
#include "gui/widgets/viewport/viewport.h"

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

	made.screen.font = made.font;
	play::play_draw ( *in, *plan, *host, made.screen, paint, x, y, width, height, static_cast < double > ( made.play.ticks ) / 60.0 );

}