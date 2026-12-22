#include "play/conductor/conductor.h"
#include "content/packs/mounting/mounting.h"
#include "sound/mixing/desk/desk.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool play::conductor_load ( conductor& state, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;
	sound::score made;

	if ( content::mounting_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( "the file cannot be read" );

		return false;

	}

	if ( !sound::score_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made, why ) )
		return false;

	state.path = path;
	state.made = stock::move ( made );
	state.levels.clear ( );

	return true;

}

bool play::conductor_part ( conductor& state, sound::mixer& mixer, const stock::text& root, const stock::text& name, const char* at, stock::text& why ) {

	int32_t part = name.empty ( ) ? 0 : sound::score_find_part ( state.made, name );

	if ( part < 0 || part >= state.made.parts.count ( ) ) {

		why = stock::writer ( ).add ( "the score has no part " ).add ( name ).take ( );

		return false;

	}

	conductor_follow ( state, mixer, root, why );

	if ( state.next.part == part || ( state.now.part == part && state.next.part == CONDUCTOR_NONE ) )
		return true;

	conductor_cancel ( state, mixer );

	if ( state.now.part == part )
		return true;

	if ( state.now.part == CONDUCTOR_NONE )
		return conductor_begin ( state, mixer, root, part, conductor_when ( state, mixer, sound::score_align::NOW ), 0.0f, state.now, why );

	sound::score_way way = sound::score_find_way ( state.made, state.made.parts [ state.now.part ].name, name );

	if ( at && !conductor_align ( at, way.at ) ) {

		why = stock::writer ( ).add ( "a part starts now, beat, bar or end, not " ).add ( at ).take ( );

		return false;

	}

	int64_t when = conductor_when ( state, mixer, way.at );

	if ( !conductor_begin ( state, mixer, root, part, when, way.fade, state.next, why ) )
		return false;

	conductor_leave ( state, mixer, when, way.fade );

	return true;

}

bool play::conductor_begin ( conductor& state, sound::mixer& mixer, const stock::text& root, int32_t part, int64_t from, float fade, conductor_run& out, stock::text& why ) {

	const sound::score_part& made = state.made.parts [ part ];
	music_span span;
	sound::voice_settings how;

	span.seconds = sound::score_seconds ( made );
	span.looping = made.then.empty ( ) && !made.once;
	how.bus = state.bus;
	how.priority = MUSIC_PRIORITY;
	how.start_at = from;
	how.fade_in = static_cast < int32_t > ( fade * static_cast < float > ( mixer.settings.sample_rate ) );
	how.crossfade = true;
	out = conductor_run ( );

	for ( const sound::score_layer& each : made.layers ) {

		conductor_reel reel;

		how.volume = conductor_level_of ( state, part, each );

		music_track* track = music_begin ( state.reels, mixer, stock::path_is_absolute ( each.path ) ? each.path : stock::path_join ( root, each.path ), how, why, span );

		if ( !track ) {

			why = stock::writer ( ).add ( each.path ).add ( ": " ).add ( why ).take ( );

			for ( const conductor_reel& started : out.reels )
				mixer.stop ( started.voice );

			out = conductor_run ( );

			return false;

		}

		if ( out.reels.empty ( ) )
			out.frames = static_cast < double > ( track->source.loop_end ) * mixer.settings.sample_rate / track->source.sample_rate;

		reel.layer = each.name;
		reel.voice = track->voice;
		out.reels.push ( stock::move ( reel ) );

	}

	out.part = part;
	out.from = from;
	out.looping = span.looping;

	return true;

}

void play::conductor_leave ( conductor& state, sound::mixer& mixer, int64_t at, float fade ) {

	bool rings_out = !state.now.looping && !( fade > 0.0f ) && static_cast < double > ( at - state.now.from ) >= state.now.frames - 1.0;

	if ( rings_out )
		return;

	sound::mixer_moment moment ( mixer, at );
	float seconds = stock::max ( fade, static_cast < float > ( CONDUCTOR_CUT_SECONDS ) );

	for ( const conductor_reel& each : state.now.reels )
		mixer.stop ( each.voice, static_cast < int32_t > ( seconds * static_cast < float > ( mixer.settings.sample_rate ) ), fade > 0.0f );

}

void play::conductor_cancel ( conductor& state, sound::mixer& mixer ) {

	if ( state.next.part == CONDUCTOR_NONE )
		return;

	for ( const conductor_reel& each : state.next.reels )
		mixer.stop ( each.voice );

	for ( const conductor_reel& each : state.now.reels )
		mixer.forget ( each.voice );

	state.next = conductor_run ( );

}

void play::conductor_end ( conductor& state, sound::mixer& mixer, float seconds ) {

	conductor_cancel ( state, mixer );

	for ( const conductor_reel& each : state.now.reels )
		mixer.stop ( each.voice, static_cast < int32_t > ( seconds * static_cast < float > ( mixer.settings.sample_rate ) ) );

	state.now = conductor_run ( );

}

