#include "play/photos/photos.h"
#include "gpu/device/device.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/picture/picture.h"
#include "play/saving/saving.h"
#include "play/session/session.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

play::photo_state::~photo_state ( ) {

	writing.thread.join ( );

}

bool play::photos_hear ( void* given, const lathe::photo_request* request, lathe::photo_facts* out ) {

	play_state& state = *static_cast < play_state* > ( given );
	photo_state& of = state.photos;
	os::lock_hold hold ( of.guard );

	if ( out ) {

		out->file = of.file.get ( );
		out->problem = of.problem.get ( );
		out->waiting = of.asks.count ( ) + ( of.held ? 1 : 0 ) + ( of.writing.busy ? 1 : 0 );
		out->taken = of.taken;
		out->drawing = of.drawing;

	}

	if ( !request )
		return !of.folder.empty ( );

	if ( of.folder.empty ( ) || of.repeating || of.asks.count ( ) >= PHOTOS_ASKS_MOST )
		return false;

	photo_ask made;

	made.name = stock::text ( request->name ? request->name : "" );
	made.width = request->width;
	made.height = request->height;

	if ( !made.name.empty ( ) && !saving_slot ( made.name ) )
		return false;

	bool sized = made.width != 0 || made.height != 0;

	if ( sized && ( made.width < PICTURE_LEAST || made.height < PICTURE_LEAST || made.width > PICTURE_MOST || made.height > PICTURE_MOST ) )
		return false;

	of.asks.push ( stock::move ( made ) );

	return true;

}

bool play::photos_next ( photo_state& of ) {

	os::lock_hold hold ( of.guard );

	if ( of.held || of.writing.busy || of.asks.empty ( ) )
		return of.held;

	of.now = stock::move ( of.asks [ 0 ] );
	of.asks.remove ( 0 );
	of.held = true;

	return true;

}

bool play::photos_begin ( photo_state& of ) {

	of.drawing = !of.snap.pending && photos_next ( of ) && of.now.width == 0;

	return of.drawing;

}

void play::photos_shown ( photo_state& of, graphics::canvas& paint, gpu::commands list ) {

	if ( !of.drawing || graphics::snapping_draw ( of.snap, paint, list ) )
		return;

	of.now.width = stock::clamp ( paint.width, PICTURE_LEAST, PICTURE_MOST );
	of.now.height = stock::clamp ( paint.height, PICTURE_LEAST, PICTURE_MOST );

}

void play::photos_sent ( photo_state& of, uint64_t ticket ) {

	if ( of.drawing )
		of.snap.ticket = ticket;

	of.drawing = false;

}

void play::photos_settle ( play_state& state, bool live ) {

	photo_state& of = state.photos;
	gpu::device on = gpu::device_now ( );
	stock::list < uint8_t > pixels;
	stock::text why;

	photos_collect ( state, false );

	if ( !state.playing || !state.in || of.writing.busy )
		return;

	if ( of.snap.pending ) {

		if ( graphics::snapping_take ( of.snap, on, pixels ) && !photos_write ( of, stock::move ( pixels ), of.snap.width, of.snap.height ) )
			photos_fail ( state, stock::text ( "the photo could not be written" ) );

		return;

	}

	if ( gpu::device_valid ( on ) && gpu::device_only ( )->in_frame )
		return;

	if ( ( !live && !photos_next ( of ) ) || !of.held )
		return;

	if ( of.now.width == 0 ) {

		if ( live )
			return;

		of.now.width = PHOTOS_WIDTH;
		of.now.height = PHOTOS_HEIGHT;

	}

	of.drawing = true;
	of.repeating = true;

	bool drawn = play_picture ( state, of.now.width, of.now.height, pixels, why );

	of.drawing = false;
	of.repeating = false;

	if ( !drawn )
		photos_fail ( state, why );
	else if ( !photos_write ( of, stock::move ( pixels ), of.now.width, of.now.height ) )
		photos_fail ( state, stock::text ( "the photo could not be written" ) );

}

void play::photos_finish ( play_state& state ) {

	photo_state& of = state.photos;

	for ( int32_t i = 0; i <= PHOTOS_ASKS_MOST && ( of.held || !of.asks.empty ( ) ); i++ ) {

		photos_settle ( state, false );
		photos_collect ( state, true );

	}

	photos_collect ( state, true );

}

void play::photos_leave ( play_state& state, gpu::device on ) {

	photo_state& of = state.photos;
	stock::list < uint8_t > pixels;

	photos_collect ( state, true );

	if ( graphics::snapping_take ( of.snap, on, pixels, true ) )
		photos_write ( of, stock::move ( pixels ), of.snap.width, of.snap.height );

	photos_collect ( state, true );
	graphics::snapping_drop ( of.snap, on );

}

void play::photos_forget ( photo_state& of ) {

	os::lock_hold hold ( of.guard );

	of.asks.clear ( );
	of.held = false;
	of.drawing = false;

}

stock::text play::photos_path ( photo_state& of, const stock::text& name ) {

	if ( !name.empty ( ) )
		return stock::path_join ( of.folder, stock::writer ( ).add ( name ).add ( ".png" ).get ( ) );

	stock::text path;

	while ( of.number < PHOTOS_NUMBER_MOST ) {

		path = stock::path_join ( of.folder, stock::writer ( ).add ( PHOTOS_NAME ).number ( ++of.number ).add ( ".png" ).get ( ) );

		if ( !os::file_exists ( path ) )
			return path;

	}

	return path;

}

bool play::photos_write ( photo_state& of, stock::list < uint8_t >&& pixels, int32_t width, int32_t height ) {

	os::thread_settings how;
	photo_writing& to = of.writing;

	how.name = "lathe photo";
	how.priority = os::thread_priority::LOW;
	to.pixels = stock::move ( pixels );
	to.width = width;
	to.height = height;
	to.folder = of.folder;
	to.path = photos_path ( of, of.now.name );
	to.problem = stock::text ( );
	to.done.store ( 0 );
	of.held = false;
	to.busy = to.thread.start ( photos_work, &to, how );

	return to.busy;

}

void play::photos_work ( void* given ) {

	photo_writing& to = *static_cast < photo_writing* > ( given );
	stock::list < uint8_t > bytes;

	if ( !os::folder_ready ( to.folder ) || !picture_png ( to.pixels, to.width, to.height, bytes ) || os::file_replace ( to.path, bytes ) != os::file_error::NONE )
		to.problem = stock::writer ( ).add ( "the photo " ).add ( to.path ).add ( " could not be written" ).take ( );

	to.done.store ( 1 );

}

void play::photos_collect ( play_state& state, bool wait ) {

	photo_state& of = state.photos;

	if ( !of.writing.busy || ( !wait && of.writing.done.load ( ) == 0 ) )
		return;

	of.writing.thread.join ( );
	of.writing.busy = false;
	of.writing.pixels = stock::list < uint8_t > ( );

	if ( !of.writing.problem.empty ( ) ) {

		photos_fail ( state, of.writing.problem );

		return;

	}

	of.file = of.writing.path;
	of.problem = stock::text ( );
	of.taken++;

}

void play::photos_fail ( play_state& state, const stock::text& why ) {

	state.photos.held = false;
	state.photos.problem = why;

	if ( state.in )
		telling_wrong ( state.telling, *state.in, why );

}