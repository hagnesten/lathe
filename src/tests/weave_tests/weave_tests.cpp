#include "tests/weave_tests/weave_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "tests/spectrum_tests/spectrum_tests.h"
#include "sound/tones/weave/weave.h"
#include "play/hearing/hearing.h"
#include "play/tones/tones.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::weave_made ( check& report, const char* lines, const sound::clip* grains, int32_t frames, stock::list < float >& out ) {

	stock::text file = stock::writer ( ).add ( "lathe tone 1\n" ).add ( lines ).take ( );
	stock::list < const sound::clip* > files;
	stock::text why;
	sound::tone read;
	sound::block_kind kind;
	sound::block_unit unit;
	bool ended = false;

	files.resize ( TONE_NODES_MOST );

	for ( const sound::clip*& each : files )
		each = grains;

	if ( !report.expect ( sound::tone_read ( file.get ( ), file.size ( ), read, why ) && sound::weave_make ( read, files, WEAVE_TESTS_RATE, kind, why ), why.get ( ) ) )
		return false;

	out.resize ( frames );
	sound::block_make ( unit, kind );

	for ( int32_t at = 0; at < frames; at += BLOCK_CHUNK ) {

		float* planes [ 1 ] = { out.data ( ) + at };

		sound::block_run ( unit, planes, 1, stock::min ( frames - at, BLOCK_CHUNK ), static_cast < float > ( WEAVE_TESTS_RATE ), ended );

	}

	return true;

}

bool tests::weave_refuse ( const char* lines, const char* why ) {

	stock::text file = stock::writer ( ).add ( "lathe tone 1\n" ).add ( lines ).take ( );
	stock::text said;
	sound::tone read;

	return !sound::tone_read ( file.get ( ), file.size ( ), read, said ) && said.find ( why ) >= 0 && read.nodes.empty ( );

}

void tests::weave_read_and_write_back ( check& report ) {

	const char* file = "lathe tone 1\nlength 1.5\nknob height 0.5 from 0.0 to 1.0\nwave organ 1.0 0.5 0.0 0.25\nnode sway sine pitch 5.0 at 24.0 40.0\nnode hum wave organ pitch sway times 3.0 plus 220.0 level height\nnode rain grains \"sounds/rain drops.wav\" size 0.1\nnode all mix a hum b rain level 0.5 at -10.0 8.5\nout hum all\n";
	sound::tone read;
	stock::text why;

	if ( !report.expect ( sound::tone_read ( file, stock::length ( file ), read, why ), why.get ( ) ) )
		return;

	report.expect ( sound::tone_write ( read ) == file, stock::writer ( ).add ( "a tone reads and writes back letter for letter: " ).add ( sound::tone_write ( read ) ).take ( ).get ( ) );
	report.expect ( read.nodes [ 1 ].inputs [ 0 ].source == "sway" && read.nodes [ 1 ].inputs [ 0 ].times == 3.0f && read.nodes [ 1 ].inputs [ 0 ].plus == 220.0f && read.nodes [ 2 ].inputs [ 3 ].plus == 25.0f, "with its inputs, and the usual number where the file says none" );

}

void tests::weave_refuse_at_their_line ( check& report ) {

	report.expect ( weave_refuse ( "node a sine pitch b\nnode b sine\n", "line 2: an input takes a knob or a node from a line above" ), "a node cannot listen to one below it, so none can hear itself" );
	report.expect ( weave_refuse ( "node a sine\nnode a saw\n", "line 3: that name is taken" ), "two nodes cannot share a name" );
	report.expect ( weave_refuse ( "knob k 2 from 0 to 1\n", "line 2: a knob's usual number" ), "a knob starts inside its range" );
	report.expect ( weave_refuse ( "node a wave organ\n", "line 2: a wave node names a wave" ), "a wave is written before it is used" );
	report.expect ( weave_refuse ( "node a flute\n", "line 2: there is no node of that kind" ), "a kind that is not there is named" );
	report.expect ( weave_refuse ( "node a sine width 0.5\n", "line 2: this kind of node has no input" ), "and an input that is not there" );
	report.expect ( weave_refuse ( "node a saw pitch -5\n", "line 2: an input is a number in its range" ), "and a number out of range" );
	report.expect ( weave_refuse ( "out a\n", "line 2: out is a node" ), "and an out that no node makes" );

}

