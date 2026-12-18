#include "workshop/views/game/game.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "fonts/text/layout/layout.h"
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

	if ( made.stats_shown )
		views_game_stats ( made, *in, paint, fit_x + fit_width - GAME_STATS_MARGIN, fit_y + GAME_STATS_MARGIN );

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_game_stats_lines ( const shell& made, int32_t entities, stock::list < stock::text >& out ) {

	stock::writer fps;
	stock::writer ms;
	stock::writer count;
	stock::writer ticks;

	out.clear ( );

	if ( made.stats.fps > 0.0f )
		fps.number ( static_cast < int64_t > ( stock::round ( made.stats.fps ) ) ).add ( " fps" );
	else
		fps.add ( "measuring fps" );

	if ( made.frame_cap > 0 )
		fps.add ( "  (cap " ).number ( made.frame_cap ).letter ( ')' );

	ms.fixed ( made.stats.ms, 1 ).add ( " ms a frame, slowest " ).fixed ( made.stats.worst_ms, 1 ).add ( " ms" );
	count.number ( entities ).add ( entities == 1 ? " entity" : " entities" );
	ticks.add ( made.play.playing ? made.play.paused ? "paused at tick " : "tick " : "stopped, tick " ).number ( made.play.ticks ).add ( ", 60 a second" );
	out.push ( stock::text ( fps.get ( ) ) );
	out.push ( stock::text ( ms.get ( ) ) );
	out.push ( stock::text ( count.get ( ) ) );
	out.push ( stock::text ( ticks.get ( ) ) );

}

void workshop::views_game_stats ( const shell& made, const world::world& in, graphics::canvas& paint, float right, float y ) {

	if ( !made.font )
		return;

	stock::list < stock::text > lines;
	stock::list < fonts::text_layout > laid;
	fonts::text_style style;
	float widest = 0.0f;
	float line = 0.0f;
	const float shade [ 4 ] = { 0.09f, 0.1f, 0.13f, 0.88f };
	const float edge [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.14f };
	const float bright [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float soft [ 4 ] = { 0.78f, 0.8f, 0.84f, 1.0f };

	style.size = made.look.text;
	views_game_stats_lines ( made, world::world_count ( in ), lines );

	for ( const stock::text& one : lines ) {

		fonts::text_layout made_line;

		fonts::layout_text ( *made.font, one.get ( ), one.size ( ), style, made_line );
		widest = stock::max ( widest, made_line.width );
		line = stock::max ( line, made_line.line_height );
		laid.push ( made_line );

	}

	float pad = made.look.space;
	float box_w = stock::ceil ( widest ) + pad * 2.0f;
	float box_h = line * static_cast < float > ( laid.count ( ) ) + pad * 2.0f;
	float x = stock::round ( right - box_w );

	graphics::canvas_rounded ( paint, x, y, box_w, box_h, made.look.radius, shade );
	graphics::canvas_frame ( paint, x, y, box_w, box_h, made.look.radius, 1.0f, edge );

	for ( int32_t i = 0; i < laid.count ( ); i++ )
		graphics::canvas_text ( paint, *made.font, made.ui.face, made.look.text, laid [ i ], x + pad, y + pad + line * static_cast < float > ( i ), i == 0 ? bright : soft );

}