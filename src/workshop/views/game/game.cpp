#include "workshop/views/game/game.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "workshop/overlaying/overlaying.h"
#include "workshop/pacing/pacing.h"
#include "play/interface/interface.h"
#include "world/world/world.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_game ( shell& made ) {

	gui::context& ui = made.ui;

	views_game_bar ( made );

	int32_t at = gui::viewport ( ui, "game", views_game_draw, &made );
	bool started = ui.pointer.down && !ui.was_down;

	gui::grow ( ui, at, 1.0f );

	if ( started )
		shell_capture ( made, ui.nodes [ at ].hovered );

	ui.nodes [ at ].focused = made.captured;

}

void workshop::views_game_bar ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "game bar", made.look.space_small );
	const workshop::project* game = made.at ? made.at->game : nullptr;
	stock::list < stock::text > rates;
	int32_t picked = -1;

	gui::size ( ui, bar, 0.0f, GAME_BAR );
	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].inset = made.look.space_small;

	if ( game && game->width > 0 && game->height > 0 ) {

		stock::writer size;

		size.number ( game->width ).add ( " \xC3\x97 " ).number ( game->height );
		gui::label ( ui, size.get ( ), gui::tone::TEXT_DIM );

	}

	stock::list < stock::text > shapes;
	int32_t shaped = -1;

	for ( int32_t i = 0; i < PACING_SHAPES; i++ )
		shapes.push ( stock::text ( pacing_shape_title ( i ) ) );

	int32_t shape = ui.nodes.count ( );

	if ( gui::choice ( ui, "aspect", pacing_shape_title ( made.game_shape ), shapes, shaped ) && shaped >= 0 && shaped < PACING_SHAPES )
		shell_act ( made, stock::text ( stock::writer ( ).add ( "game_aspect aspect=" ).add ( pacing_shape_name ( shaped ) ).get ( ) ).get ( ) );

	gui::tip ( ui, shape, shell_tip ( made, "game_aspect" ).get ( ) );
	gui::space ( ui, "middle", 1.0f );

	int32_t ticked = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Stats", made.stats_shown ) )
		shell_act ( made, made.stats_shown ? "game_stats shown=off" : "game_stats shown=on" );

	gui::with_icon ( ui, ticked, gui::glyph::LIST );
	gui::tip ( ui, ticked, shell_tip ( made, "game_stats" ).get ( ) );

	for ( int32_t i = 0; i < PACING_RATES; i++ )
		rates.push ( i == 0 ? stock::text ( "Unlimited" ) : stock::text ( stock::writer ( ).number ( pacing_rate_value ( i ) ).add ( " fps" ).get ( ) ) );

	int32_t chosen = ui.nodes.count ( );

	if ( gui::choice ( ui, "frame rate", rates [ pacing_rate_index ( made.frame_cap ) ].get ( ), rates, picked ) && picked >= 0 && picked < PACING_RATES )
		shell_act ( made, stock::text ( stock::writer ( ).add ( "game_frame_rate fps=" ).add ( pacing_rate_name ( pacing_rate_value ( picked ) ) ).get ( ) ).get ( ) );

	gui::tip ( ui, chosen, shell_tip ( made, "game_frame_rate" ).get ( ) );
	gui::end ( ui );

}

void workshop::views_game_fit ( const shell& made, float x, float y, float width, float height, float* out ) {

	const workshop::project* game = made.at ? made.at->game : nullptr;
	float aspect = pacing_shape_aspect ( made.game_shape, game, width, height );
	float fit_width = width;
	float fit_height = aspect > 0.0f ? width / aspect : height;

	if ( fit_height > height ) {

		fit_height = height;
		fit_width = height * aspect;

	}

	fit_width = stock::round ( fit_width );
	fit_height = stock::round ( fit_height );
	out [ 0 ] = stock::round ( x + ( width - fit_width ) * 0.5f );
	out [ 1 ] = stock::round ( y + ( height - fit_height ) * 0.5f );
	out [ 2 ] = fit_width;
	out [ 3 ] = fit_height;

}

void workshop::views_game_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	bool playing = made.play.playing && made.play.in;
	world::world* in = playing ? made.play.in : made.doc ? made.doc->in : nullptr;
	world::schedule* plan = playing ? &made.play.plan : made.authoring_plan;
	code::module_host* host = playing ? &made.play.host : made.authoring_host;

	if ( !in || !plan || !host )
		return;

	float fit [ 4 ] = { };

	views_game_fit ( made, x, y, width, height, fit );

	float fit_x = fit [ 0 ];
	float fit_y = fit [ 1 ];
	float fit_width = fit [ 2 ];
	float fit_height = fit [ 3 ];
	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	graphics::canvas_rectangle ( paint, fit_x, fit_y, fit_width, fit_height, black );
	graphics::canvas_clip_push ( paint, fit_x, fit_y, fit_width, fit_height );
	made.screen.font = made.game_font ? made.game_font : made.font;
	made.screen.face = made.game_font && made.game_font != made.font ? GAME_FACE : SCREEN_FACE;
	bool live = made.play.playing && in == made.play.in;
	gui::stage& stage = made.play.stage;
	const gui::pointer_state& seen = made.ui.pointer;

	stage.pointer = seen;
	stage.pointer.x = seen.x - fit_x;
	stage.pointer.y = seen.y - fit_y;
	stage.pointer.inside = seen.inside && seen.x >= fit_x && seen.y >= fit_y && seen.x < fit_x + fit_width && seen.y < fit_y + fit_height && made.ui.popup_id == 0 && !gui::nodes_over_block ( made.ui );
	made.screen.stage = &stage;
	const workshop::project* game = made.at ? made.at->game : nullptr;

	play::interface_style_want ( stage, game ? game->folder : stock::text ( ), game ? game->style : stock::text ( ) );
	play::interface_strings_want ( stage, game ? game->folder : stock::text ( ), game ? game->strings : stock::text ( ), game ? game->language : stock::text ( ) );

	if ( live && made.captured && made.play.controlled )
		play::interface_steer ( stage, made.play.controls, made.play.steering, made.held, seen.time );

	play::play_draw ( *in, *plan, *host, made.screen, paint, fit_x, fit_y, fit_width, fit_height, play::play_shown_time ( made.play ), live ? &made.play.smooth : nullptr );

	if ( made.stats_shown )
		overlaying_draw ( made, paint, fit_x + fit_width - OVERLAYING_MARGIN, fit_y + OVERLAYING_MARGIN );

	graphics::canvas_clip_pop ( paint );

}