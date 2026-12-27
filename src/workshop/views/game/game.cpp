#include "workshop/views/game/game.h"
#include "workshop/views/scene/scene.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/progress/progress.h"
#include "os/time/clock/clock.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "workshop/interfacing/interfacing.h"
#include "workshop/overlaying/overlaying.h"
#include "workshop/pacing/pacing.h"
#include "workshop/playing/playing.h"
#include "workshop/whitening/whitening.h"
#include "play/captioning/captioning.h"
#include "play/interface/interface.h"
#include "play/readying/readying.h"
#include "play/answering/answering.h"
#include "play/looking/looking.h"
#include "input/stamps/stamps.h"
#include "world/world/world.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_game ( shell& made ) {

	gui::context& ui = made.ui;
	network_play& network = made.network;

	stilling_keep ( made.still, made.play );
	views_game_bar ( made );

	views_game_still_bars ( made );

	if ( !network.running ) {

		made.tiles [ 0 ] = { &made, nullptr };
		views_game_tile ( made, 0 );

		return;

	}

	int32_t players = network.guests.count ( );

	for ( int32_t first = 0; first < players; first += 2 ) {

		gui::grow ( ui, gui::row ( ui, "players", made.look.space_small, 0.0f, first ), 1.0f );

		for ( int32_t i = first; i < players && i < first + 2; i++ ) {

			stock::writer name;
			stock::writer numbers;

			made.tiles [ i ] = { &made, network.guests [ i ] };

			int32_t player = gui::column ( ui, "player", 0.0f, 0.0f, i );

			gui::size ( ui, player, 1.0f, 0.0f );
			gui::grow ( ui, player, 1.0f );

			int32_t bar = gui::row ( ui, "player bar", made.look.space );

			gui::size ( ui, bar, 0.0f, GAME_BAR );
			gui::align ( ui, bar, gui::node_align::CENTER );
			ui.nodes [ bar ].inset = made.look.space;
			name.add ( "Player " ).number ( i + 1 );
			networking_describe ( *network.guests [ i ], numbers );
			gui::label ( ui, name.get ( ), i == network.steered && made.captured ? gui::tone::MARK : gui::tone::TEXT );

			int32_t told = gui::label ( ui, numbers.get ( ), gui::tone::TEXT_DIM, 1 );

			gui::grow ( ui, told, 1.0f );
			gui::keep_start ( ui, told );
			gui::tip ( ui, told, numbers.get ( ) );
			gui::end ( ui );
			views_game_tile ( made, i );
			gui::end ( ui );

		}

		gui::end ( ui );

	}

}

void workshop::views_game_tile ( shell& made, int32_t player ) {

	gui::context& ui = made.ui;
	int32_t at = gui::viewport ( ui, "game", views_game_draw, &made.tiles [ player ] );
	bool started = ui.pointer.down && !ui.was_down;
	bool hovered = ui.nodes [ at ].hovered;

	gui::grow ( ui, at, 1.0f );

	if ( whitening_point ( made, hovered, started ) )
		return;

	if ( started && ( hovered || player == made.network.steered ) ) {

		if ( hovered )
			made.network.steered = player;

		made.previewing.active = made.previewing.active && !hovered;

		if ( !made.previewing.active )
			shell_capture ( made, hovered );

	}

	ui.nodes [ at ].focused = made.captured && !made.previewing.active && player == made.network.steered;

}

