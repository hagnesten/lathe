#include "tests/microphone_tests/microphone_tests.h"
#include "play/hearing/hearing.h"
#include "sound/formats/wav/wav.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::microphone_say ( play::microphone& one, int32_t count, int32_t channels, float level, double hertz, double& phase ) {

	stock::list < float > frames;

	frames.resize ( count * channels );

	for ( int32_t i = 0; i < count; i++ ) {

		float value = level * static_cast < float > ( stock::sin ( phase ) );

		for ( int32_t c = 0; c < channels; c++ )
			frames [ i * channels + c ] = value;

		phase += stock::pi * 2.0 * hertz / one.sample_rate;

	}

	play::microphone_take ( &one, frames.data ( ), count, channels );

}

void tests::microphone_keeps_the_last_seconds ( check& report ) {

	play::microphone one;
	sound::mixer mixer;
	stock::text why;
	double phase = 0.0;

	report.expect ( mixer.start ( sound::mixer_settings ( ) ) && play::microphone_ready ( one, 2, 48000, 1.0f, why ), "a stereo microphone is made ready to keep one second" );

	for ( int32_t i = 0; i < 100; i++ )
		microphone_say ( one, 480, 2, 0.5f, 1000.0, phase );

	lathe::microphone_facts facts = play::microphone_look ( one );

	report.expect ( facts.open && facts.channels == 2 && facts.sample_rate == 48000 && facts.frames == 48000, "it has heard one second" );
	report.close ( facts.level, 0.353553, 0.0005, "a sine of half height has a level of half the root of a half" );
	report.close ( facts.peak, 0.5, 1e-6, "and a peak of a half" );
	report.close ( play::microphone_look ( one ).peak, 0.0, 0.0, "the peak starts over once it was looked at" );

	stock::list < float > heard;

	heard.resize ( 60000 );
	report.same ( play::microphone_read ( one, heard.data ( ), 30000 ), 30000, "reading takes as much as it is given room for" );
	report.same ( play::microphone_read ( one, heard.data ( ), 60000 ), 18000, "then what is left" );
	report.same ( play::microphone_read ( one, heard.data ( ), 60000 ), 0, "and nothing twice" );

	const float counting [ 6 ] = { 0.25f, 0.75f, 0.5f, -0.5f, 1.0f, 0.0f };

	play::microphone_take ( &one, counting, 3, 2 );
	report.expect ( play::microphone_read ( one, heard.data ( ), 60000 ) == 3 && heard [ 0 ] == 0.5f && heard [ 1 ] == 0.0f && heard [ 2 ] == 0.5f, "what is read is the middle of its channels" );

	sound::clip made;

	report.expect ( play::microphone_copy ( one, made ) && made.frames == 48000 && made.channels == 2, "a recording holds the last second" );
	report.expect ( made.plane ( 0 ) [ 47997 ] == 0.25f && made.plane ( 1 ) [ 47999 ] == 0.0f && made.plane ( 0 ) [ 47999 ] == 1.0f, "ending with what was heard last, each channel on its own" );
	report.close ( made.plane ( 0 ) [ 9 ], 0.5, 1e-6, "and starting three frames later than it did: a quarter wave of 1 kHz is 12 frames" );
	report.expect ( play::microphone_play ( one, mixer, 1.0f, MIXER_MASTER, why ) && one.takes.count ( ) == 1, "it plays back through the mixer" );
	play::microphone_close ( one, mixer );
	report.expect ( !play::microphone_look ( one ).open && play::microphone_copy ( one, made ), "closed, it hears nothing more and still has its recording" );
	mixer.finish ( );
	play::microphone_reclaim ( one );
	report.expect ( one.takes.empty ( ) && one.past.empty ( ), "and nothing is held once the mixer lets go" );

}

