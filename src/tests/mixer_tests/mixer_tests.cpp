#include "tests/mixer_tests/mixer_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "tests/effects_tests/effects_tests.h"
#include "tests/spectrum_tests/spectrum_tests.h"
#include "sound/mixing/levels/levels.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"

void tests::levels_match_known_values ( check& report ) {

	float left = 0.0f;
	float right = 0.0f;

	report.close ( sound::decibels_to_gain ( 0.0f ), 1.0, 1e-7, "0 dB is unity gain" );
	report.close ( sound::decibels_to_gain ( 20.0f ), 10.0, 1e-5, "20 dB is ten times" );
	report.close ( sound::decibels_to_gain ( -6.0206f ), 0.5, 1e-5, "minus 6 dB is half" );
	report.close ( sound::decibels_to_gain ( LEVELS_SILENT_DECIBELS ), 0.0, 0.0, "the silent level is zero gain" );
	report.close ( sound::gain_to_decibels ( 0.5f ), -6.0206, 1e-4, "half is minus 6 dB" );
	report.close ( sound::gain_to_decibels ( 0.0f ), LEVELS_SILENT_DECIBELS, 0.0, "zero gain is the silent level" );
	sound::pan_gains ( 0.0f, left, right );
	report.close ( left, 0.70710678, 1e-6, "the center sends both sides the square root of a half" );
	report.close ( right, 0.70710678, 1e-6, "on both sides" );
	sound::pan_gains ( -1.0f, left, right );
	report.expect ( left == 1.0f && right == 0.0f, "hard left is only left" );
	sound::pan_gains ( 1.0f, left, right );
	report.expect ( left == 0.0f && right == 1.0f, "hard right is only right" );

}

void tests::pan_law_keeps_power_constant ( check& report ) {

	double worst = 0.0;

	for ( int32_t i = 0; i <= 200; i++ ) {

		float left = 0.0f;
		float right = 0.0f;

		sound::pan_gains ( -1.0f + static_cast < float > ( i ) * 0.01f, left, right );
		worst = stock::max ( worst, stock::abs ( static_cast < double > ( left ) * left + static_cast < double > ( right ) * right - 1.0 ) );

	}

	report.close ( worst, 0.0, 1e-6, "left squared plus right squared stays one across the pan range" );

}

void tests::mixer_one_sine_equals_two_at_half_gain ( check& report ) {

	sound::clip tone;
	sound::mixer one;
	sound::mixer two;
	sound::voice_settings half;
	sound_take first ( 1, 4800 );
	sound_take second ( 1, 4800 );

	sound_fill_tone ( tone, 48000, 48000, 440.0, 0.5f );
	one.start ( sound_plain_settings ( 1, 48000 ) );
	two.start ( sound_plain_settings ( 1, 48000 ) );
	half.volume = 0.5f;
	report.expect ( one.play ( tone ).valid ( ), "one voice plays" );
	report.expect ( two.play ( tone, half ).valid ( ) && two.play ( tone, half ).valid ( ), "two voices play" );
	one.mix_planes ( first.planes, 4800 );
	two.mix_planes ( second.planes, 4800 );

	double worst = 0.0;

	for ( int32_t i = 0; i < 4800; i++ )
		worst = stock::max ( worst, static_cast < double > ( stock::abs ( first.planes [ 0 ] [ i ] - second.planes [ 0 ] [ i ] ) ) );

	report.close ( worst, 0.0, 1e-6, "one sine at full gain equals two at half gain" );
	report.close ( first.peak ( 0, 4800 ), 0.5, 1e-3, "and the peak is the clip's" );
	one.finish ( );
	two.finish ( );

}

void tests::mixer_voice_is_silent_before_its_start_sample ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take out ( 1, 3000 );

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	how.start_at = 1000;
	mix.play ( level, how );
	mix.mix_planes ( out.planes, 3000 );
	report.close ( out.peak ( 0, 1000 ), 0.0, 0.0, "nothing before sample 1000" );
	report.close ( out.planes [ 0 ] [ 1000 ], 0.25, 0.0, "the voice starts exactly on sample 1000" );
	report.close ( out.peak ( 1000, 3000 ), 0.25, 0.0, "and plays at its level after" );
	mix.finish ( );

}