void play::conductor_layer ( conductor& state, sound::mixer& mixer, const stock::text& name, float decibels, float seconds, sound::score_align align ) {

	conductor_level* kept = nullptr;

	for ( conductor_level& each : state.levels )
		if ( each.layer == name )
			kept = &each;

	if ( !kept ) {

		state.levels.push ( conductor_level ( ) );
		kept = &state.levels.back ( );
		kept->layer = name;

	}

	kept->decibels = decibels;

	int64_t when = align == sound::score_align::NOW ? mixer.due : conductor_when ( state, mixer, align );
	sound::mixer_moment moment ( mixer, when );
	int32_t fade = static_cast < int32_t > ( stock::max ( seconds, static_cast < float > ( CONDUCTOR_CUT_SECONDS ) ) * static_cast < float > ( mixer.settings.sample_rate ) );

	const conductor_run* runs [ 2 ] = { &state.now, &state.next };

	for ( const conductor_run* run : runs ) {

		if ( run->part == CONDUCTOR_NONE )
			continue;

		const sound::score_part& part = state.made.parts [ run->part ];

		for ( int32_t i = 0; i < run->reels.count ( ); i++ )
			if ( run->reels [ i ].layer == name )
				mixer.set_volume ( run->reels [ i ].voice, conductor_level_of ( state, run->part, part.layers [ i ] ), fade );

	}

}

float play::conductor_level_of ( const conductor& state, int32_t part, const sound::score_layer& layer ) {

	float decibels = layer.decibels;

	for ( const conductor_level& each : state.levels )
		if ( each.layer == layer.name )
			decibels = each.decibels;

	return sound::desk_gain ( decibels ) * sound::desk_gain ( state.made.parts [ part ].decibels );

}

int64_t play::conductor_when ( const conductor& state, const sound::mixer& mixer, sound::score_align align ) {

	double rate = static_cast < double > ( mixer.settings.sample_rate );
	int64_t soonest = mixer.now ( ) + static_cast < int64_t > ( CONDUCTOR_LEAD_SECONDS * rate );

	if ( state.now.part == CONDUCTOR_NONE || align == sound::score_align::NOW )
		return soonest;

	double along = static_cast < double > ( stock::max ( soonest - state.now.from, static_cast < int64_t > ( 0 ) ) );
	double begun = state.now.looping ? stock::floor ( along / state.now.frames ) * state.now.frames : 0.0;
	double next = sound::score_next ( state.made.parts [ state.now.part ], ( along - begun ) / rate, align ) * rate;

	return stock::max ( soonest, state.now.from + static_cast < int64_t > ( stock::round ( begun + stock::min ( next, state.now.frames ) ) ) );

}

bool play::conductor_align ( const char* named, sound::score_align& out ) {

	for ( int32_t a = 0; a < SCORE_ALIGNS; a++ ) {

		if ( !stock::equal ( named, sound::score_aligns [ a ] ) )
			continue;

		out = static_cast < sound::score_align > ( a );

		return true;

	}

	return false;

}

sound::score_place play::conductor_find ( const conductor& state, const sound::mixer& mixer, int64_t frame ) {

	double along = static_cast < double > ( stock::max ( frame - state.now.from, static_cast < int64_t > ( 0 ) ) );

	if ( state.now.looping )
		along -= stock::floor ( along / state.now.frames ) * state.now.frames;

	return sound::score_find_place ( state.made.parts [ state.now.part ], along / mixer.settings.sample_rate );

}

play::conductor_place play::conductor_look ( const conductor& state, const sound::mixer& mixer ) {

	conductor_place out;

	if ( state.now.part == CONDUCTOR_NONE )
		return out;

	out.part = state.made.parts [ state.now.part ].name.get ( );
	out.at = conductor_find ( state, mixer, mixer.now ( ) );
	out.next_beat = conductor_when ( state, mixer, sound::score_align::BEAT );
	out.next_bar = conductor_when ( state, mixer, sound::score_align::BAR );

	return out;

}

void play::conductor_follow ( conductor& state, sound::mixer& mixer, const stock::text& root, stock::text& why ) {

	int64_t clock = mixer.now ( );

	music_reclaim ( state.reels );

	if ( state.next.part != CONDUCTOR_NONE && clock >= state.next.from ) {

		state.now = stock::move ( state.next );
		state.next = conductor_run ( );

	}

	if ( state.now.part == CONDUCTOR_NONE || state.now.looping || state.next.part != CONDUCTOR_NONE )
		return;

	const sound::score_part& part = state.made.parts [ state.now.part ];
	int64_t end = state.now.from + static_cast < int64_t > ( stock::round ( state.now.frames ) );

	if ( part.then.empty ( ) ) {

		if ( clock >= end )
			state.now = conductor_run ( );

		return;

	}

	if ( static_cast < double > ( end - clock ) > CONDUCTOR_AHEAD_SECONDS * mixer.settings.sample_rate )
		return;

	float fade = sound::score_find_way ( state.made, part.name, part.then ).fade;

	if ( conductor_begin ( state, mixer, root, sound::score_find_part ( state.made, part.then ), end, fade, state.next, why ) )
		conductor_leave ( state, mixer, end, fade );
	else
		state.now = conductor_run ( );

}

void play::conductor_stop ( conductor& state ) {

	music_stop ( state.reels );
	state.now = conductor_run ( );
	state.next = conductor_run ( );
	state.levels.clear ( );
	state.path = stock::text ( );
	state.made = sound::score ( );

}