void tests::weave_sound_their_overtones ( check& report ) {

	stock::list < float > made;

	if ( !weave_made ( report, "node a saw pitch 1000\nout a\n", nullptr, 9600, made ) )
		return;

	for ( int32_t n = 1; n <= 5; n++ )
		report.close ( spectrum_tone_level ( made.data ( ), 9600, 1000.0 * n ), 2.0 / ( stock::pi * n ), 0.012, "a saw's overtones fall off by one over their number" );

	if ( !weave_made ( report, "node a square pitch 1000 width 0.25\nout a\n", nullptr, 9600, made ) )
		return;

	report.close ( spectrum_tone_level ( made.data ( ), 9600, 2000.0 ), 4.0 / ( stock::pi * 2.0 ), 0.012, "a square a quarter high is loudest at its second overtone" );
	report.expect ( spectrum_tone_level ( made.data ( ), 9600, 4000.0 ) < 0.001, "and has no fourth" );

	if ( !weave_made ( report, "node a triangle pitch 1000\nout a\n", nullptr, 9600, made ) )
		return;

	report.close ( spectrum_tone_level ( made.data ( ), 9600, 1000.0 ), 0.809412, 0.0001, "a triangle's first overtone is 8 over pi squared, less the 0.14 percent its rounded corners take" );
	report.close ( spectrum_tone_level ( made.data ( ), 9600, 3000.0 ), 0.088911, 0.0001, "and its third a ninth of that, less 1.3 percent" );

	if ( !weave_made ( report, "wave w 1 0 0.5 0 0 0 0 0 0 0 0 0 0 0 0 0 1\nnode a wave w pitch 400\nout a\n", nullptr, 9600, made ) )
		return;

	report.close ( spectrum_tone_level ( made.data ( ), 9600, 1200.0 ), 0.5, 0.0005, "a wave of its own has the overtones it was given" );
	report.close ( spectrum_tone_level ( made.data ( ), 9600, 6800.0 ), 1.0, 0.002, "up to the seventeenth" );

	if ( !weave_made ( report, "wave w 1 0 0.5 0 0 0 0 0 0 0 0 0 0 0 0 0 1\nnode a wave w pitch 3100\nout a\n", nullptr, 9600, made ) )
		return;

	double folded = spectrum_tone_level ( made.data ( ), 9600, 4700.0 );

	report.expect ( folded < 0.0001 && spectrum_tone_level ( made.data ( ), 9600, 3100.0 ) > 0.999, stock::writer ( ).add ( "at 3100 Hz the seventeenth would be 52700 Hz, which the rate cannot hold, and is left out instead of folding back to 4700: " ).real ( folded ).take ( ).get ( ) );

}

void tests::weave_bend_their_pitch_by_another ( check& report ) {

	stock::list < float > made;

	if ( !weave_made ( report, "node b sine pitch 100\nnode a sine pitch 1000 turn b times 0.159154943\nout a\n", nullptr, 9600, made ) )
		return;

	report.close ( spectrum_tone_level ( made.data ( ), 9600, 1000.0 ), 0.765198, 0.0005, "a sine turned by one radian of another keeps J0 of 1 at its own pitch" );
	report.close ( spectrum_tone_level ( made.data ( ), 9600, 1100.0 ), 0.440051, 0.0005, "has J1 of 1 on each side" );
	report.close ( spectrum_tone_level ( made.data ( ), 9600, 800.0 ), 0.114903, 0.0005, "and J2 of 1 beyond" );

	if ( !weave_made ( report, "node glide line from 1000 to 2000 seconds 0.1\nnode a sine pitch glide\nout a\n", nullptr, 14400, made ) )
		return;

	report.close ( spectrum_tone_level ( made.data ( ) + 4800, 9600, 2000.0 ), 1.0, 0.0005, "a line glides a pitch to where it ends" );

}