void workshop::views_game_bar ( shell& made ) {

	gui::context& ui = made.ui;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	const play::play_watch& watch = made.play.watch;
	bool narrow = last && last->width < GAME_NARROW;
	bool watched = watch.on && ( watch.tape.reels.count ( ) > 1 || !watch.tape.marks.empty ( ) );
	int32_t bar = gui::row ( ui, "game bar", made.look.space_small );
	const workshop::project* game = made.at ? made.at->game : nullptr;
	stock::list < stock::text > rates;
	int32_t picked = -1;

	gui::size ( ui, bar, 0.0f, GAME_BAR );
	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].inset = made.look.space;

	const handset& device = handsets_of ( made.handset );
	bool framed = device.width > 0;
	int32_t width = framed ? device.width : game ? game->width : 0;
	int32_t height = framed ? device.height : game ? game->height : 0;

	if ( !narrow && width > 0 && height > 0 )
		views_game_size ( made, width, height );

	views_game_device ( made );

	if ( !narrow && framed )
		views_game_handling ( made );
	else if ( !narrow )
		views_game_shape ( made );

	if ( last && last->width >= GAME_ROOMY )
		views_game_vision ( made );

	if ( watched && !narrow )
		views_game_watch ( made );

	gui::space ( ui, "middle", 1.0f );

	if ( !narrow )
		views_game_still ( made );

	int32_t ticked = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Stats", made.stats_shown ) )
		shell_act ( made, made.stats_shown ? "game_stats shown=off" : "game_stats shown=on" );

	gui::with_icon ( ui, ticked, gui::glyph::LIST );
	gui::tip ( ui, ticked, shell_tip ( made, "game_stats" ).get ( ) );

	for ( int32_t i = 0; i < PACING_RATES; i++ )
		rates.push ( pacing_rate_label ( pacing_rate_value ( i ) ) );

	int32_t chosen = ui.nodes.count ( );

	if ( gui::choice ( ui, "frame rate", rates [ pacing_rate_index ( made.frame_cap ) ].get ( ), rates, picked ) && picked >= 0 && picked < PACING_RATES )
		shell_act ( made, action_line ( "game_frame_rate" ).text ( "fps", pacing_rate_name ( pacing_rate_value ( picked ) ) ) );

	gui::tip ( ui, chosen, shell_tip ( made, "game_frame_rate" ).get ( ) );
	gui::end ( ui );

	if ( narrow ) {

		int32_t held = gui::row ( ui, "device bar", made.look.space_small );

		gui::size ( ui, held, 0.0f, GAME_BAR );
		gui::align ( ui, held, gui::node_align::CENTER );
		ui.nodes [ held ].inset = made.look.space;

		if ( framed )
			views_game_handling ( made );
		else
			views_game_shape ( made );

		if ( width > 0 && height > 0 ) {

			int32_t sized = views_game_size ( made, width, height );

			gui::grow ( ui, sized, 1.0f );
			gui::keep_start ( ui, sized );

		}
		else {

			gui::space ( ui, "device middle", 1.0f );

		}

		views_game_still ( made );
		gui::end ( ui );

	}

	if ( !watched || !narrow )
		return;

	int32_t below = gui::row ( ui, "watch bar", made.look.space_small );

	gui::size ( ui, below, 0.0f, GAME_BAR );
	gui::align ( ui, below, gui::node_align::CENTER );
	ui.nodes [ below ].inset = made.look.space;
	views_game_watch ( made );
	gui::end ( ui );

}

void workshop::views_game_device ( shell& made ) {

	gui::context& ui = made.ui;
	const handset& device = handsets_of ( made.handset );
	stock::list < stock::text > devices;
	int32_t device_picked = -1;

	for ( const handset& one : handsets_known )
		devices.push ( stock::text ( one.title ) );

	int32_t chosen = ui.nodes.count ( );

	if ( gui::choice ( ui, "device", device.title, devices, device_picked ) && device_picked >= 0 && device_picked < HANDSETS )
		shell_act ( made, action_line ( "game_device" ).text ( "device", handsets_name ( device_picked ) ) );

	gui::tip ( ui, chosen, shell_tip ( made, "game_device" ).get ( ) );

}

void workshop::views_game_vision ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > looks;
	int32_t picked = -1;

	for ( const vision_look& one : interfacing_visions )
		looks.push ( stock::text ( one.title ) );

	int32_t chosen = ui.nodes.count ( );

	if ( gui::choice ( ui, "color vision", looks [ interfacing_vision_of ( made.play.stage.vision ) ].get ( ), looks, picked ) && picked >= 0 && picked < INTERFACING_VISIONS )
		shell_act ( made, action_line ( "game_color_vision" ).text ( "kind", interfacing_visions [ picked ].kind ).text ( "show", interfacing_visions [ picked ].seen ? "seen" : "filter" ) );

	gui::tip ( ui, chosen, shell_tip ( made, "game_color_vision" ).get ( ) );

}

