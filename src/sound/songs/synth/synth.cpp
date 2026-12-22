#include "sound/songs/synth/synth.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void sound::synth_start ( song_synth& synth, const instrument_bank& bank, int32_t rate ) {

	synth.bank = &bank;
	synth.rate = rate;
	synth.started = 0;

	for ( synth_channel& each : synth.channels )
		each = synth_channel ( );

	for ( synth_voice& each : synth.voices )
		each.region = nullptr;

	resampler_prepare ( );

}

void sound::synth_take ( song_synth& synth, const note_event& one ) {

	synth_channel& channel = synth.channels [ one.channel ];

	switch ( one.act ) {

		case note_act::ON:

			synth_press ( synth, one.channel, one.which, one.value );

			break;

		case note_act::OFF:

			synth_lift ( synth, one.channel, one.which );

			break;

		case note_act::CONTROL:

			synth_control ( synth, one.channel, one.which, one.value );

			break;

		case note_act::PROGRAM:

			channel.program = one.value;

			break;

		case note_act::PRESSURE:

			channel.pressure = one.value;

			break;

		case note_act::BEND:

			channel.bend = one.value;

			break;

		default:

			break;

	}

}

void sound::synth_control ( song_synth& synth, int32_t channel, int32_t which, int32_t value ) {

	synth_channel& at = synth.channels [ channel ];

	switch ( which ) {

		case 0:

			at.bank = value;

			break;

		case 1:

			at.wheel = value;

			break;

		case 6:

			if ( at.setting == 0 )
				at.bend_cents = value * 100 + at.bend_cents % 100;
			else if ( at.setting == 1 )
				at.tuned = at.tuned / 100 * 100 + ( value - 64 ) * 100 / 64;
			else if ( at.setting == 2 )
				at.tuned = ( value - 64 ) * 100 + at.tuned % 100;

			break;

		case 7:

			at.volume = value;

			break;

		case 10:

			at.pan = value;

			break;

		case 11:

			at.expression = value;

			break;

		case 38:

			if ( at.setting == 0 )
				at.bend_cents = at.bend_cents / 100 * 100 + stock::min ( value, 99 );

			break;

		case 64:

			at.held = value >= 64;

			for ( synth_voice& each : synth.voices )
				if ( each.region && each.channel == channel && !each.down && !at.held )
					synth_release ( each );

			break;

		case 98:
		case 99:

			at.setting = 0x3fff;

			break;

		case 100:

			at.setting = ( at.setting & 0x3f80 ) | value;

			break;

		case 101:

			at.setting = ( at.setting & 0x7f ) | ( value << 7 );

			break;

		case 120:

			for ( synth_voice& each : synth.voices )
				if ( each.channel == channel )
					each.region = nullptr;

			break;

		case 121:

			at.wheel = 0;
			at.pressure = 0;
			at.expression = 127;
			at.bend = 8192;
			at.setting = 0x3fff;
			synth_control ( synth, channel, 64, 0 );

			break;

		case 123:

			for ( synth_voice& each : synth.voices )
				if ( each.region && each.channel == channel && each.down )
					synth_lift ( synth, channel, each.key );

			break;

		default:

			break;

	}

}

double sound::synth_seconds ( int32_t cents ) {

	return cents <= -32768 ? 0.0 : stock::pow ( 2.0, stock::clamp ( cents, -12000, 8000 ) / 1200.0 );

}

int32_t sound::synth_value ( const synth_voice& voice, bank_value which ) {

	return voice.region->values [ static_cast < int32_t > ( which ) ];

}

sound::synth_voice& sound::synth_free ( song_synth& synth ) {

	synth_voice* worst = synth.voices;

	for ( synth_voice& each : synth.voices ) {

		if ( !each.region )
			return each;

		bool leaving = each.level.stage == synth_stage::RELEASE;
		bool worst_leaving = worst->level.stage == synth_stage::RELEASE;

		if ( leaving != worst_leaving ? leaving : leaving ? each.level.fall > worst->level.fall : each.order < worst->order )
			worst = &each;

	}

	return *worst;

}