void tests::mixer_pan_keeps_output_power ( check& report ) {

	float pans [ 5 ] = { -1.0f, -0.5f, 0.0f, 0.3f, 1.0f };
	double worst = 0.0;
	sound::clip level;

	sound_fill_level ( level, 48000, 4800, 0.5f );

	for ( float pan : pans ) {

		sound::mixer mix;
		sound::voice_settings how;
		sound_take out ( 2, 512 );

		mix.start ( sound_plain_settings ( 2, 48000 ) );
		how.pan = pan;
		mix.play ( level, how );
		mix.mix_planes ( out.planes, 512 );

		double power = static_cast < double > ( out.planes [ 0 ] [ 300 ] ) * out.planes [ 0 ] [ 300 ] + static_cast < double > ( out.planes [ 1 ] [ 300 ] ) * out.planes [ 1 ] [ 300 ];

		worst = stock::max ( worst, stock::abs ( power - 0.25 ) );
		mix.finish ( );

	}

	report.close ( worst, 0.0, 1e-6, "a voice carries the same power wherever it is panned" );

}

void tests::mixer_loops_without_a_seam ( check& report ) {

	sound::clip ramp;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take out ( 1, 10000 );
	int32_t wrong = 0;

	sound_fill_ramp ( ramp, 48000, 1994 );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	how.looping = true;
	mix.play ( ramp, how );
	mix.mix_planes ( out.planes, 10000 );

	for ( int32_t i = 0; i < 10000; i++ )
		if ( out.planes [ 0 ] [ i ] != sound_ramp_value ( i ) )
			wrong++;

	report.same ( wrong, 0, "a whole-clip loop repeats every sample exactly, across every seam" );
	mix.finish ( );

	sound::mixer inner;
	sound_take again ( 1, 6000 );

	report.expect ( ramp.set_loop ( 997, 1994 ), "loop points inside the clip" );
	inner.start ( sound_plain_settings ( 1, 48000 ) );
	inner.play ( ramp, how );
	inner.mix_planes ( again.planes, 6000 );
	wrong = 0;

	for ( int32_t i = 0; i < 6000; i++ )
		if ( again.planes [ 0 ] [ i ] != sound_ramp_value ( i ) )
			wrong++;

	report.same ( wrong, 0, "the lead-in plays once, then the loop repeats without a seam" );
	inner.finish ( );

}

void tests::mixer_fades_move_in_bounded_steps ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take rise ( 1, 1000 );
	sound_take fall ( 1, 1000 );

	sound_fill_level ( level, 48000, 48000, 0.5f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	how.fade_in = 480;

	sound::voice_id id = mix.play ( level, how );

	mix.mix_planes ( rise.planes, 1000 );

	double step = 0.0;
	bool climbing = true;

	for ( int32_t i = 1; i < 1000; i++ ) {

		step = stock::max ( step, static_cast < double > ( stock::abs ( rise.planes [ 0 ] [ i ] - rise.planes [ 0 ] [ i - 1 ] ) ) );
		climbing = climbing && rise.planes [ 0 ] [ i ] >= rise.planes [ 0 ] [ i - 1 ];

	}

	report.expect ( rise.planes [ 0 ] [ 0 ] < 0.01f, "a fade in starts near silence" );
	report.expect ( climbing, "and only climbs" );
	report.expect ( step <= 0.5 / 480.0 + 1e-6, "in steps no larger than the level over the fade length" );
	report.close ( rise.planes [ 0 ] [ 600 ], 0.5, 1e-6, "and is at full level after the fade" );
	report.expect ( mix.stop ( id, 480 ), "a stop with a fade is accepted" );
	mix.mix_planes ( fall.planes, 1000 );
	step = 0.0;

	for ( int32_t i = 1; i < 1000; i++ )
		step = stock::max ( step, static_cast < double > ( stock::abs ( fall.planes [ 0 ] [ i ] - fall.planes [ 0 ] [ i - 1 ] ) ) );

	report.expect ( step <= 0.5 / 480.0 + 1e-6, "the fade out moves in bounded steps too" );
	report.close ( fall.peak ( 480, 1000 ), 0.0, 0.0, "and is silent after it" );
	report.expect ( !mix.playing ( id ), "the voice is gone" );
	mix.finish ( );

}