void workshop::views_game_shape ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > shapes;
	int32_t shaped = -1;

	for ( int32_t i = 0; i < PACING_SHAPES; i++ )
		shapes.push ( stock::text ( pacing_shape_title ( i ) ) );

	int32_t shape = ui.nodes.count ( );

	if ( gui::choice ( ui, "aspect", pacing_shape_title ( made.game_shape ), shapes, shaped ) && shaped >= 0 && shaped < PACING_SHAPES )
		shell_act ( made, action_line ( "game_aspect" ).text ( "aspect", pacing_shape_name ( shaped ) ) );

	gui::tip ( ui, shape, shell_tip ( made, "game_aspect" ).get ( ) );

}

int32_t workshop::views_game_size ( shell& made, int32_t width, int32_t height ) {

	return gui::label ( made.ui, stock::writer ( ).number ( width ).add ( " \xC3\x97 " ).number ( height ).get ( ), gui::tone::TEXT_DIM );

}

void workshop::views_game_handling ( shell& made ) {

	gui::context& ui = made.ui;
	const stock::text tip = shell_tip ( made, "game_device" );
	stock::list < stock::text > tiers;
	int32_t tier_picked = -1;

	for ( int32_t i = 0; i < HANDSETS_TIERS; i++ )
		tiers.push ( stock::text ( handsets_tier_title ( i ) ) );

	int32_t leveled = ui.nodes.count ( );

	if ( gui::choice ( ui, "tier", handsets_tier_title ( made.handset.tier ), tiers, tier_picked ) && tier_picked >= 0 && tier_picked < HANDSETS_TIERS )
		shell_act ( made, action_line ( "game_device" ).text ( "quality", handsets_tier_name ( tier_picked ) ) );

	gui::tip ( ui, leveled, tip.get ( ) );

	int32_t touched = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Touch", made.handset.touch ) )
		shell_act ( made, made.handset.touch ? "game_device touch=off" : "game_device touch=on" );

	gui::tip ( ui, touched, tip.get ( ) );

}

void workshop::views_game_still ( shell& made ) {

	if ( !made.play.playing || made.network.running )
		return;

	gui::context& ui = made.ui;
	const char* action = made.still.on ? "still_stop" : "still_start";
	int32_t still = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Still", made.still.on ) )
		shell_act ( made, action );

	gui::with_icon ( ui, still, gui::glyph::PICTURE );
	gui::tip ( ui, still, shell_tip ( made, action ).get ( ) );

}

void workshop::views_game_still_bars ( shell& made ) {

	gui::context& ui = made.ui;
	const still_session& still = made.still;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < GAME_NARROW;

	if ( !still.on )
		return;

	int32_t bar = gui::row ( ui, "still bar", made.look.space_small );
	stock::list < stock::text > widths;
	stock::list < stock::text > counts;
	int32_t wide = -1;
	int32_t many = -1;

	gui::size ( ui, bar, 0.0f, GAME_BAR );
	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].inset = made.look.space;

	for ( int32_t i = 0; i < STILLING_WIDTHS; i++ )
		widths.push ( stock::writer ( ).number ( stilling_width ( i ) ).add ( " wide" ).take ( ) );

	for ( int32_t i = 0; i < STILLING_COUNTS; i++ )
		counts.push ( stock::writer ( ).number ( stilling_count ( i ) ).add ( " samples" ).take ( ) );

	int32_t sized = ui.nodes.count ( );

	if ( gui::choice ( ui, "still width", stock::writer ( ).number ( still.width ).add ( " wide" ).take ( ).get ( ), widths, wide ) && wide >= 0 && wide < STILLING_WIDTHS )
		shell_act ( made, action_line ( "still_start" ).number ( "width", stilling_width ( wide ) ).number ( "samples", still.order.samples ) );

	gui::tip ( ui, sized, "The picture's width in pixels. Another one starts the still again" );

	int32_t counted = ui.nodes.count ( );

	if ( gui::choice ( ui, "still samples", stock::writer ( ).number ( still.order.samples ).add ( " samples" ).take ( ).get ( ), counts, many ) && many >= 0 && many < STILLING_COUNTS )
		shell_act ( made, action_line ( "still_start" ).number ( "width", still.width ).number ( "samples", stilling_count ( many ) ) );

	gui::tip ( ui, counted, "How many paths of light each pixel gets. Another number starts the still again" );

	if ( narrow )
		gui::space ( ui, "still middle", 1.0f );
	else
		views_game_gathered ( made );

	int32_t saved = ui.nodes.count ( );

	if ( gui::button ( ui, "Save" ) )
		shell_act ( made, "still_save" );

	gui::with_icon ( ui, saved, gui::glyph::SAVE );
	gui::tip ( ui, saved, shell_tip ( made, "still_save" ).get ( ) );
	gui::end ( ui );

	if ( !narrow )
		return;

	int32_t below = gui::row ( ui, "still progress bar", made.look.space_small );

	gui::size ( ui, below, 0.0f, GAME_BAR );
	gui::align ( ui, below, gui::node_align::CENTER );
	ui.nodes [ below ].inset = made.look.space;
	views_game_gathered ( made );
	gui::end ( ui );

}