void sound::synth_press ( song_synth& synth, int32_t channel, int32_t key, int32_t force ) {

	const synth_channel& at = synth.channels [ channel ];
	const bank_preset* preset = bank_find ( *synth.bank, channel == NOTES_DRUMS ? BANK_DRUMS : at.bank, at.program );
	int64_t order = ++synth.started;

	synth_lift ( synth, channel, key );

	for ( int32_t i = 0; preset && i < preset->count; i++ ) {

		const bank_region& region = synth.bank->regions [ preset->first + i ];
		int32_t chokes = region.values [ static_cast < int32_t > ( bank_value::CHOKES ) ];

		if ( key < region.keys [ 0 ] || key > region.keys [ 1 ] || force < region.forces [ 0 ] || force > region.forces [ 1 ] )
			continue;

		for ( synth_voice& each : synth.voices ) {

			if ( chokes == 0 || !each.region || each.order == order || each.channel != channel || synth_value ( each, bank_value::CHOKES ) != chokes )
				continue;

			synth_release ( each );
			each.level.shape.release = SYNTH_CHOKE;

		}

		synth_voice& voice = synth_free ( synth );
		int32_t set_force = region.values [ static_cast < int32_t > ( bank_value::FORCE ) ];

		voice.region = &region;
		voice.channel = channel;
		voice.key = key;
		voice.force = set_force >= 0 && set_force <= 127 ? set_force : force;
		voice.order = order;
		synth_begin ( voice );

	}

}

void sound::synth_begin ( synth_voice& voice ) {

	double level_hold = ( 60 - voice.key ) * synth_value ( voice, bank_value::LEVEL_HOLD_KEY );
	double level_decay = ( 60 - voice.key ) * synth_value ( voice, bank_value::LEVEL_DECAY_KEY );
	double sweep_hold = ( 60 - voice.key ) * synth_value ( voice, bank_value::SWEEP_HOLD_KEY );
	double sweep_decay = ( 60 - voice.key ) * synth_value ( voice, bank_value::SWEEP_DECAY_KEY );

	voice.down = true;
	voice.turned = false;
	voice.filtered = false;
	voice.at = 0.0;
	voice.gains [ 0 ] = voice.gains [ 1 ] = 0.0f;
	voice.filter = biquad ( );
	voice.level = synth_ramp ( );
	voice.level.shape.delay = synth_seconds ( synth_value ( voice, bank_value::LEVEL_DELAY ) );
	voice.level.shape.attack = synth_seconds ( synth_value ( voice, bank_value::LEVEL_ATTACK ) );
	voice.level.shape.hold = synth_seconds ( synth_value ( voice, bank_value::LEVEL_HOLD ) ) * stock::pow ( 2.0, level_hold / 1200.0 );
	voice.level.shape.decay = synth_seconds ( synth_value ( voice, bank_value::LEVEL_DECAY ) ) * stock::pow ( 2.0, level_decay / 1200.0 );
	voice.level.shape.sustain = stock::clamp ( synth_value ( voice, bank_value::LEVEL_SUSTAIN ) / 10.0, 0.0, SYNTH_FALL_MOST );
	voice.level.shape.release = synth_seconds ( synth_value ( voice, bank_value::LEVEL_RELEASE ) );
	voice.sweep = synth_ramp ( );
	voice.sweep.shape.delay = synth_seconds ( synth_value ( voice, bank_value::SWEEP_DELAY ) );
	voice.sweep.shape.attack = synth_seconds ( synth_value ( voice, bank_value::SWEEP_ATTACK ) );
	voice.sweep.shape.hold = synth_seconds ( synth_value ( voice, bank_value::SWEEP_HOLD ) ) * stock::pow ( 2.0, sweep_hold / 1200.0 );
	voice.sweep.shape.decay = synth_seconds ( synth_value ( voice, bank_value::SWEEP_DECAY ) ) * stock::pow ( 2.0, sweep_decay / 1200.0 );
	voice.sweep.shape.sustain = stock::clamp ( synth_value ( voice, bank_value::SWEEP_SUSTAIN ) / 10.0, 0.0, SYNTH_FALL_MOST );
	voice.sweep.shape.release = synth_seconds ( synth_value ( voice, bank_value::SWEEP_RELEASE ) );
	voice.shake = { synth_seconds ( synth_value ( voice, bank_value::SHAKE_DELAY ) ), SYNTH_NOTE_HERTZ * stock::pow ( 2.0, synth_value ( voice, bank_value::SHAKE_RATE ) / 1200.0 ), 0.0 };
	voice.waver = { synth_seconds ( synth_value ( voice, bank_value::WAVER_DELAY ) ), SYNTH_NOTE_HERTZ * stock::pow ( 2.0, synth_value ( voice, bank_value::WAVER_RATE ) / 1200.0 ), 0.0 };

}

void sound::synth_release ( synth_voice& voice ) {

	voice.down = false;

	synth_ramp* ramps [ 2 ] = { &voice.level, &voice.sweep };

	for ( synth_ramp* ramp : ramps ) {

		if ( ramp->stage >= synth_stage::RELEASE )
			continue;

		ramp->stage = synth_stage::RELEASE;
		ramp->elapsed = 0.0;

	}

}

void sound::synth_lift ( song_synth& synth, int32_t channel, int32_t key ) {

	for ( synth_voice& each : synth.voices ) {

		if ( !each.region || !each.down || each.channel != channel || each.key != key )
			continue;

		each.down = false;

		if ( !synth.channels [ channel ].held )
			synth_release ( each );

	}

}