void tests::mixer_pause_holds_the_position_and_resume_continues ( check& report ) {

	sound::clip ramp;
	sound::mixer mix;
	sound_take out ( 1, 1000 );

	sound_fill_ramp ( ramp, 48000, 48000 );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	sound::voice_id id = mix.play ( ramp );

	mix.mix_planes ( out.planes, 1000 );
	report.same ( mix.position ( id ), 1000, "a thousand frames played" );
	mix.pause ( id );
	mix.mix_planes ( out.planes, 500 );
	report.close ( out.peak ( 0, 500 ), 0.0, 0.0, "a paused voice is silent" );
	report.same ( mix.position ( id ), 1000, "and keeps its place" );
	report.expect ( mix.playing ( id ), "but is still playing" );
	mix.resume ( id );
	mix.mix_planes ( out.planes, 300 );
	report.close ( out.planes [ 0 ] [ 0 ], sound_ramp_value ( 1000 ), 0.0, "resuming continues from the same frame" );
	report.close ( out.planes [ 0 ] [ 299 ], sound_ramp_value ( 1299 ), 0.0, "and goes on from there" );
	mix.finish ( );

}

void tests::mixer_seek_moves_to_the_frame ( check& report ) {

	sound::clip ramp;
	sound::mixer mix;
	sound_take out ( 1, 400 );

	sound_fill_ramp ( ramp, 48000, 48000 );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	sound::voice_id id = mix.play ( ramp );

	mix.mix_planes ( out.planes, 400 );
	report.expect ( mix.seek ( id, 30000 ), "a seek is accepted" );
	mix.mix_planes ( out.planes, 400 );
	report.close ( out.planes [ 0 ] [ 0 ], sound_ramp_value ( 30000 ), 0.0, "the next sample is the one sought" );
	report.same ( mix.position ( id ), 30400, "and the position follows" );
	mix.finish ( );

}

void tests::mixer_silent_voice_returns_at_the_right_position ( check& report ) {

	sound::clip ramp;
	sound::mixer mix;
	sound::mixer_settings settings = sound_plain_settings ( 1, 48000 );
	sound::voice_settings loud;
	sound::voice_settings quiet;
	sound_take out ( 1, 1000 );

	settings.mixed_voices = 1;
	sound_fill_ramp ( ramp, 48000, 48000 );
	mix.start ( settings );
	loud.priority = 5;
	quiet.volume = 0.5f;

	sound::voice_id first = mix.play ( ramp, loud );
	sound::voice_id second = mix.play ( ramp, quiet );

	mix.mix_planes ( out.planes, 1000 );
	report.expect ( mix.is_mixed ( first ) && !mix.is_mixed ( second ), "the higher priority voice is the one mixed" );
	report.same ( mix.counts ( ).silent_voices, 1, "one voice is silent" );
	report.same ( mix.position ( second ), 1000, "the silent voice keeps moving" );
	report.close ( out.planes [ 0 ] [ 999 ], sound_ramp_value ( 999 ), 0.0, "and only the mixed voice is heard" );
	mix.stop ( first );
	mix.mix_planes ( out.planes, 1000 );
	report.expect ( mix.is_mixed ( second ), "when there is room the silent voice comes back" );
	report.same ( mix.position ( second ), 2000, "at the right position" );
	report.close ( out.planes [ 0 ] [ 999 ], sound_ramp_value ( 1999 ) * 0.5, 1e-7, "heard where it would have been all along" );
	mix.finish ( );

}

