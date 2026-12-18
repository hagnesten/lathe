#include "samples/ember/sounds/sounds.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"

bool ember::sounds_make ( sound_bank& bank ) {

	stock::random_state random = stock::random_seeded ( 0x534F554E44ull );
	const int32_t rate = SOUNDS_RATE;

	if ( !bank.spark.make ( 1, rate, rate / 4 ) || !bank.hit.make ( 1, rate, rate * 2 / 5 ) || !bank.dash.make ( 1, rate, rate / 4 ) )
		return false;

	if ( !bank.level.make ( 1, rate, rate * 3 / 5 ) || !bank.over.make ( 1, rate, rate * 3 / 2 ) || !bank.hum.make ( 1, rate, rate * SOUNDS_HUM_SECONDS ) )
		return false;

	sounds_tone ( bank.spark.plane ( 0 ), bank.spark.frames, 0.0, 1318.51, 0.25, 16.0, 1.0f );
	sounds_tone ( bank.spark.plane ( 0 ), bank.spark.frames, 0.0, 2637.02, 0.12, 30.0, 0.25f );
	sounds_glide ( bank.hit.plane ( 0 ), bank.hit.frames, 150.0, 55.0, 0.4, 7.0, 1.0f );
	sounds_noise ( bank.hit.plane ( 0 ), bank.hit.frames, random, 0.4, 0.002, 14.0, 0.5f, 0.05f, 0.6f );
	sounds_noise ( bank.dash.plane ( 0 ), bank.dash.frames, random, 0.25, 0.03, 12.0, 0.02f, 0.4f, 1.0f );

	const double rising [ 4 ] = { 523.25, 659.25, 783.99, 1046.5 };
	const double falling [ 4 ] = { 523.25, 392.0, 329.63, 261.63 };

	for ( int32_t i = 0; i < 4; i++ ) {

		sounds_tone ( bank.level.plane ( 0 ), bank.level.frames, 0.07 * i, rising [ i ], 0.38, 9.0, 0.8f );
		sounds_tone ( bank.over.plane ( 0 ), bank.over.frames, 0.22 * i, falling [ i ], 0.8, 4.0, 0.8f );

	}

	sounds_hum ( bank.hum.plane ( 0 ), bank.hum.frames );
	bank.hum.set_loop ( 0, bank.hum.frames );

	sound::clip* every [ 6 ] = { &bank.spark, &bank.hit, &bank.dash, &bank.level, &bank.over, &bank.hum };

	for ( sound::clip* one : every )
		sounds_peak ( one->plane ( 0 ), one->frames, SOUNDS_PEAK );

	return true;

}

void ember::sounds_tone ( float* into, int32_t frames, double start, double frequency, double length, double decay, float level ) {

	int32_t first = static_cast < int32_t > ( start * SOUNDS_RATE );
	int32_t count = stock::min ( frames - first, static_cast < int32_t > ( length * SOUNDS_RATE ) );
	double turn = stock::tau * frequency / SOUNDS_RATE;
	double step_cos = stock::cos ( turn );
	double step_sin = stock::sin ( turn );
	double fade = stock::exp ( -decay / SOUNDS_RATE );
	double c = 1.0;
	double s = 0.0;
	double envelope = 1.0;

	for ( int32_t i = 0; i < count; i++ ) {

		double t = static_cast < double > ( i ) / SOUNDS_RATE;
		double attack = stock::min ( 1.0, t / 0.004 );
		double release = stock::min ( 1.0, ( length - t ) / 0.01 );
		double second = 2.0 * s * c;
		double third = s * ( 3.0 - 4.0 * s * s );

		into [ first + i ] += static_cast < float > ( ( s + 0.25 * second + 0.08 * third ) * envelope * attack * release * level );

		double next_c = c * step_cos - s * step_sin;

		s = s * step_cos + c * step_sin;
		c = next_c;
		envelope *= fade;

	}

}

void ember::sounds_glide ( float* into, int32_t frames, double from, double to, double length, double decay, float level ) {

	int32_t count = stock::min ( frames, static_cast < int32_t > ( length * SOUNDS_RATE ) );
	double fade = stock::exp ( -decay / SOUNDS_RATE );
	double envelope = 1.0;
	double phase = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {

		double t = static_cast < double > ( i ) / SOUNDS_RATE;
		double frequency = from + ( to - from ) * ( t / length );
		double attack = stock::min ( 1.0, t / 0.003 );
		double release = stock::min ( 1.0, ( length - t ) / 0.02 );

		into [ i ] += static_cast < float > ( stock::sin ( phase ) * envelope * attack * release * level );
		phase += stock::tau * frequency / SOUNDS_RATE;

		if ( phase > stock::tau )
			phase -= stock::tau;

		envelope *= fade;

	}

}

void ember::sounds_noise ( float* into, int32_t frames, stock::random_state& random, double length, double attack, double decay, float smooth_from, float smooth_to, float level ) {

	int32_t count = stock::min ( frames, static_cast < int32_t > ( length * SOUNDS_RATE ) );
	double fade = stock::exp ( -decay / SOUNDS_RATE );
	double envelope = 1.0;
	float held = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		double t = static_cast < double > ( i ) / SOUNDS_RATE;
		float smooth = stock::lerp ( smooth_from, smooth_to, static_cast < float > ( t / length ) );
		double rise = stock::min ( 1.0, t / attack );
		double release = stock::min ( 1.0, ( length - t ) / 0.02 );

		held += smooth * ( stock::random_between ( random, -1.0f, 1.0f ) - held );
		into [ i ] += static_cast < float > ( held * envelope * rise * release * level );
		envelope *= fade;

	}

}