void workshop::views_game_gathered ( shell& made ) {

	gui::context& ui = made.ui;
	const still_session& still = made.still;
	stock::writer told;
	int32_t both = gui::row ( ui, "still told", made.look.space );

	gui::grow ( ui, both, 1.0f );
	gui::align ( ui, both, gui::node_align::CENTER );
	gui::progress ( ui, "still progress", static_cast < float > ( graphics::developing_gathered ( still.order ) ) / static_cast < float > ( stock::max ( still.order.samples, 1 ) ) );
	stilling_tell ( still, os::clock_now ( ), told );

	int32_t said = gui::label ( ui, told.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, said, 1.0f );
	gui::keep_start ( ui, said );
	gui::tip ( ui, said, told.get ( ) );
	gui::end ( ui );

}

void workshop::views_game_watch ( shell& made ) {

	gui::context& ui = made.ui;
	const play::play_watch& watch = made.play.watch;

	if ( watch.tape.reels.count ( ) > 1 ) {

		stock::list < stock::text > sides;
		int32_t side = -1;
		int32_t watched = ui.nodes.count ( );

		for ( const world::reel& one : watch.tape.reels )
			sides.push ( stock::writer ( ).add ( "As " ).add ( one.name ).take ( ) );

		if ( gui::choice ( ui, "side", sides [ watch.side ].get ( ), sides, side ) && side >= 0 && side < sides.count ( ) )
			shell_act ( made, action_line ( "play_watch_side" ).text ( "side", watch.tape.reels [ side ].name ) );

		gui::tip ( ui, watched, shell_tip ( made, "play_watch_side" ).get ( ) );

	}

	if ( !watch.tape.marks.empty ( ) ) {

		int32_t marked = ui.nodes.count ( );

		if ( gui::selectable ( ui, "Marked parts", watch.marked ) )
			shell_act ( made, watch.marked ? "play_watch_marks on=false" : "play_watch_marks" );

		gui::tip ( ui, marked, shell_tip ( made, "play_watch_marks" ).get ( ) );

	}

}

void workshop::views_game_fit ( const shell& made, float x, float y, float width, float height, float* out ) {

	const handset& device = handsets_of ( made.handset );

	if ( device.width > 0 ) {

		handsets_fit ( device, x, y, width, height, out );

		return;

	}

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

	const game_tile& tile = *static_cast < const game_tile* > ( given );
	shell& made = *tile.made;
	gui::stage& stage = tile.guest ? tile.guest->play->stage : made.play.stage;
	bool steered = !made.previewing.active && ( !tile.guest || tile.guest == made.network.guests [ made.network.steered ] );
	bool measured = made.stats_shown && ( !tile.guest || tile.guest == made.network.guests [ 0 ] );
	const handset& device = handsets_of ( made.handset );
	bool framed = device.width > 0;
	float fit [ 4 ] = { };

	views_game_fit ( made, x, y, width, height, fit );
	whitening_look ( made, paint );

	if ( framed )
		handsets_body ( device, paint, fit );

	float across = framed ? static_cast < float > ( device.width ) : fit [ 2 ];
	float down = framed ? static_cast < float > ( device.height ) : fit [ 3 ];

	for ( int32_t i = 0; i < 4; i++ )
		stage.device_insets [ i ] = device.insets [ i ];

	graphics::canvas_clip_push ( paint, fit [ 0 ], fit [ 1 ], fit [ 2 ], fit [ 3 ] );

	bool shown = views_game_show ( tile, stage, made.screen, paint, fit, across, down, true, steered );

	handsets_hole ( device, paint, fit );
	views_scene_preparing ( made, paint, fit [ 0 ], fit [ 1 ], fit [ 2 ], fit [ 3 ] );

	if ( shown && measured )
		overlaying_draw ( made, paint, fit [ 0 ] + fit [ 2 ] - OVERLAYING_MARGIN, fit [ 1 ] + OVERLAYING_MARGIN );

	graphics::canvas_clip_pop ( paint );

}