void tests::mixer_bus_plays_only_so_many_at_once ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take out ( 1, 1000 );

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	int32_t world = mix.open_bus ( MIXER_MASTER );
	int32_t steps = mix.open_bus ( world );

	mix.set_bus_most ( world, 3 );
	mix.set_bus_most ( steps, 2 );
	how.bus = steps;

	sound::voice_id oldest = mix.play ( level, how );
	sound::voice_id newer = mix.play ( level, how );

	mix.mix_planes ( out.planes, 100 );
	report.expect ( mix.is_mixed ( oldest ) && mix.is_mixed ( newer ), "two footsteps fit a bus that plays two at once" );

	sound::voice_id newest = mix.play ( level, how );

	mix.mix_planes ( out.planes, 1000 );
	report.expect ( !mix.is_mixed ( oldest ) && mix.is_mixed ( newer ) && mix.is_mixed ( newest ), "a third as loud as they are takes the place of the oldest" );
	report.close ( out.planes [ 0 ] [ 999 ], 0.5, 1e-6, "so two are heard" );
	how.volume = 0.5f;

	sound::voice_id soft = mix.play ( level, how );

	how.volume = 0.25f;
	how.priority = 1;

	sound::voice_id urgent = mix.play ( level, how );

	mix.mix_planes ( out.planes, 1000 );
	report.expect ( mix.is_mixed ( urgent ) && !mix.is_mixed ( soft ) && mix.is_mixed ( newest ) && !mix.is_mixed ( newer ), "priority comes before loudness, and loudness before age" );
	how = sound::voice_settings ( );
	how.bus = world;
	how.volume = 0.1f;

	sound::voice_id wind = mix.play ( level, how );
	sound::voice_id leaves = mix.play ( level, how );

	how.bus = MIXER_MASTER;

	sound::voice_id talk = mix.play ( level, how );

	mix.mix_planes ( out.planes, 1000 );
	report.expect ( mix.is_mixed ( leaves ) && !mix.is_mixed ( wind ) && mix.is_mixed ( urgent ) && mix.is_mixed ( newest ), "the bus above counts what is under it: two steps and one of its own make three" );
	report.expect ( mix.is_mixed ( talk ), "and another bus is not held" );
	mix.stop ( urgent );
	mix.mix_planes ( out.planes, 1000 );
	report.expect ( mix.is_mixed ( newer ) && mix.position ( newer ) == 4100, "when one ends, the next in line comes back where it would have been" );
	mix.set_bus_most ( steps, 0 );
	mix.set_bus_most ( world, 0 );
	mix.mix_planes ( out.planes, 1000 );
	report.expect ( mix.is_mixed ( oldest ) && mix.is_mixed ( soft ) && mix.is_mixed ( wind ), "without a limit all are heard" );
	mix.finish ( );

}

void tests::mixer_limiter_holds_the_peak ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::mixer_settings settings = sound_plain_settings ( 2, 48000 );
	sound_take out ( 2, 24000 );

	settings.limiter_frames = -1;
	settings.limiter_ceiling = 1.0f;
	sound_fill_tone ( level, 48000, 48000, 220.0, 0.6f );
	mix.start ( settings );

	for ( int32_t i = 0; i < 4; i++ )
		mix.play ( level );

	mix.mix_planes ( out.planes, 24000 );
	report.expect ( out.peak ( 0, 24000 ) <= 1.0f, "four loud voices never go past full scale" );
	report.expect ( mix.counts ( ).limiter_gain < 1.0f, "because the limiter turned them down" );
	report.expect ( mix.latency ( ) > 0, "with a little lookahead" );
	report.expect ( out.peak ( 12000, 24000 ) > 0.9f, "and the level stays close to the ceiling, not crushed" );
	mix.finish ( );

}

void tests::mixer_buses_apply_gain_mute_solo_and_sends ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take out ( 1, 256 );

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	int32_t music = mix.open_bus ( MIXER_MASTER );
	int32_t echo = mix.open_bus ( MIXER_MASTER );

	report.expect ( music > 0 && echo > 0 && music != echo, "two buses open under the master" );
	mix.mix_planes ( out.planes, 256 );
	how.bus = music;
	mix.play ( level, how );
	mix.set_bus_gain ( music, 0.5f );
	mix.mix_planes ( out.planes, 256 );
	report.close ( out.planes [ 0 ] [ 200 ], 0.125, 1e-7, "a bus gain scales what plays through it" );
	mix.set_bus_mute ( music, true );
	mix.mix_planes ( out.planes, 256 );
	report.close ( out.peak ( 128, 256 ), 0.0, 0.0, "a muted bus is silent" );
	mix.set_bus_mute ( music, false );
	mix.set_bus_solo ( echo, true );
	mix.mix_planes ( out.planes, 256 );
	report.close ( out.peak ( 128, 256 ), 0.0, 0.0, "soloing another bus silences this one" );
	mix.set_bus_solo ( echo, false );
	mix.set_bus_gain ( music, 1.0f );
	mix.set_bus_send ( music, 0, echo, 0.5f );
	mix.mix_planes ( out.planes, 256 );
	report.close ( out.planes [ 0 ] [ 200 ], 0.375, 1e-7, "a send adds a share of the bus to another" );
	report.close ( mix.take_peak ( echo ), 0.125, 1e-7, "each bus keeps the peak it reached" );
	report.close ( mix.take_peak ( MIXER_MASTER ), 0.375, 1e-7, "the master what is heard of them all" );
	report.close ( mix.take_peak ( echo ), 0.0, 0.0, "until it is read" );
	mix.finish ( );

}

