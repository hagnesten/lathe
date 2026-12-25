#include "play/captioning/captioning.h"
#include "content/packs/mounting/mounting.h"
#include "gui/game/subtitles/subtitles.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void play::captioning_load ( captioning_state& state, captioned_sound& one ) {

	os::file_facts facts;
	stock::list < uint8_t > bytes;
	stock::text why;
	bool loose = os::file_look ( one.path, facts ) == os::file_error::NONE;

	one.stamp = loose ? facts.modified : -1;
	one.size = loose ? facts.size : -1;
	one.made = sound::caption_file ( );

	if ( content::mounting_load ( one.path, bytes ) != os::file_error::NONE )
		return;

	if ( !sound::captions_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), one.made, why ) )
		state.problem = stock::writer ( ).add ( "the captions " ).add ( stock::path_name ( one.path ) ).add ( ": " ).add ( why ).take ( );

}

play::captioned_sound& play::captioning_find ( captioning_state& state, const stock::text& path ) {

	for ( captioned_sound& each : state.sounds ) {

		if ( !( each.path == path ) )
			continue;

		os::file_facts facts;
		bool due = state.now - each.looked >= CAPTIONING_LOOK;

		if ( due )
			each.looked = state.now;

		if ( due && os::file_look ( path, facts ) == os::file_error::NONE && ( facts.modified != each.stamp || facts.size != each.size ) )
			captioning_load ( state, each );

		return each;

	}

	captioned_sound made;

	made.path = path;
	made.looked = state.now;
	captioning_load ( state, made );
	state.sounds.push ( stock::move ( made ) );

	return state.sounds.back ( );

}

bool play::captioning_start ( captioning_state& state, const stock::text& sound, float speed ) {

	const captioned_sound& from = captioning_find ( state, sound::captions_beside ( sound ) );
	double pace = speed > 0.0f ? static_cast < double > ( speed ) : 1.0;

	for ( const sound::caption_line& line : from.made.lines ) {

		caption_due made;

		if ( state.due.count ( ) >= CAPTIONING_DUE_MOST )
			break;

		made.line = line;
		made.from = state.now + static_cast < double > ( line.start ) / pace;
		state.due.push ( stock::move ( made ) );

	}

	return !from.made.lines.empty ( );

}

void play::captioning_say ( captioning_state& state, const sound::caption_line& line ) {

	caption_due made;

	if ( line.key.empty ( ) || state.due.count ( ) >= CAPTIONING_DUE_MOST )
		return;

	made.line = line;
	made.from = state.now + static_cast < double > ( stock::max ( line.start, 0.0f ) );
	state.due.push ( stock::move ( made ) );

}

void play::captioning_show ( captioning_state& state, gui::stage& on ) {

	on.captioned.clear ( );

	for ( caption_due& each : state.due ) {

		if ( each.from > state.now )
			continue;

		stock::text words = gui::subtitles_words ( on, each.line.key, each.line.speaker, each.line.spoken );

		if ( each.line.seconds <= 0.0f )
			each.line.seconds = gui::subtitles_seconds ( words );

		if ( gui::subtitles_wanted ( on.captions, each.line.spoken ) )
			on.captioned.push ( stock::move ( words ) );

	}

}

void play::captioning_stopped ( captioning_state& state, gui::stage& on, double clock ) {

	if ( state.looked >= 0.0 )
		captioning_pass ( state, stock::clamp ( clock - state.looked, 0.0, CAPTIONING_STEP_MOST ) );

	state.looked = clock;
	captioning_show ( state, on );

}

void play::captioning_pass ( captioning_state& state, double seconds ) {

	if ( seconds > 0.0 )
		state.now += seconds;

	for ( int32_t i = state.due.count ( ) - 1; i >= 0; i-- ) {

		double stays = state.due [ i ].line.seconds > 0.0f ? static_cast < double > ( state.due [ i ].line.seconds ) : static_cast < double > ( CAPTIONS_SECONDS_MOST );

		if ( state.now >= state.due [ i ].from + stays )
			state.due.remove ( i );

	}

}