void sound::synth_rest ( song_synth& synth ) {

	for ( synth_channel& each : synth.channels )
		each.held = false;

	for ( synth_voice& each : synth.voices )
		if ( each.region )
			synth_release ( each );

}

bool sound::synth_sounds ( const song_synth& synth ) {

	for ( const synth_voice& each : synth.voices )
		if ( each.region )
			return true;

	return false;

}

double sound::synth_ramp_run ( synth_ramp& ramp, double seconds, bool decibels ) {

	const synth_shape& shape = ramp.shape;
	const double lengths [ 3 ] = { shape.delay, shape.attack, shape.hold };

	ramp.elapsed += seconds;

	while ( ramp.stage < synth_stage::DECAY && ramp.elapsed >= lengths [ static_cast < int32_t > ( ramp.stage ) ] ) {

		ramp.elapsed -= lengths [ static_cast < int32_t > ( ramp.stage ) ];
		ramp.stage = static_cast < synth_stage > ( static_cast < int32_t > ( ramp.stage ) + 1 );
		seconds = ramp.elapsed;

	}

	if ( ramp.stage == synth_stage::DELAY ) {

		ramp.fall = SYNTH_FALL_MOST;

		return 0.0;

	}

	if ( ramp.stage == synth_stage::ATTACK ) {

		double rise = ramp.elapsed / shape.attack;

		if ( !decibels )
			rise = stock::clamp ( 1.0 + 40.0 / 96.0 * stock::log10 ( stock::max ( rise, 1.0e-6 ) ), 0.0, 1.0 );

		ramp.fall = decibels ? stock::min ( -20.0 * stock::log10 ( stock::max ( rise, 1.0e-6 ) ), SYNTH_FALL_MOST ) : ( 1.0 - rise ) * SYNTH_FALL_MOST;

		return rise;

	}

	if ( ramp.stage == synth_stage::HOLD )
		ramp.fall = 0.0;

	if ( ramp.stage == synth_stage::DECAY ) {

		ramp.fall = SYNTH_FALL_MOST * ramp.elapsed / shape.decay;

		if ( ramp.fall >= shape.sustain )
			ramp.stage = synth_stage::SUSTAIN;

	}

	if ( ramp.stage == synth_stage::SUSTAIN )
		ramp.fall = shape.sustain;

	if ( ramp.stage == synth_stage::RELEASE )
		ramp.fall += SYNTH_FALL_MOST * seconds / shape.release;

	if ( ramp.fall >= SYNTH_FALL_MOST ) {

		ramp.fall = SYNTH_FALL_MOST;
		ramp.stage = synth_stage::DONE;

		return 0.0;

	}

	return decibels ? stock::pow ( 10.0, ramp.fall * -0.05 ) : 1.0 - ramp.fall / SYNTH_FALL_MOST;

}

double sound::synth_wave_run ( synth_wave& wave, double seconds ) {

	if ( wave.wait > 0.0 ) {

		wave.wait -= seconds;

		return 0.0;

	}

	wave.phase += wave.pitch * seconds;
	wave.phase -= stock::floor ( wave.phase );

	return wave.phase < 0.25 ? wave.phase * 4.0 : wave.phase < 0.75 ? 2.0 - wave.phase * 4.0 : wave.phase * 4.0 - 4.0;

}

void sound::synth_run ( song_synth& synth, float* left, float* right, int32_t frames ) {

	for ( int32_t at = 0; at < frames; at += SYNTH_BLOCK )
		for ( synth_voice& each : synth.voices )
			if ( each.region )
				synth_voice_run ( synth, each, left + at, right + at, stock::min ( frames - at, SYNTH_BLOCK ) );

}

