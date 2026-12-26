#include "play/screening/screening.h"
#include "play/drawing/drawing.h"
#include "content/cooking/noting/noting.h"
#include "content/fetching/distant/distant.h"
#include "graphics/picturing/picturing.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"

play::screening_state::~screening_state ( ) {

	screening_stop ( *this );

}

void play::screening_add ( world::schedule& plan, screening_state* state ) {

	if ( world::schedule_find ( plan, SCREENING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( SCREENING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = screening_run;
	made.given = state;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

bool play::screening_read ( const world::world& in, world::entity one, lathe::film& cell, stock::text& file ) {

	const uint8_t* from = world::world_read ( in, one, in.types.film );
	world::store_handle handle;

	if ( !from )
		return false;

	stock::bytes_copy ( &cell, from, sizeof ( cell ) );
	stock::bytes_copy ( &handle, &cell.file, 8 );
	file = stock::text ( world::store_text ( in.data, handle ) );

	return !file.empty ( );

}

void play::screening_run ( world::system_context& context ) {

	world::world& in = *context.in;

	if ( in.types.film < 0 || !context.record || !context.record->given )
		return;

	screening_state& state = *static_cast < screening_state* > ( context.record->given );
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = 0.0;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	world::query_add ( all, in.types.film, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::film one;
			stock::text file;

			if ( !screening_read ( in, chunk.ids [ r ], one, file ) )
				continue;

			screening_step ( one, step, screening_look ( state, file ).length );
			stock::bytes_copy ( world::world_write ( in, chunk.ids [ r ], in.types.film ), &one, sizeof ( one ) );

		}

	}

}

void play::screening_step ( lathe::film& one, double step, double length ) {

	one.length = length;

	if ( !stock::is_finite ( static_cast < float > ( one.time ) ) || one.time < 0.0 )
		one.time = 0.0;

	if ( !one.playing || !( length > 0.0 ) )
		return;

	if ( one.time < length )
		one.ended = false;

	one.time += step * static_cast < double > ( hearing_speed ( one.speed ) );

	if ( one.time < length )
		return;

	one.ended = !one.loop;
	one.playing = one.loop;
	one.time = one.loop ? one.time - stock::floor ( one.time / length ) * length : length;

}

stock::text play::screening_full ( const screening_state& state, const stock::text& path ) {

	return content::web_is ( path ) ? path : stock::path_join ( state.root, path );

}

void play::screening_open ( screening_file& to, const stock::text& full, const stock::atomic < int32_t >* stop ) {

	films::reader from;

	to.fine = films::reader_open ( from, full, 0.0, to.why, true, stop );
	to.length = to.fine ? from.length : 0.0;
	to.channels = from.channels;
	to.unheard = from.unheard;
	to.width = from.shape.width;
	to.height = from.shape.height;

}

void play::screening_open_away ( void* given ) {

	screening_opening& of = *static_cast < screening_opening* > ( given );

	screening_open ( of.found, of.full, &of.stop );
	of.done.store ( 1 );

}

bool play::screening_opened ( screening_state& state, screening_file& to ) {

	for ( int32_t i = 0; i < state.openings.count ( ); i++ ) {

		screening_opening* one = state.openings [ i ];

		if ( !( one->found.path == to.path ) )
			continue;

		if ( one->done.load ( ) == 0 )
			return false;

		one->thread.join ( );
		to = stock::move ( one->found );
		stock::destroy ( one );
		state.openings.remove ( i );

		return true;

	}

	screening_opening* made = stock::create < screening_opening > ( stock::memory_tag::ASSETS );

	made->full = to.path;
	made->found.path = to.path;

	if ( made->thread.start ( screening_open_away, made, os::thread_settings { .name = "film opening" } ) ) {

		state.openings.push ( made );

		return false;

	}

	stock::destroy ( made );
	to.waiting = false;
	to.why = stock::text ( "no thread could be started to open it" );

	return true;

}

const play::screening_file& play::screening_look ( screening_state& state, const stock::text& path ) {

	screening_file* found = nullptr;

	for ( screening_file& one : state.files )
		if ( one.path == path )
			found = &one;

	if ( found && !found->waiting )
		return *found;

	if ( !found ) {

		state.files.push ( screening_file ( ) );
		found = &state.files.back ( );
		found->path = path;
		found->waiting = content::web_is ( path );

	}

	if ( !found->waiting )
		screening_open ( *found, screening_full ( state, path ), nullptr );
	else if ( !screening_opened ( state, *found ) )
		return *found;

	if ( found->fine )
		return *found;

	state.problem = stock::writer ( ).add ( "the film " ).add ( path ).add ( " cannot play: " ).add ( found->why ).take ( );
	content::noting_add ( content::noted_file { .path = screening_full ( state, path ), .kind = content::asset_kind::FILM, .how = content::noted_how::FAILED, .words = found->why } );

	return *found;

}

void play::screening_show ( screening_state& state, world::world& in, graphics::canvas& paint ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.film < 0 )
		return;

	screening_show_begin ( state, paint );

	while ( world::query_each ( in, in.types.film, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::film one;
			stock::text file;
			world::store_handle handle;

			if ( !screening_read ( in, chunk.ids [ r ], one, file ) )
				continue;

			stock::bytes_copy ( &handle, &one.screen, 8 );

			stock::text name ( world::store_text ( in.data, handle ) );

			screening_show_one ( state, file, name.empty ( ) ? file : name, one, paint );

		}

	}

	screening_show_end ( state, paint );

}

void play::screening_show_begin ( screening_state& state, const graphics::canvas& paint ) {

	if ( !( state.root == paint.content_root ) ) {

		screening_stop ( state );
		state.root = paint.content_root;

	}

	state.round++;

}

void play::screening_show_end ( screening_state& state, graphics::canvas& paint ) {

	for ( const screening_screen& one : state.screens )
		if ( one.sent && one.seen == state.round )
			graphics::pictures_owner_show ( paint.pictures, one.name );

	for ( int32_t i = state.screens.count ( ) - 1; i >= 0; i-- ) {

		if ( state.round - state.screens [ i ].seen < SCREENING_IDLE )
			continue;

		stock::destroy ( state.screens [ i ].roll );
		state.screens.remove ( i );

	}

	content::distant_sweep ( os::clock_now ( ) );

}

stock::text play::screening_key ( const graphics::canvas& paint, const stock::text& name ) {

	return stock::writer ( ).add ( "full:" ).add ( stock::path_join ( paint.content_root, name ) ).take ( );

}

void play::screening_show_one ( screening_state& state, const stock::text& path, const stock::text& name, const lathe::film& one, graphics::canvas& paint ) {

	screening_screen* screen = nullptr;

	for ( screening_screen& each : state.screens )
		if ( each.name == name )
			screen = &each;

	if ( !screen ) {

		state.screens.push ( screening_screen ( ) );
		screen = &state.screens.back ( );
		screen->name = name;

	}

	int64_t end = paint.pictures.patient ? os::clock_now ( ) + ROLLING_PATIENCE : 0;

	while ( screening_look ( state, path ).waiting && os::clock_now ( ) < end )
		os::clock_rest ( SCREENING_REST );

	if ( screen->seen == state.round || !screening_look ( state, path ).fine )
		return;

	if ( !( screen->path == path ) ) {

		stock::text why;

		stock::destroy ( screen->roll );
		screen->roll = stock::create < films::roll > ( stock::memory_tag::ASSETS );
		screen->path = path;
		screen->shown = -1;
		screen->sent = false;
		screen->made = -1;
		screen->view = films::roll_view ( );
		screen->roll->levels = true;

		if ( !films::rolling_start ( *screen->roll, screening_full ( state, path ), 0.0, why ) ) {

			state.problem = why;
			stock::destroy ( screen->roll );
			screen->roll = nullptr;

		}

	}

	screen->seen = state.round;
	screen->own = graphics::pictures_owner_name ( paint.pictures, name );

	if ( !screen->roll )
		return;

	stock::text key = screening_key ( paint, screen->own );
	int64_t patience = paint.pictures.patient ? ROLLING_PATIENCE : screen->shown < 0 ? ROLLING_FIRST_WAIT : 0;

	if ( !screening_watched ( *screen, paint, key ) )
		return;

	if ( films::reader_tiled ( screen->roll->from ) )
		screening_look_at ( *screen, paint, key );

	const films::roll_frame* frame = films::rolling_show ( *screen->roll, one.time, one.loop, patience );

	if ( !frame )
		return;

	if ( films::reader_tiled ( screen->roll->from ) )
		return screening_show_part ( state, *screen, *frame, paint, key );

	if ( frame->which != screen->shown )
		screen->version = screening_version ( *screen, paint );

	bool solid = paint.meshes_tried && graphics::picturing_live_wanted ( paint.meshes, stock::name ( screen->own.get ( ) ), screen->version );

	if ( frame->which == screen->shown && screen->sent && !solid && paint.pictures.places.has ( key ) )
		return;

	screen->shown = frame->which;
	screen->sent = graphics::canvas_live ( paint, key, screen->own, screen->roll->from.shape.width, screen->roll->from.shape.height, frame->levels, screen->version );
	state.shown++;

	const int32_t* at = paint.pictures.places.find ( key );

	screen->touched = at ? paint.pictures.slots [ *at ].used : -1;

}

void play::screening_look_at ( screening_screen& screen, graphics::canvas& paint, const stock::text& key ) {

	graphics::picture_sight sight = graphics::canvas_sight ( paint, key, screen.own );
	const films::frame_shape& shape = screen.roll->from.shape;

	if ( graphics::sights_seen ( sight ) ) {

		screen.view.left = sight.left;
		screen.view.top = sight.top;
		screen.view.right = sight.right;
		screen.view.bottom = sight.bottom;
		screen.view.across = stock::max ( static_cast < double > ( sight.across ), static_cast < double > ( sight.down ) * shape.width / shape.height );

	} else if ( paint.pictures.patient ) {

		screen.view = films::roll_view { .across = ROLLING_PATIENT };

	}

	films::rolling_look ( *screen.roll, screen.view );

}

uint64_t play::screening_version ( const screening_screen& screen, graphics::canvas& paint ) {

	paint.pictures.live_version = stock::max ( paint.pictures.live_version, screen.version ) + 1;

	return paint.pictures.live_version;

}

void play::screening_show_part ( screening_state& state, screening_screen& screen, const films::roll_frame& frame, graphics::canvas& paint, const stock::text& key ) {

	films::frame_shape whole = films::frame_level ( screen.roll->from.shape, frame.part.level );
	stock::list < films::roll_piece > filled;
	stock::list < graphics::live_piece > pieces;
	bool sharp = films::rolling_fill ( *screen.roll, frame, filled );
	int32_t levels = sharp ? frame.levels.count ( ) : 1;

	if ( frame.made == screen.made && filled.empty ( ) && screen.sent && paint.pictures.places.has ( key ) && !( paint.meshes_tried && graphics::picturing_live_wanted ( paint.meshes, stock::name ( screen.own.get ( ) ), screen.version ) ) )
		return;

	if ( sharp ) {

		for ( films::roll_piece& one : filled )
			pieces.push ( graphics::live_piece { one.x, one.y, one.width, one.height, stock::move ( one.levels ) } );

		pieces.push ( graphics::live_piece { frame.part.left * PRESSING_TILE, frame.part.top * PRESSING_TILE, frame.width, frame.height, frame.levels } );

	} else {

		graphics::live_piece small;

		whole.width = frame.small_width;
		whole.height = frame.small_height;
		small.width = frame.small_width;
		small.height = frame.small_height;
		small.levels.push ( frame.small );
		pieces.push ( stock::move ( small ) );

	}

	screen.version = screening_version ( screen, paint );
	screen.shown = frame.which;
	screen.made = sharp ? frame.made : -1;
	screen.sent = graphics::canvas_live_pieces ( paint, key, screen.own, whole.width, whole.height, levels, stock::move ( pieces ), screen.version );
	state.shown++;

	const int32_t* at = paint.pictures.places.find ( key );

	screen.touched = at ? paint.pictures.slots [ *at ].used : -1;

}

bool play::screening_watched ( screening_screen& screen, graphics::canvas& paint, const stock::text& key ) {

	const int32_t* at = paint.pictures.places.find ( key );
	bool flat = at && paint.pictures.slots [ *at ].used != screen.touched;
	bool solid = paint.meshes_tried && graphics::picturing_used ( paint.meshes, stock::name ( screen.own.get ( ) ) );

	screen.unwatched = flat || solid || !at || !screen.sent ? 0 : screen.unwatched + 1;

	return screen.unwatched < SCREENING_UNWATCHED;

}

void play::screening_hear ( screening_state& state, hearing_state& hearing, world::world& in ) {

	world::query_walk walk;
	world::query_chunk chunk;

	screening_hear_begin ( state );

	while ( in.types.film >= 0 && hearing.mixer.started ( ) && world::query_each ( in, in.types.film, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::film one;
			stock::text file;

			if ( screening_read ( in, chunk.ids [ r ], one, file ) && screening_look ( state, file ).channels > 0 )
				screening_hear_one ( state, hearing, in, chunk.ids [ r ], one, file );

		}

	}

	screening_hear_end ( state, hearing );

}

void play::screening_hear_begin ( screening_state& state ) {

	for ( screening_voice& one : state.voices )
		one.seen = false;

}

void play::screening_hear_end ( screening_state& state, hearing_state& hearing ) {

	for ( int32_t i = state.voices.count ( ) - 1; i >= 0; i-- ) {

		if ( state.voices [ i ].seen )
			continue;

		screening_voice_drop ( state.voices [ i ], hearing );
		state.voices.remove ( i );

	}

	music_reclaim ( state.sounds );

}

void play::screening_hear_one ( screening_state& state, hearing_state& hearing, world::world& in, world::entity one, const lathe::film& cell, const stock::text& path ) {

	hearing_way way;
	float volume = stock::clamp ( cell.volume, 0.0f, 4.0f );
	world::store_handle routed;

	stock::bytes_copy ( &routed, &cell.bus, 8 );
	way.gain = 1.0f;

	if ( in.types.sound_3d >= 0 && world::world_has ( in, one, in.types.sound_3d ) && !hearing.listeners.empty ( ) ) {

		lathe::sound_3d shaped;
		world::placed_transform placed = drawing_place ( in, one );
		hearing_way best;

		stock::bytes_copy ( &shaped, world::world_read ( in, one, in.types.sound_3d ), sizeof ( shaped ) );

		for ( const listener& ear : hearing.listeners ) {

			hearing_way here = hearing_shape ( ear, hearing.around, shaped, placed.position, placed.rotation, motion ( ) );

			if ( here.gain >= best.gain )
				best = here;

		}

		way = best;
		volume *= stock::clamp ( shaped.volume, 0.0f, 4.0f );

	}

	screening_hear_as ( state, hearing, world::scene_key ( in, one ), cell, path, way, volume, hearing_bus ( hearing, world::store_text ( in.data, routed ) ) );

}

void play::screening_hear_as ( screening_state& state, hearing_state& hearing, uint64_t key, const lathe::film& cell, const stock::text& path, const hearing_way& way, float volume, int32_t bus ) {

	screening_voice* voice = nullptr;

	for ( screening_voice& each : state.voices )
		if ( each.key == key )
			voice = &each;

	if ( voice && !( voice->path == path ) )
		screening_voice_drop ( *voice, hearing );

	if ( !voice ) {

		if ( !cell.playing )
			return;

		state.voices.push ( screening_voice ( ) );
		voice = &state.voices.back ( );
		voice->key = key;

	}

	voice->seen = true;

	if ( !voice->track && cell.playing && ( voice->length == 0 || cell.time * voice->rate < static_cast < double > ( voice->length ) ) ) {

		sound::voice_settings how;
		music_span span;
		stock::text why;

		how.volume = volume * way.gain;
		how.speed = hearing_speed ( cell.speed );
		how.bus = bus;
		how.priority = MUSIC_PRIORITY;
		how.fade_in = SCREENING_FADE;
		how.placed = way.toward.x != 0.0f || way.toward.y != 0.0f || way.toward.z != 0.0f;
		how.toward = way.toward;
		span.looping = false;
		voice->path = path;
		voice->paused = false;
		voice->settling = 0;
		voice->track = music_begin ( state.sounds, hearing.mixer, screening_full ( state, path ), how, why, span );

		if ( !voice->track ) {

			state.problem = stock::writer ( ).add ( "the sound of " ).add ( path ).add ( " cannot play: " ).add ( why ).take ( );
			return;

		}

		voice->rate = voice->track->source.sample_rate;
		voice->length = voice->track->source.frames;

	}

	if ( voice->track && cell.ended )
		screening_voice_drop ( *voice, hearing );

	if ( voice->track )
		screening_voice_follow ( state, *voice, hearing, cell, way, volume );

}

void play::screening_voice_follow ( screening_state& state, screening_voice& voice, hearing_state& hearing, const lathe::film& cell, const hearing_way& way, float volume ) {

	sound::voice_id which = voice.track->voice;
	int64_t wanted = static_cast < int64_t > ( cell.time * voice.rate );

	if ( !hearing.mixer.playing ( which ) ) {

		voice.track = nullptr;

		return;

	}

	if ( voice.paused == cell.playing ) {

		voice.paused = !cell.playing;

		if ( voice.paused )
			hearing.mixer.pause ( which, SCREENING_FADE );
		else
			hearing.mixer.resume ( which, SCREENING_FADE );

	}

	hearing.mixer.set_volume ( which, volume * way.gain, HEARING_GLIDE );
	hearing.mixer.set_speed ( which, hearing_speed ( cell.speed ) );

	if ( way.toward.x != 0.0f || way.toward.y != 0.0f || way.toward.z != 0.0f )
		hearing.mixer.set_place ( which, way.toward );

	voice.settling = stock::max ( voice.settling - 1, 0 );

	int64_t at = hearing.mixer.position ( which );
	double drift = static_cast < double > ( at - wanted ) / voice.rate;

	if ( voice.settling > 0 || at < 0 || wanted >= voice.length || stock::abs ( drift ) < SCREENING_DRIFT )
		return;

	hearing.mixer.seek ( which, wanted );
	voice.settling = SCREENING_SETTLE;
	state.seeks++;

}

void play::screening_voice_drop ( screening_voice& voice, hearing_state& hearing ) {

	if ( voice.track )
		music_leave ( *voice.track, hearing.mixer, SCREENING_FADE );

	voice.track = nullptr;
	voice.length = 0;

}

bool play::screening_reload ( screening_state& state, const stock::text& full ) {

	stock::text wanted = stock::path_normalize ( full );
	bool found = false;

	for ( int32_t i = state.files.count ( ) - 1; i >= 0; i-- ) {

		stock::text path = state.files [ i ].path;

		if ( !( stock::path_normalize ( stock::path_join ( state.root, path ) ) == wanted ) )
			continue;

		found = true;
		state.files.remove ( i );

		for ( screening_screen& one : state.screens )
			if ( one.path == path )
				one.path = stock::text ( );

		for ( screening_voice& one : state.voices )
			if ( one.path == path )
				one.path = stock::text ( );

	}

	return found;

}

void play::screening_hush ( screening_state& state ) {

	state.voices.clear ( );
	music_stop ( state.sounds );

}

void play::screening_stop ( screening_state& state ) {

	for ( screening_screen& one : state.screens )
		stock::destroy ( one.roll );

	for ( screening_opening* one : state.openings ) {

		one->stop.store ( 1 );
		one->thread.join ( );
		stock::destroy ( one );

	}

	state.openings.clear ( );
	state.screens.clear ( );
	state.files.clear ( );
	screening_hush ( state );
	content::distant_sweep ( os::clock_now ( ) + DISTANT_IDLE );

}