void tests::weave_shape_and_filter ( check& report ) {

	stock::list < float > made;

	if ( !weave_made ( report, "length 1\nnode e envelope attack 0.1 hold 0.1 decay 0.2 sustain 0.4 release 0.5\nout e\n", nullptr, 49152, made ) )
		return;

	report.close ( made [ 2400 ], 0.5, 1e-4, "halfway up the attack an envelope is at half" );
	report.close ( made [ 7200 ], 1.0, 1e-4, "it holds the top" );
	report.close ( made [ 14400 ], 0.7, 1e-4, "is halfway down to its level at 0.3 seconds" );
	report.close ( made [ 21600 ], 0.4, 1e-4, "stays there" );
	report.close ( made [ 36000 ], 0.2, 1e-4, "and is halfway gone a quarter second before the tone ends" );
	report.expect ( made [ 48000 ] == 0.0f && made [ 49151 ] == 0.0f, "after which there is silence" );

	const char* filters [ 3 ] = { "lowpass", "highpass", "bandpass" };
	const double at_cut [ 3 ] = { 0.70711, 0.70711, 1.0 };
	const double below [ 3 ] = { 1.0, 0.01, 0.13 };

	for ( int32_t f = 0; f < 3; f++ ) {

		for ( int32_t side = 0; side < 2; side++ ) {

			stock::text lines = stock::writer ( ).add ( "node a sine pitch " ).number ( side ? 100 : 1000 ).add ( "\nnode b " ).add ( filters [ f ] ).add ( " in a cut 1000 sharp 0.70710678\nout b\n" ).take ( );

			if ( !weave_made ( report, lines.get ( ), nullptr, 14400, made ) )
				return;

			double level = spectrum_tone_level ( made.data ( ) + 4800, 9600, side ? 100.0 : 1000.0 );

			report.close ( level, side ? below [ f ] : at_cut [ f ], side ? 0.012 : 0.0005, side ? "ten times below its cut a filter is where its design says" : "and at its cut" );

		}

	}

	if ( !weave_made ( report, "node a line from 0.5 to 0.5\nnode b bend in a drive 3\nout b\n", nullptr, 64, made ) )
		return;

	report.close ( made [ 0 ], 0.8, 1e-5, "a bend of 3 lifts a half to 0.8" );

}

void tests::weave_lay_grains_over_each_other ( check& report ) {

	sound::clip file;
	stock::list < float > made;

	file.make ( 1, 24000, 24000 );

	for ( int32_t i = 12000; i < 24000; i++ )
		file.plane ( 0 ) [ i ] = 0.5f * static_cast < float > ( stock::sin ( stock::tau * 500.0 * i / 24000.0 ) );

	if ( !weave_made ( report, "node g grains \"x.wav\" place 0.2 rate 50\nout g\n", &file, 24000, made ) )
		return;

	float most = 0.0f;

	for ( float each : made )
		most = stock::max ( most, stock::abs ( each ) );

	report.expect ( most == 0.0f, "grains from the silent half are silent" );

	if ( !weave_made ( report, "node g grains \"x.wav\" place 0.75 rate 100 size 0.05\nout g\n", &file, 28800, made ) )
		return;

	double same = spectrum_tone_level ( made.data ( ) + 4800, 24000, 500.0 );

	if ( !weave_made ( report, "node g grains \"x.wav\" place 0.6 rate 100 size 0.05 pitch 2\nout g\n", &file, 28800, made ) )
		return;

	double up = spectrum_tone_level ( made.data ( ) + 4800, 24000, 1000.0 );
	double left = spectrum_tone_level ( made.data ( ) + 4800, 24000, 500.0 );

	report.close ( same, 0.5 * 5.0 * 8.0 / 15.0 / stock::sqrt ( 5.0 ), 0.02, "five grains at a time hold a tone at its own pitch, as loud as their windows sum to" );
	report.expect ( up > 0.4 && left < 0.02, stock::writer ( ).add ( "and at twice the pitch the same place sounds an octave up: " ).real ( up ).add ( " at 1000 Hz, " ).real ( left ).add ( " left at 500" ).take ( ).get ( ) );

}

