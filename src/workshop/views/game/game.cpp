#include "workshop/views/game/game.h"
#include "gui/widgets/viewport/viewport.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"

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

	if ( !in || !plan || !host || !plan->built )
		return;

	uint8_t* seen = world::resource_add ( *in, world::types_find ( in->types, "view" ) );
	lathe::view facts;
	const float shift [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, x, y };

	facts.width = static_cast < int32_t > ( width );
	facts.height = static_cast < int32_t > ( height );
	facts.blend = 1.0f;
	facts.time = static_cast < double > ( made.play.ticks ) / 60.0;

	if ( seen )
		stock::bytes_copy ( seen, &facts, sizeof ( lathe::view ) );

	made.screen.paint = &paint;
	made.screen.font = made.font;
	code::screen_output ( made.screen, host->output );
	graphics::canvas_transform_push ( paint, shift );
	world::schedule_run_phase ( *plan, *in, world::phase::FRAME, nullptr );
	world::schedule_run_phase ( *plan, *in, world::phase::DRAW, nullptr );
	graphics::canvas_transform_pop ( paint );

}