#include "workshop/stilling/stilling.h"

#include "graphics/stills/gathering/gathering.h"
#include "os/time/clock/clock.h"
#include "play/picture/picture.h"
#include "stock/math/scalar/scalar.h"
#include "workshop/playing/playing.h"

void workshop::stilling_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "still_start",
			.title = "Trace a still",
			.shape = gui::glyph::PICTURE,
			.description = "Pauses the game and works out this moment by following light from surface to surface. The Game view shows the picture as it clears up, and the editor stays free meanwhile. Playing on ends it.",
			.menu = "Play/Stills/Trace a still",
			.keywords = "path tracer render photo screenshot picture reference light bounce",
			.needs = ACTION_NEEDS_PLAYING | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stilling_start,
			.arguments = {
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "The picture's width in pixels; its height follows the Game view's shape", .fallback = "1920", .least = PICTURE_LEAST, .most = PICTURE_MOST },
				{ .name = "samples", .kind = argument_kind::WHOLE, .tip = "How many paths of light to follow for each pixel; more leave less grain", .fallback = "256", .least = 1.0, .most = STILLS_SAMPLES_MOST },
				{ .name = "bounces", .kind = argument_kind::WHOLE, .tip = "How many surfaces a path may go on from", .fallback = "8", .least = 0.0, .most = STILLS_BOUNCES_MOST }
			}
		},
		{
			.name = "still_stop",
			.title = "Close the still",
			.shape = gui::glyph::CLOSE,
			.description = "Ends the still in the Game view and shows the game again.",
			.menu = "Play/Stills/Close the still",
			.keywords = "path tracer cancel end",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stilling_stop
		},
		{
			.name = "still_save",
			.title = "Save the still",
			.shape = gui::glyph::SAVE,
			.description = "Writes the still as a PNG picture with what it has gathered so far, finished or not.",
			.menu = "Play/Stills/Save the still",
			.keywords = "path tracer picture png write export",
			.needs = ACTION_NEEDS_PLAYING | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stilling_save,
			.arguments = { { .name = "out", .tip = "The PNG file to write; without it the editor writes the next number in the game's pictures folder" } }
		}
	};

	actions_rows ( registry, rows );

}

int32_t workshop::stilling_count ( int32_t index ) {

	const int32_t counts [ STILLING_COUNTS ] = { 64, 256, 1024, 4096 };

	return counts [ stock::clamp ( index, 0, STILLING_COUNTS - 1 ) ];

}

int32_t workshop::stilling_width ( int32_t index ) {

	const int32_t widths [ STILLING_WIDTHS ] = { 1280, 1920, 2560, 3840 };

	return widths [ stock::clamp ( index, 0, STILLING_WIDTHS - 1 ) ];

}

bool workshop::stilling_start ( action_context& at, const action_values& given, action_result& out ) {

	still_session& made = *at.still;

	stilling_rest ( made );
	at.play->paused = true;
	made.width = static_cast < int32_t > ( playing_whole ( given.get ( "width" ) ) );
	made.height = 0;
	made.order.samples = static_cast < int32_t > ( playing_whole ( given.get ( "samples" ) ) );
	made.order.bounces = static_cast < int32_t > ( playing_whole ( given.get ( "bounces" ) ) );
	made.order.slowly = true;
	made.began = os::clock_now ( );
	made.tick = at.play->ticks;
	made.on = true;
	out.message = stock::writer ( ).add ( "tracing a still " ).number ( made.width ).add ( " pixels wide with " ).number ( made.order.samples ).add ( " samples in the Game view" ).take ( );

	return true;

}

bool workshop::stilling_stop ( action_context& at, const action_values&, action_result& out ) {

	out.message = stock::text ( at.still->on ? "the still is closed" : "there is no still to close" );
	stilling_rest ( *at.still );

	return true;

}

bool workshop::stilling_save ( action_context& at, const action_values& given, action_result& out ) {

	still_session& from = *at.still;
	int32_t gathered = graphics::developing_gathered ( from.order );

	if ( !from.on || gathered == 0 || from.height == 0 ) {

		out.message = stock::text ( from.on ? "the still has nothing to show yet" : "there is no still; start one with still_start" );

		return false;

	}

	if ( playing_waits ( at, "still_save", given, out ) )
		return true;

	graphics::still_order order;
	stock::list < uint8_t > pixels;
	stock::text path ( given.get ( "out" ) );

	graphics::developing_copy ( from.order, order );
	order.crew = at.play->crew;
	playing_dress ( at.play->stage, at.game );

	if ( !play::play_picture ( *at.play, from.width, from.height, pixels, out.message, &order ) || !playing_picture_write ( at, pixels, from.width, from.height, path, out ) )
		return false;

	out.message = stock::writer ( ).add ( "saved the still with " ).number ( gathered ).add ( " of " ).number ( from.order.samples ).add ( " samples" ).add ( path.empty ( ) ? "" : " to " ).add ( path ).take ( );
	out.value = path;

	return true;

}

void workshop::stilling_rest ( still_session& of ) {

	for ( graphics::still_shot& one : of.order.shots )
		if ( one.gathering )
			graphics::gathering_stop ( *one.gathering );

	of.on = false;

}

void workshop::stilling_keep ( still_session& of, const play::play_state& play ) {

	if ( of.on && ( !play.playing || !play.paused || play.ticks != of.tick ) )
		stilling_rest ( of );

}

void workshop::stilling_drop ( still_session& of, gpu::device on ) {

	graphics::developing_end ( of.order, on );
	of.order.problems.clear ( );

}

bool workshop::stilling_wear ( still_session& of, graphics::canvas& paint, float width, float height ) {

	int32_t high = stock::max ( static_cast < int32_t > ( stock::round ( height / stock::max ( width, 1.0f ) * static_cast < float > ( of.width ) ) ), 1 );

	if ( !of.on || of.order.shots.empty ( ) || high != of.height )
		stilling_drop ( of, paint.on );

	if ( !of.on || width <= 0.0f || height <= 0.0f )
		return false;

	of.height = high;
	of.order.finer = static_cast < float > ( of.width ) / ( width * graphics::canvas_scale ( paint ) );
	paint.still = &of.order;

	return true;

}

double workshop::stilling_left ( const still_session& of, int64_t now ) {

	int32_t gathered = graphics::developing_gathered ( of.order );

	if ( gathered <= 0 )
		return -1.0;

	return static_cast < double > ( now - of.began ) / 1000000000.0 * static_cast < double > ( of.order.samples - gathered ) / static_cast < double > ( gathered );

}

void workshop::stilling_tell ( const still_session& of, int64_t now, stock::writer& out ) {

	int32_t gathered = graphics::developing_gathered ( of.order );
	double left = stilling_left ( of, now );

	if ( gathered >= of.order.samples ) {

		out.add ( "Finished with " ).number ( gathered ).add ( " samples" );

		return;

	}

	out.number ( gathered ).add ( " of " ).number ( of.order.samples ).add ( " samples" );

	if ( left < 0.0 )
		return;

	if ( left < 90.0 )
		out.add ( ", " ).number ( static_cast < int32_t > ( left ) + 1 ).add ( " s left" );
	else
		out.add ( ", " ).number ( static_cast < int32_t > ( left / 60.0 + 0.5 ) ).add ( " min left" );

}