void tests::weave_play_in_a_game ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-tones", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "hum.tone" );
	play::hearing_state state;
	stock::list < float > frames;
	stock::list < float > again;

	hearing_write ( file, "lathe tone 1\nlength 0.1\nknob level 0.25 from 0 to 1\nnode a line from 1 to 1\nnode b mix a a level level\nout b\n" );
	hearing_write ( stock::path_join ( root, "hiss.tone" ), "lathe tone 1\nlength 0.02\nnode a noise\nout a\n" );
	hearing_write ( stock::path_join ( root, "bad.tone" ), "lathe tone 1\nnode a flute\n" );
	state.root = root;
	play::hearing_start ( state, false );
	frames.resize ( 9600 );
	again.resize ( 9600 );

	int32_t late = state.mixer.latency ( );

	report.expect ( play::hearing_play ( state, "hum.tone", "", 1.0f, 1.0f ), state.problem.get ( ) );
	state.mixer.mix ( frames.data ( ), 4800 );
	report.close ( frames [ ( late + 2000 ) * 2 ], 0.25 * 0.70710678, 1e-5, "game code plays a tone by its file, at its knob's usual number" );
	state.mixer.mix ( frames.data ( ), 4800 );
	report.expect ( frames [ ( late + 100 ) * 2 ] == 0.0f && state.rack.voices [ 0 ]->source.users.load ( ) == 0, "and it is over after its length" );
	report.expect ( play::blocks_tune ( state.rack, stock::text ( "hum.tone" ), "level", 0.75f, 0 ) && play::hearing_play ( state, "hum.tone", "", 1.0f, 1.0f ), "its knob turns" );
	state.mixer.mix ( frames.data ( ), 4800 );
	report.close ( frames [ ( late + 2000 ) * 2 ], 0.75 * 0.70710678, 1e-5, "and the next one plays there" );
	play::hearing_play ( state, "hiss.tone", "", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), 4800 );
	play::hearing_play ( state, "hiss.tone", "", 1.0f, 1.0f );
	state.mixer.mix ( again.data ( ), 4800 );
	report.expect ( frames [ 800 ] != 0.0f && frames [ 800 ] != again [ 800 ], "two hisses are never the same" );
	report.expect ( !play::hearing_play ( state, "bad.tone", "", 1.0f, 1.0f ) && state.problem.find ( "bad.tone: line 2" ) > 0, state.problem.get ( ) );
	hearing_write ( file, "lathe tone 1\nnode a line from 0.5 to 0.5\nout a\n" );
	play::tones_check ( state );
	play::hearing_play ( state, "hum.tone", "", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), 4800 );
	report.close ( frames [ ( late + 2000 ) * 2 ], 0.5 * 0.70710678, 1e-5, "a tone saved while the game runs is heard as it is now" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::weave_tests ( suite& into ) {

	into.add ( "weave_read_and_write_back", weave_read_and_write_back );
	into.add ( "weave_refuse_at_their_line", weave_refuse_at_their_line );
	into.add ( "weave_sound_their_overtones", weave_sound_their_overtones );
	into.add ( "weave_bend_their_pitch_by_another", weave_bend_their_pitch_by_another );
	into.add ( "weave_shape_and_filter", weave_shape_and_filter );
	into.add ( "weave_lay_grains_over_each_other", weave_lay_grains_over_each_other );
	into.add ( "weave_play_in_a_game", weave_play_in_a_game );

}