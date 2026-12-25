#include "workshop/trying/trying.h"
#include "workshop/browsing/browsing.h"
#include "workshop/rigging/rigging.h"
#include "sound/formats/wav/wav.h"
#include "sound/saying/sentence/sentence.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::trying_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "sound_try",
			.title = "Play sound",
			.description = "Plays a sound file, sound set or tone in the editor, without playing the game. One plays at a time.",
			.keywords = "sound listen hear preview audition",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = trying_play,
			.arguments = {
				{ .name = "path", .tip = "The sound's file in the game's folder", .required = true },
				{ .name = "loop", .tip = "true goes around its loop, or the whole sound without one, until it is stopped" }
			}
		},
		{
			.name = "sound_say",
			.title = "Read text aloud",
			.description = "Reads English text aloud in the editor with the voice games get from sounds.say, or writes it to a WAV file in the game's folder.",
			.keywords = "sound voice speech speak talk read narrate",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = trying_say,
			.arguments = {
				{ .name = "words", .tip = "The text to read, up to 2,000 letters", .required = true },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast it is read; 1 is a calm pace", .fallback = "1", .least = 0.4, .most = 4.0 },
				{ .name = "pitch", .kind = argument_kind::NUMBER, .tip = "How high the voice is; 1 is the voice as it comes", .fallback = "1", .least = 0.5, .most = 2.0 },
				{ .name = "out", .tip = "A new WAV file to write instead of playing it" }
			}
		},
		{
			.name = "sound_try_stop",
			.title = "Stop sound",
			.description = "Stops the sound that plays in the editor.",
			.keywords = "sound listen quiet",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = trying_stop
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::trying_play ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.trying || !at.play ) {

		out.message = stock::text ( "there is no sound here" );

		return false;

	}

	trying_state& state = *at.trying;

	sound::voice_settings how;

	how.looping = stock::equal ( given.get ( "loop" ), "true" );

	if ( !trying_open ( state, browsing_root ( *at.game ), at.play->aloud ) || !play::hearing_once ( state.hearing, play::hearing_named ( given.get ( "path" ) ), how ) ) {

		out.message = state.hearing.problem;

		return false;

	}

	state.path = stock::text ( given.get ( "path" ) );
	state.ticked = state.sounded = os::clock_now ( );
	out.message = stock::writer ( ).add ( "playing " ).add ( state.path ).take ( );

	return true;

}

bool workshop::trying_say ( action_context& at, const action_values& given, action_result& out ) {

	lathe::sound_request wish;
	stock::text path = stock::text ( given.get ( "out" ) );

	wish.act = lathe::sound_act::SAY;
	wish.name = given.get ( "words" );
	wish.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );
	wish.pitch = static_cast < float > ( rigging_number ( given, "pitch", 1.0 ) );

	if ( !path.empty ( ) )
		return trying_say_file ( *at.game, wish, path, out );

	if ( !at.trying || !at.play ) {

		out.message = stock::text ( "there is no sound here; give out to write a file" );

		return false;

	}

	trying_state& state = *at.trying;

	if ( !trying_open ( state, browsing_root ( *at.game ), at.play->aloud ) ) {

		out.message = state.hearing.problem;

		return false;

	}

	if ( !play::hearing_say ( state.hearing, wish ) ) {

		out.message = stock::text ( "that text has no words to read, or is too long" );

		return false;

	}

	state.ticked = state.sounded = os::clock_now ( );
	out.message = stock::text ( "reading aloud" );

	return true;

}

bool workshop::trying_say_file ( const project& game, const lathe::sound_request& wish, const stock::text& named, action_result& out ) {

	stock::text path = named.ends ( ".wav" ) ? named : stock::writer ( ).add ( named ).add ( ".wav" ).take ( );
	stock::text full = browsing_place ( game, path );
	stock::list < uint8_t > bytes;
	sound::say_settings how;
	sound::clip made;

	if ( os::file_exists ( full ) ) {

		out.message = stock::writer ( ).add ( "there is already a file " ).add ( path ).take ( );

		return false;

	}

	how.speed = wish.speed;
	how.voice.pitch *= wish.pitch;

	if ( !sound::say ( stock::text ( wish.name ), how, made ) || !sound::wav_write ( made, sound::wav_kind::PCM_16, bytes ) ) {

		out.message = stock::text ( "that text has no words to read, or is too long" );

		return false;

	}

	os::folder_create ( stock::path_parent ( full ) );

	if ( os::file_replace ( full, bytes.data ( ), bytes.count ( ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	out.value = path;
	out.message = stock::writer ( ).add ( "made " ).add ( path ).take ( );

	return true;

}

bool workshop::trying_stop ( action_context& at, const action_values&, action_result& out ) {

	if ( at.trying )
		play::hearing_stop ( at.trying->hearing );

	out.message = stock::text ( "stopped" );

	return true;

}

bool workshop::trying_open ( trying_state& state, const stock::text& root, bool aloud ) {

	play::hearing_stop ( state.hearing );
	state.path = stock::text ( );
	state.hearing.root = root;
	state.hearing.problem = stock::text ( );

	return play::hearing_start ( state.hearing, aloud );

}

bool workshop::trying_plays ( const trying_state& state, const stock::text& path ) {

	return state.hearing.mixer.started ( ) && state.path == path && state.hearing.mixer.counts ( ).playing > 0;

}

double workshop::trying_second ( trying_state& state ) {

	int64_t frame = state.hearing.mixer.position ( state.hearing.latest );
	const sound::clip* source = frame < 0 ? nullptr : play::hearing_clip_of ( state.hearing, state.path );

	return source ? static_cast < double > ( frame ) / source->sample_rate : -1.0;

}

void workshop::trying_follow ( trying_state& state, bool game ) {

	if ( !state.hearing.mixer.started ( ) )
		return;

	int64_t now = os::clock_now ( );
	double seconds = static_cast < double > ( now - state.ticked ) / 1.0e9;

	state.ticked = now;
	play::hearing_tend ( state.hearing, seconds );

	if ( state.hearing.mixer.counts ( ).playing > 0 )
		state.sounded = now;

	if ( game || now - state.sounded > TRYING_QUIET )
		play::hearing_stop ( state.hearing );

}