void sound::synth_voice_run ( song_synth& synth, synth_voice& voice, float* left, float* right, int32_t frames ) {

	const synth_channel& at = synth.channels [ voice.channel ];
	double seconds = static_cast < double > ( frames ) / synth.rate;
	double level = synth_ramp_run ( voice.level, seconds, true );
	double sweep = synth_ramp_run ( voice.sweep, seconds, false );
	double shake = synth_wave_run ( voice.shake, seconds );
	double waver = synth_wave_run ( voice.waver, seconds );
	int32_t set_key = synth_value ( voice, bank_value::KEY );
	int32_t key = set_key >= 0 && set_key <= 127 ? set_key : voice.key;
	double wheel = ( at.wheel + at.pressure ) * 50.0 / 127.0;
	double cents = ( key - voice.region->root ) * synth_value ( voice, bank_value::SCALE ) + synth_value ( voice, bank_value::COARSE ) * 100 + synth_value ( voice, bank_value::FINE ) + voice.region->tuned + at.tuned + ( at.bend - 8192 ) * at.bend_cents / 8192.0 + shake * synth_value ( voice, bank_value::SHAKE_PITCH ) + waver * ( synth_value ( voice, bank_value::WAVER_PITCH ) + wheel ) + sweep * synth_value ( voice, bank_value::SWEEP_PITCH );
	double cut = synth_value ( voice, bank_value::CUT ) + shake * synth_value ( voice, bank_value::SHAKE_CUT ) + sweep * synth_value ( voice, bank_value::SWEEP_CUT );
	double quiet = ( synth_value ( voice, bank_value::SOFTER ) - shake * synth_value ( voice, bank_value::SHAKE_LEVEL ) ) * -0.005;
	double loud = static_cast < double > ( voice.force * at.volume * at.expression ) / ( 127.0 * 127.0 * 127.0 );
	double pan = stock::clamp ( synth_value ( voice, bank_value::PAN ) / 1000.0 + ( at.pan - 64 ) / 127.0 + 0.5, 0.0, 1.0 ) * stock::pi * 0.5;
	double gain = level * stock::pow ( 10.0, quiet ) * loud * loud * SYNTH_LEVEL;
	float gains [ 2 ] = { static_cast < float > ( gain * stock::cos ( pan ) ), static_cast < float > ( gain * stock::sin ( pan ) ) };
	float samples [ SYNTH_BLOCK ];
	float* plane = samples;
	bool goes = synth_fetch ( synth, voice, stock::min ( stock::pow ( 2.0, cents / 1200.0 ) * voice.region->rate / synth.rate, SYNTH_STEP_MOST ), samples, frames );

	if ( cut < SYNTH_CUT_OPEN || voice.filtered ) {

		double sharp = stock::pow ( 10.0, ( stock::clamp ( synth_value ( voice, bank_value::SHARP ), 0, 960 ) / 10.0 - 3.0102999566 ) * 0.05 );

		voice.filter.design ( biquad_shape::LOW_PASS, stock::min ( SYNTH_NOTE_HERTZ * stock::pow ( 2.0, stock::clamp ( cut, 1500.0, 14000.0 ) / 1200.0 ), synth.rate * 0.45 ), sharp, 0.0, synth.rate );
		voice.filter.process ( &plane, 1, frames );
		voice.filtered = true;

	}

	for ( int32_t i = 0; i < frames; i++ ) {

		float share = static_cast < float > ( i + 1 ) / static_cast < float > ( frames );

		left [ i ] += samples [ i ] * ( voice.gains [ 0 ] + ( gains [ 0 ] - voice.gains [ 0 ] ) * share );
		right [ i ] += samples [ i ] * ( voice.gains [ 1 ] + ( gains [ 1 ] - voice.gains [ 1 ] ) * share );

	}

	voice.gains [ 0 ] = gains [ 0 ];
	voice.gains [ 1 ] = gains [ 1 ];

	if ( !goes || voice.level.stage == synth_stage::DONE )
		voice.region = nullptr;

}

bool sound::synth_fetch ( const song_synth& synth, synth_voice& voice, double step, float* out, int32_t frames ) {

	const bank_region& region = *voice.region;
	int32_t mode = synth_value ( voice, bank_value::MODES ) & 3;
	bool loops = mode == 1 || ( mode == 3 && voice.level.stage < synth_stage::RELEASE );
	int32_t from = region.loop_start - region.start;
	int32_t to = region.loop_end - region.start;
	int32_t length = region.end - region.start;
	int32_t base = static_cast < int32_t > ( voice.at );
	uint64_t position = static_cast < uint64_t > ( ( voice.at - base ) * static_cast < double > ( RESAMPLER_UNIT ) );
	uint64_t pace = static_cast < uint64_t > ( step * static_cast < double > ( RESAMPLER_UNIT ) );
	int32_t count = static_cast < int32_t > ( ( position + pace * static_cast < uint64_t > ( frames ) ) >> 32 ) + RESAMPLER_TAPS;
	float window [ SYNTH_WINDOW ];
	const float* input = window + RESAMPLER_BEFORE;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t place = base - RESAMPLER_BEFORE + i;

		if ( loops && place >= to )
			place = from + ( place - to ) % ( to - from );
		else if ( voice.turned && loops && place < from )
			place += to - from;

		window [ i ] = place < 0 || place >= length ? 0.0f : static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( synth.bank->samples + ( static_cast < int64_t > ( region.start ) + place ) * 2 ) ) ) / 32768.0f;

	}

	resample_sinc ( &input, &out, 1, frames, position, pace );
	voice.at += step * frames;

	if ( loops && voice.at >= to ) {

		voice.at = from + stock::fmod ( voice.at - to, static_cast < double > ( to - from ) );
		voice.turned = true;

	}

	return loops || voice.at < length;

}