void tests::mixer_refuses_send_cycles_and_bad_voices ( check& report ) {

	sound::clip level;
	sound::clip empty;
	sound::mixer mix;
	sound::voice_settings bad;
	sound_take out ( 1, 256 );

	sound_fill_level ( level, 48000, 4800, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	int32_t group = mix.open_bus ( MIXER_MASTER );
	int32_t inner = mix.open_bus ( group );

	mix.set_bus_send ( group, 0, inner, 1.0f );
	mix.mix_planes ( out.planes, 256 );
	report.same ( mix.counts ( ).refused, 1, "a send into one's own child is a cycle and is refused" );
	report.expect ( !mix.set_bus_send ( group, 0, group, 1.0f ), "a send to itself is refused at once" );
	report.expect ( mix.open_bus ( 40 ) == -1, "a bus under a bus that does not exist is refused" );
	report.expect ( !mix.play ( empty ).valid ( ), "an empty clip does not play" );
	bad.pitch = 0.0f;
	report.expect ( !mix.play ( level, bad ).valid ( ), "a zero pitch is refused" );
	bad.pitch = 1.0f;
	bad.offset = -5;
	report.expect ( !mix.play ( level, bad ).valid ( ), "a negative offset is refused" );

	sound::voice_id gone;

	report.expect ( !mix.stop ( gone ) && !mix.playing ( gone ) && mix.position ( gone ) == -1, "an unknown voice has no state" );

	sound::voice_id short_one = mix.play ( level );

	mix.mix_planes ( out.planes, 256 );
	mix.mix_planes ( out.planes, 256 );

	for ( int32_t i = 0; i < 20; i++ )
		mix.mix_planes ( out.planes, 256 );

	report.expect ( !mix.playing ( short_one ) && !mix.set_volume ( short_one, 0.5f ), "a voice that ended refuses changes" );
	report.expect ( !level.in_use ( ), "and lets go of its clip" );
	mix.finish ( );

}

void tests::mixer_pitch_moves_through_the_clip_faster ( check& report ) {

	sound::clip ramp;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take out ( 1, 1000 );

	sound_fill_ramp ( ramp, 48000, 48000 );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	how.pitch = 2.0f;

	sound::voice_id faster = mix.play ( ramp, how );

	how.pitch = 0.5f;

	sound::voice_id slower = mix.play ( ramp, how );

	mix.mix_planes ( out.planes, 1000 );
	report.same ( mix.position ( faster ), 2000, "twice the pitch goes through twice the frames" );
	report.same ( mix.position ( slower ), 500, "half the pitch goes through half" );
	mix.set_pitch ( faster, 1.0f );
	mix.mix_planes ( out.planes, 1000 );
	report.same ( mix.position ( faster ), 3000, "a pitch change takes effect on the next block" );
	mix.finish ( );

	sound::clip slow_rate;
	sound::mixer resampled;
	sound_take wide ( 1, 4800 );

	sound_fill_level ( slow_rate, 24000, 24000, 0.25f );
	resampled.start ( sound_plain_settings ( 1, 48000 ) );

	sound::voice_id half_rate = resampled.play ( slow_rate );

	resampled.mix_planes ( wide.planes, 4800 );
	report.same ( resampled.position ( half_rate ), 2400, "a clip at half the rate plays at its own speed" );
	report.close ( wide.planes [ 0 ] [ 2000 ], 0.25, 1e-4, "and keeps its level through the resampler" );
	resampled.finish ( );

}

void tests::mixer_speed_keeps_the_pitch ( check& report ) {

	const float speeds [ 3 ] = { 2.0f, 0.5f, 0.8f };
	sound::clip tone;

	sound_fill_tone ( tone, 48000, 48000, 600.0, 0.5f );

	for ( float speed : speeds ) {

		sound::mixer desk;
		sound::voice_settings how;
		sound_take heard ( 1, 100800 );
		int32_t lasted = 0;

		desk.start ( sound_plain_settings ( 1, 48000 ) );
		how.speed = speed;

		sound::voice_id one = desk.play ( tone, how );

		for ( ; lasted < 100800 && desk.playing ( one ); lasted += 240 ) {

			float* part [ 1 ] = { heard.planes [ 0 ] + lasted };

			desk.mix_planes ( part, 240 );

		}

		double wanted = 48000.0 / static_cast < double > ( speed );
		double pitch = spectrum_tone_hertz ( heard.planes [ 0 ] + 7200, 9600, 600.0 );
		double level = effects_decibels ( spectrum_tone_level ( heard.planes [ 0 ] + 7200, 9600, 600.0 ) / 0.5 );
		double start = effects_decibels ( spectrum_tone_level ( heard.planes [ 0 ] + 480, 2400, 600.0 ) / 0.5 );
		stock::writer said;

		said.add ( "at a speed of " ).fixed ( static_cast < double > ( speed ), 1 ).add ( " a second of 600 Hz lasts " ).number ( lasted ).add ( " frames, at " ).fixed ( pitch, 2 ).add ( " Hz and " ).fixed ( level, 2 ).add ( " dB, " ).fixed ( start, 2 ).add ( " dB from the start" );
		report.expect ( stock::abs ( static_cast < double > ( lasted ) - wanted ) <= 480.0 && stock::abs ( pitch - 600.0 ) < 0.3 && stock::abs ( level ) < 0.6 && stock::abs ( start ) < 1.5, said.get ( ) );

	}

	sound::mixer desk;
	sound::mixer_settings small = sound_plain_settings ( 1, 48000 );
	sound::voice_settings how;
	sound_take heard ( 1, 24000 );

	small.stretched_voices = 1;
	desk.start ( small );
	how.looping = true;

	sound::voice_id one = desk.play ( tone, how );

	desk.mix_planes ( heard.planes, 2400 );
	report.expect ( desk.set_speed ( one, 1.5f ), "a playing voice takes a new speed" );
	desk.mix_planes ( heard.planes, 24000 );

	double pitch = spectrum_tone_hertz ( heard.planes [ 0 ] + 12000, 9600, 600.0 );

	report.close ( pitch, 600.0, 0.3, "and keeps its pitch" );
	report.close ( static_cast < double > ( desk.position ( one ) ), 2400.0 + 36000.0, 480.0, "moving through its clip half as fast again" );
	how.speed = 2.0f;

	sound::voice_id other = desk.play ( tone, how );

	desk.stop ( one );
	desk.mix_planes ( heard.planes, 24000 );
	pitch = spectrum_tone_hertz ( heard.planes [ 0 ] + 12000, 9600, 1200.0 );
	report.close ( pitch, 1200.0, 0.3, "past the most voices the mixer stretches at once, a voice's pitch rises with its speed" );
	desk.stop ( other );
	desk.mix_planes ( heard.planes, 240 );
	desk.play ( tone, how );
	desk.mix_planes ( heard.planes, 24000 );
	pitch = spectrum_tone_hertz ( heard.planes [ 0 ] + 12000, 9600, 600.0 );
	report.close ( pitch, 600.0, 0.3, "and the place of a voice that ended is used again" );

}

void tests::mixer_mix_never_allocates ( check& report ) {

	sound::clip tone;
	sound::mixer mix;
	sound::voice_settings how;
	sound_take out ( 2, 4096 );

	sound_fill_tone ( tone, 44100, 44100, 330.0, 0.1f );
	mix.start ( sound_plain_settings ( 2, 48000 ) );
	how.looping = true;

	for ( int32_t i = 0; i < 20; i++ ) {

		how.pan = -1.0f + static_cast < float > ( i ) * 0.1f;
		how.pitch = 0.8f + static_cast < float > ( i ) * 0.02f;
		mix.play ( tone, how );

	}

	mix.mix_planes ( out.planes, 256 );

	int64_t blocks = stock::memory_blocks ( );
	int64_t bytes = stock::memory_bytes ( );

	for ( int32_t i = 0; i < 50; i++ )
		mix.mix_planes ( out.planes, 4096 );

	report.same ( stock::memory_blocks ( ), blocks, "mixing makes no memory blocks" );
	report.same ( stock::memory_bytes ( ), bytes, "and takes no bytes" );
	mix.finish ( );

}

void tests::mixer_queue_feed ( void* given ) {

	mixer_queue_trial& trial = *static_cast < mixer_queue_trial* > ( given );

	for ( int32_t i = 0; i < trial.count; i++ ) {

		sound::mixer_command command;

		command.slot = trial.count;
		command.number = i;
		command.at = static_cast < int64_t > ( trial.count ) * 1000000 + i;

		while ( !trial.queue->push ( command ) )
			stock::cpu_rest ( );

	}

}

void tests::mixer_queue_keeps_order_across_threads ( check& report ) {

	sound::command_queue queue;
	mixer_queue_trial trials [ 4 ];
	os::thread feeders [ 4 ];
	int32_t next [ 4 ] = { };
	int32_t wrong = 0;
	int32_t taken = 0;

	report.expect ( queue.make ( 256 ), "a queue is made" );

	for ( int32_t i = 0; i < 4; i++ ) {

		trials [ i ].queue = &queue;
		trials [ i ].count = 5000 + i;
		feeders [ i ].start ( mixer_queue_feed, &trials [ i ] );

	}

	while ( taken < 4 * 5000 + 6 ) {

		sound::mixer_command command;

		if ( !queue.pop ( command ) ) {

			stock::cpu_rest ( );

			continue;

		}

		int32_t who = command.slot - 5000;

		if ( who < 0 || who > 3 || command.number != next [ who ] || command.at != static_cast < int64_t > ( command.slot ) * 1000000 + command.number )
			wrong++;
		else
			next [ who ]++;

		taken++;

	}

	for ( int32_t i = 0; i < 4; i++ )
		feeders [ i ].join ( );

	sound::mixer_command extra;

	report.same ( wrong, 0, "every command from every thread arrives whole and in that thread's order" );
	report.expect ( !queue.pop ( extra ), "and nothing more" );

}

void tests::resampler_round_trip_keeps_a_sweep_clean ( check& report ) {

	int32_t frames = 44100;
	int32_t pad = 64;
	float* source = static_cast < float* > ( stock::allocate_zeroed ( ( frames + 2 * pad ) * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::TESTS ) );
	int32_t wide_frames = frames * 48000 / 44100;
	float* wide = static_cast < float* > ( stock::allocate_zeroed ( ( wide_frames + 2 * pad ) * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::TESTS ) );
	float* back = static_cast < float* > ( stock::allocate_zeroed ( frames * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::TESTS ) );
	double phase = 0.0;

	for ( int32_t i = 0; i < frames; i++ ) {

		double frequency = 50.0 + 15000.0 * static_cast < double > ( i ) / frames;

		phase += stock::tau * frequency / 44100.0;
		source [ pad + i ] = static_cast < float > ( 0.5 * stock::sin ( phase ) );

	}

	sound::resampler_prepare ( );

	const float* inputs [ 1 ] = { source + pad };
	float* outputs [ 1 ] = { wide + pad };

	sound::resample ( sound::resample_quality::SINC, inputs, outputs, 1, wide_frames, 0, sound::resampler_step ( 44100, 48000, 1.0 ) );

	const float* wide_inputs [ 1 ] = { wide + pad };
	float* back_outputs [ 1 ] = { back };

	sound::resample ( sound::resample_quality::SINC, wide_inputs, back_outputs, 1, frames - 64, 0, sound::resampler_step ( 48000, 44100, 1.0 ) );

	double signal = 0.0;
	double noise = 0.0;

	for ( int32_t i = 2000; i < frames - 2000; i++ ) {

		double wanted = source [ pad + i ];
		double error = back [ i ] - wanted;

		signal += wanted * wanted;
		noise += error * error;

	}

	double ratio = 10.0 * stock::log10 ( signal / stock::max ( noise, 1e-30 ) );
	stock::writer line;

	line.add ( "sweep 50 Hz to 15 kHz, 44.1 kHz to 48 kHz and back: " ).fixed ( ratio, 1 ).add ( " dB signal to noise" );
	sound_note ( line.get ( ) );
	report.expect ( ratio > 60.0, "a sweep survives the round trip with more than 60 dB to spare" );
	stock::release ( source );
	stock::release ( wide );
	stock::release ( back );

}

void tests::mixer_cost_is_measured ( check& report ) {

	sound::clip tone;
	sound::mixer mix;
	sound::mixer_settings settings = sound_plain_settings ( 2, 48000 );
	sound::voice_settings how;
	sound_take out ( 2, 256 );

	settings.voices = 512;
	settings.mixed_voices = 512;
	sound_fill_tone ( tone, 48000, 48000, 440.0, 0.001f );
	mix.start ( settings );
	how.looping = true;
	how.quality = sound::resample_quality::CUBIC;

	for ( int32_t i = 0; i < 512; i++ ) {

		how.pitch = 1.0f + static_cast < float > ( i % 7 ) * 0.01f;
		mix.play ( tone, how );

	}

	mix.mix_planes ( out.planes, 256 );

	int64_t began = os::clock_now ( );
	int32_t blocks = 40;

	for ( int32_t i = 0; i < blocks; i++ )
		mix.mix_planes ( out.planes, 256 );

	int64_t taken = os::clock_now ( ) - began;
	double audio_ns = static_cast < double > ( blocks ) * 256.0 / 48000.0 * 1e9;
	double share = static_cast < double > ( taken ) / audio_ns * 100.0;
	stock::writer line;

	line.add ( "512 resampled voices: " ).fixed ( share, 1 ).add ( "% of one core" );
	sound_note ( line.get ( ) );
	report.expect ( mix.counts ( ).mixed == 512, "every voice is mixed" );
	report.expect ( taken > 0, "the time is measured" );
	mix.finish ( );

}

void tests::mixer_tests ( suite& into ) {

	into.add ( "levels_match_known_values", levels_match_known_values );
	into.add ( "pan_law_keeps_power_constant", pan_law_keeps_power_constant );
	into.add ( "mixer_one_sine_equals_two_at_half_gain", mixer_one_sine_equals_two_at_half_gain );
	into.add ( "mixer_voice_is_silent_before_its_start_sample", mixer_voice_is_silent_before_its_start_sample );
	into.add ( "mixer_pan_keeps_output_power", mixer_pan_keeps_output_power );
	into.add ( "mixer_loops_without_a_seam", mixer_loops_without_a_seam );
	into.add ( "mixer_fades_move_in_bounded_steps", mixer_fades_move_in_bounded_steps );
	into.add ( "mixer_pause_holds_the_position_and_resume_continues", mixer_pause_holds_the_position_and_resume_continues );
	into.add ( "mixer_seek_moves_to_the_frame", mixer_seek_moves_to_the_frame );
	into.add ( "mixer_silent_voice_returns_at_the_right_position", mixer_silent_voice_returns_at_the_right_position );
	into.add ( "mixer_bus_plays_only_so_many_at_once", mixer_bus_plays_only_so_many_at_once );
	into.add ( "mixer_limiter_holds_the_peak", mixer_limiter_holds_the_peak );
	into.add ( "mixer_buses_apply_gain_mute_solo_and_sends", mixer_buses_apply_gain_mute_solo_and_sends );
	into.add ( "mixer_refuses_send_cycles_and_bad_voices", mixer_refuses_send_cycles_and_bad_voices );
	into.add ( "mixer_pitch_moves_through_the_clip_faster", mixer_pitch_moves_through_the_clip_faster );
	into.add ( "mixer_speed_keeps_the_pitch", mixer_speed_keeps_the_pitch );
	into.add ( "mixer_mix_never_allocates", mixer_mix_never_allocates );
	into.add ( "mixer_queue_keeps_order_across_threads", mixer_queue_keeps_order_across_threads );
	into.add ( "resampler_round_trip_keeps_a_sweep_clean", resampler_round_trip_keeps_a_sweep_clean );
	into.add ( "mixer_cost_is_measured", mixer_cost_is_measured );

}