bool workshop::views_game_show ( const game_tile& tile, gui::stage& stage, code::live_screen& screen, graphics::canvas& paint, const float* fit, float width, float height, bool reached, bool steered ) {

	shell& made = *tile.made;
	play::play_state& play = tile.guest ? *tile.guest->play : made.play;
	bool playing = play.playing && play.in;
	world::world* in = playing ? play.in : made.doc ? made.doc->in : nullptr;
	world::schedule* plan = playing ? &play.plan : made.authoring_plan;
	code::module_host* host = playing ? &play.host : made.authoring_host;

	if ( !in || !plan || !host )
		return false;

	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const gui::pointer_state& seen = made.ui.pointer;
	float scale = fit [ 2 ] / width;
	const float shift [ 6 ] = { scale, 0.0f, 0.0f, scale, fit [ 0 ], fit [ 1 ] };

	screen.font = made.game_font ? made.game_font : made.font;
	screen.face = made.game_font && made.game_font != made.font ? GAME_FACE : SCREEN_FACE;
	screen.stage = &stage;
	stage.pointer = seen;
	stage.pointer.x = ( seen.x - fit [ 0 ] ) / scale;
	stage.pointer.y = ( seen.y - fit [ 1 ] ) / scale;
	stage.pointer.inside = reached && gui::input_hits ( seen, fit [ 0 ], fit [ 1 ], fit [ 2 ], fit [ 3 ] ) && made.ui.popup_id == 0 && !gui::nodes_over_block ( made.ui );

	if ( playing && steered && shell_looks ( made ) ) {

		play::looking_blind ( stage.pointer );
		stage.pointer.aimed = made.held.mouse [ static_cast < int32_t > ( os::mouse_button::LEFT ) ];

	}

	playing_dress ( stage, made.at ? made.at->game : nullptr );

	for ( int32_t i = 0; i < 4 && steered; i++ )
		made.game_fit [ i ] = reached ? fit [ i ] : 0.0f;

	made.game_scale = steered ? scale : made.game_scale;

	if ( playing && steered && made.captured && play.controlled )
		play::interface_steer ( stage, play.controls, play.steering, made.held, seen.time );

	if ( playing && !tile.guest )
		play::storing_settle ( play );

	if ( playing )
		play::minding_settle ( play );

	if ( !playing )
		play::captioning_stopped ( play.hearing.captions, stage, seen.time );

	double time = play::play_shown_time ( play );
	input::device_frame held;

	if ( steered && shell_hears ( made ) )
		held = made.held;
	else
		input::stamps_window ( held.changes, made.held.changes.window_start, made.held.changes.window_length );

	bool ahead = playing && ( tile.guest ? match::joined_ahead ( *tile.guest, held, networking_now ( made.network ) ) : play::answering_begin ( play, held ) );

	if ( steered )
		made.presses.ahead = ahead;

	if ( tile.guest ) {

		double part = match::joined_part ( *tile.guest, networking_now ( made.network ) );

		time += ( part - 1.0 ) * tile.guest->session.step;
		net::client_side_view_begin ( tile.guest->session, part );

	}

	in->quality_shown = handsets_quality ( made.handset );

	if ( playing )
		play::readying_draw ( play, paint );

	graphics::canvas_rectangle ( paint, fit [ 0 ], fit [ 1 ], fit [ 2 ], fit [ 3 ], black );
	graphics::canvas_transform_push ( paint, shift );

	if ( playing && !tile.guest && steered && reached )
		stilling_wear ( made.still, paint, width, height );

	if ( playing && play::prelude_running ( play.prelude ) )
		play::prelude_draw ( play.prelude, paint, 0.0f, 0.0f, width, height );
	else
		play::play_draw ( *in, *plan, *host, screen, paint, 0.0f, 0.0f, width, height, time, playing && ( !tile.guest || tile.guest->session.peers.on ) ? &play.smooth : nullptr );

	in->quality_shown = -1;
	paint.still = nullptr;
	graphics::canvas_transform_pop ( paint );

	if ( tile.guest )
		net::client_side_view_end ( tile.guest->session );

	if ( ahead )
		play::answering_end ( play );

	return true;

}