void tests::microphone_is_heard_through_a_drifting_clock ( check& report ) {

	play::microphone one;
	sound::mixer mixer;
	sound::mixer_settings settings;
	stock::text why;
	double phase = 0.0;
	double owed = 0.0;
	double energy = 0.0;
	float least = 1.0e9f;
	float most = 0.0f;
	float frames [ 960 ] = { };

	settings.channels = 2;
	settings.limiter_ceiling = 4.0f;
	report.expect ( mixer.start ( settings ) && play::microphone_ready ( one, 1, 44100, 1.0f, why ) && play::microphone_hear ( one, mixer, 1.0f, MIXER_MASTER, why ), "a 44.1 kHz microphone is heard through a 48 kHz mixer" );

	for ( int32_t tick = 0; tick < 6000; tick++ ) {

		owed += 441.0 * 1.001;

		int32_t part = static_cast < int32_t > ( owed );

		owed -= part;
		microphone_say ( one, part, 1, 0.5f, 441.0, phase );
		play::microphone_follow ( one, mixer, 0.01 );
		mixer.mix ( frames, 480 );

		if ( tick < 3000 )
			continue;

		float behind = static_cast < float > ( one.live->written.load ( ) - one.live->taken.load ( ) );

		least = stock::min ( least, behind );
		most = stock::max ( most, behind );

		for ( int32_t i = 0; i < 480; i++ )
			energy += static_cast < double > ( frames [ i * 2 ] ) * static_cast < double > ( frames [ i * 2 ] );

	}

	report.same ( one.live->underruns.load ( ), 0, "in a minute of a clock a thousandth fast it never runs dry" );
	report.expect ( least > 441.0f && most < 2646.0f, stock::writer ( ).add ( "staying between 10 and 60 milliseconds behind, not a millisecond more each second: " ).fixed ( least / 44.1, 1 ).add ( " to " ).fixed ( most / 44.1, 1 ).get ( ) );
	report.close ( stock::sqrt ( energy / ( 3000.0 * 480.0 ) ), 0.25, 0.002, "one channel in the middle is heard at half power on each side: 0.3536 times the root of a half" );
	play::microphone_quiet ( one, mixer );
	mixer.mix ( frames, 480 );
	mixer.mix ( frames, 480 );
	report.same ( one.live->users.load ( ), 0, "and it stops when it is told to" );

}

void tests::microphone_catches_up_after_a_stall ( check& report ) {

	play::microphone one;
	sound::mixer mixer;
	stock::text why;
	double phase = 0.0;
	float frames [ 960 ] = { };

	report.expect ( mixer.start ( sound::mixer_settings ( ) ) && play::microphone_ready ( one, 1, 48000, 1.0f, why ) && play::microphone_hear ( one, mixer, 1.0f, MIXER_MASTER, why ), "a microphone is heard" );

	for ( int32_t i = 0; i < 50; i++ ) {

		microphone_say ( one, 480, 1, 0.5f, 1000.0, phase );
		play::microphone_follow ( one, mixer, 0.01 );
		mixer.mix ( frames, 480 );

	}

	for ( int32_t i = 0; i < 50; i++ )
		microphone_say ( one, 480, 1, 0.5f, 1000.0, phase );

	for ( int32_t i = 0; i < 20; i++ ) {

		play::microphone_follow ( one, mixer, 0.01 );
		mixer.mix ( frames, 480 );
		microphone_say ( one, 480, 1, 0.5f, 1000.0, phase );

	}

	int64_t behind = one.live->written.load ( ) - one.live->taken.load ( );

	report.expect ( behind < 48000 / 10, stock::writer ( ).add ( "half a second that piled up is skipped, not carried along: " ).number ( behind ).add ( " frames behind" ).get ( ) );
	report.expect ( mixer.playing ( one.heard ), "and it goes on being heard" );

}

void tests::microphone_opens_only_in_a_run_with_sound ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-microphone", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	play::hearing_state state;
	lathe::microphone_request asked;
	lathe::microphone_facts facts;
	stock::list < uint8_t > bytes;
	sound::clip made;
	sound::wav_facts read;
	stock::text why;
	double phase = 0.0;

	state.root = root;
	play::hearing_start ( state, false );
	asked.act = lathe::microphone_act::OPEN;
	report.expect ( play::hearing_microphone ( state, asked, &facts ) == 0 && !facts.open && !state.input.stream && !state.problem.empty ( ), "a run without sound opens no microphone and says so" );
	report.expect ( play::microphone_ready ( state.input, 1, 16000, 2.0f, why ), "one is made ready by hand" );
	microphone_say ( state.input, 1600, 1, 0.5f, 100.0, phase );
	asked.act = lathe::microphone_act::SAVE;
	asked.name = "said.wav";
	report.expect ( play::hearing_microphone ( state, asked, &facts ) == 1 && facts.frames == 1600, "what it heard is saved as a file of the game" );
	report.expect ( os::file_load ( stock::path_join ( root, "said.wav" ), bytes ) == os::file_error::NONE && sound::wav_read ( bytes.data ( ), bytes.count ( ), made, read ) == sound::wav_status::OK && made.frames == 1600 && made.sample_rate == 16000, "a tenth of a second at the microphone's own rate" );
	report.close ( made.frames == 1600 ? made.plane ( 0 ) [ 40 ] : 0.0f, 0.5, 0.0001, "with its samples" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::microphone_tests ( suite& into ) {

	into.add ( "microphone_keeps_the_last_seconds", microphone_keeps_the_last_seconds );
	into.add ( "microphone_is_heard_through_a_drifting_clock", microphone_is_heard_through_a_drifting_clock );
	into.add ( "microphone_catches_up_after_a_stall", microphone_catches_up_after_a_stall );
	into.add ( "microphone_opens_only_in_a_run_with_sound", microphone_opens_only_in_a_run_with_sound );

}