void ember::sounds_hum ( float* into, int32_t frames ) {

	const double tones [ 3 ] = { 55.0, 82.5, 110.0 };
	const double weights [ 3 ] = { 0.5, 0.3, 0.15 };
	const double swells [ 3 ] = { 0.125, 0.25, 0.375 };

	for ( int32_t k = 0; k < 3; k++ ) {

		double turn = stock::tau * tones [ k ] / SOUNDS_RATE;
		double swell_turn = stock::tau * swells [ k ] / SOUNDS_RATE;
		double step_cos = stock::cos ( turn );
		double step_sin = stock::sin ( turn );
		double swell_cos = stock::cos ( swell_turn );
		double swell_sin = stock::sin ( swell_turn );
		double c = 1.0;
		double s = 0.0;
		double sc = 1.0;
		double ss = 0.0;

		for ( int32_t i = 0; i < frames; i++ ) {

			into [ i ] += static_cast < float > ( s * weights [ k ] * ( 0.7 + 0.3 * sc ) );

			double next_c = c * step_cos - s * step_sin;
			double next_sc = sc * swell_cos - ss * swell_sin;

			s = s * step_cos + c * step_sin;
			c = next_c;
			ss = ss * swell_cos + sc * swell_sin;
			sc = next_sc;

		}

	}

}

void ember::sounds_peak ( float* into, int32_t frames, float peak ) {

	float most = 0.0f;

	for ( int32_t i = 0; i < frames; i++ )
		most = stock::max ( most, stock::abs ( into [ i ] ) );

	if ( most <= 0.0f )
		return;

	float gain = peak / most;

	for ( int32_t i = 0; i < frames; i++ )
		into [ i ] *= gain;

}

bool ember::speaker_open ( speaker& out ) {

	out.stream = os::sound_open_output ( nullptr, 1, speaker_fill, &out );

	if ( !out.stream )
		return false;

	os::sound_stream_facts facts = os::sound_facts ( out.stream );
	sound::mixer_settings wanted;

	wanted.channels = stock::clamp ( facts.channels, 1, MIXER_CHANNELS_MOST );
	wanted.sample_rate = facts.sample_rate;
	wanted.voices = 64;
	wanted.real_voices = 32;
	wanted.buses = 4;

	if ( !out.mixer.start ( wanted ) || !os::sound_start ( out.stream ) ) {

		os::sound_close ( out.stream );
		out.stream = nullptr;
		out.mixer.finish ( );

		return false;

	}

	out.open = true;

	return true;

}

void ember::speaker_close ( speaker& out ) {

	if ( out.stream ) {

		os::sound_stop ( out.stream );
		os::sound_close ( out.stream );

	}

	out.stream = nullptr;
	out.open = false;
	out.mixer.finish ( );

}

void ember::speaker_fill ( void* given, float* frames, int32_t frame_count, int32_t channels ) {

	speaker* out = static_cast < speaker* > ( given );

	if ( out->mixer.started ( ) && channels == out->mixer.settings.channels ) {

		out->mixer.mix ( frames, frame_count );

		return;

	}

	stock::bytes_zero ( frames, static_cast < int64_t > ( frame_count ) * channels * 4 );

}

void ember::speaker_hum ( speaker& out, const sound_bank& bank, float volume ) {

	if ( !out.open )
		return;

	if ( !out.hum.valid ( ) || !out.mixer.playing ( out.hum ) ) {

		sound::voice_settings how;

		how.volume = 0.0f;
		how.looping = true;
		how.priority = 10;
		out.hum = out.mixer.play ( bank.hum, how );

	}

	out.mixer.set_volume ( out.hum, volume, 4800 );

}

void ember::speaker_events ( speaker& out, const sound_bank& bank, const arena& state ) {

	if ( !out.open || state.events == 0 )
		return;

	const float steps [ ARENA_COMBO_MOST ] = { 1.0f, 1.12246f, 1.25992f, 1.33484f, 1.49831f };
	sound::voice_settings how;

	how.pan = stock::clamp ( ( state.player.x / ARENA_WIDTH * 2.0f - 1.0f ) * 0.6f, -1.0f, 1.0f );

	if ( state.events & ARENA_EVENT_SPARK ) {

		how.volume = 0.45f;
		how.pitch = steps [ stock::clamp ( state.combo - 1, 0, ARENA_COMBO_MOST - 1 ) ];
		out.mixer.play ( bank.spark, how );
		how.pitch = 1.0f;

	}

	if ( state.events & ARENA_EVENT_HIT ) {

		how.volume = 0.8f;
		out.mixer.play ( bank.hit, how );

	}

	if ( state.events & ARENA_EVENT_DASH ) {

		how.volume = 0.4f;
		out.mixer.play ( bank.dash, how );

	}

	if ( state.events & ARENA_EVENT_LEVEL ) {

		how.volume = 0.5f;
		how.pan = 0.0f;
		out.mixer.play ( bank.level, how );

	}

	if ( state.events & ARENA_EVENT_OVER ) {

		how.volume = 0.7f;
		how.pan = 0.0f;
		out.mixer.play ( bank.over, how );

	}

}