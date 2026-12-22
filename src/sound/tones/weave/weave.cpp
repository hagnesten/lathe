#include "sound/tones/weave/weave.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool sound::weave_make ( const tone& from, const stock::list < const clip* >& files, int32_t rate, block_kind& out, stock::text& why ) {

	weave_state state;
	stock::list < weave_step > steps;
	stock::list < weave_grain > grains;
	stock::list < int32_t > waves;

	if ( from.out [ 0 ].empty ( ) ) {

		why = stock::text ( "the tone has no out" );

		return false;

	}

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		if ( from.nodes [ n ].kind != tone_kind::GRAINS || ( files [ n ] && files [ n ]->frames > 1 ) )
			continue;

		why = stock::writer ( ).add ( "the grains " ).add ( from.nodes [ n ].name ).add ( " have no sound to play" ).take ( );

		return false;

	}

	out.shared.clear ( );

	for ( const tone_wave& one : from.waves ) {

		waves.push ( out.shared.count ( ) );
		weave_wave ( one, out.shared );

	}

	state.steps = from.nodes.count ( );
	state.steps_at = static_cast < int32_t > ( sizeof ( weave_state ) );

	int32_t grains_at = state.steps_at + state.steps * static_cast < int32_t > ( sizeof ( weave_step ) );

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		const tone_node& node = from.nodes [ n ];
		const tone_about& about = tone_abouts [ static_cast < int32_t > ( node.kind ) ];
		weave_step step;

		step.kind = node.kind;
		step.count = about.count;
		step.held [ 0 ] = node.kind == tone_kind::STEPS || node.kind == tone_kind::GRAINS ? 1.0 : 0.0;

		for ( int32_t i = 0; i < about.count; i++ ) {

			const tone_input& input = node.inputs [ i ];
			int32_t knob = tone_find_knob ( from, input.source.get ( ) );

			step.inputs [ i ].source = input.source.empty ( ) ? WEAVE_NONE : knob >= 0 ? WEAVE_KNOB - knob : tone_find ( from, input.source.get ( ) );
			step.inputs [ i ].times = input.times;
			step.inputs [ i ].plus = input.plus;
			step.inputs [ i ].least = about.inputs [ i ].least;
			step.inputs [ i ].most = about.inputs [ i ].most;

		}

		if ( node.kind == tone_kind::WAVE )
			step.table = waves [ tone_find_wave ( from, node.from.get ( ) ) ];

		if ( node.kind == tone_kind::GRAINS ) {

			const clip* file = files [ n ];

			step.table = out.shared.count ( );
			step.table_frames = file->frames;
			step.ratio = static_cast < float > ( file->sample_rate ) / static_cast < float > ( rate );
			step.grains = grains_at + grains.count ( ) * static_cast < int32_t > ( sizeof ( weave_grain ) );
			grains.resize ( grains.count ( ) + WEAVE_GRAINS );

			for ( int32_t i = 0; i < file->frames; i++ ) {

				float sum = 0.0f;

				for ( int32_t c = 0; c < file->channels; c++ )
					sum += file->plane ( c ) [ i ];

				out.shared.push ( sum / static_cast < float > ( file->channels ) );

			}

		}

		steps.push ( step );

	}

	state.lanes_at = grains_at + grains.count ( ) * static_cast < int32_t > ( sizeof ( weave_grain ) );
	state.outs [ 0 ] = tone_find ( from, from.out [ 0 ].get ( ) );
	state.outs [ 1 ] = from.out [ 1 ].empty ( ) ? state.outs [ 0 ] : tone_find ( from, from.out [ 1 ].get ( ) );
	state.knobs = from.knobs.count ( );
	state.frames = static_cast < int32_t > ( from.seconds * static_cast < float > ( rate ) );
	state.rate = static_cast < float > ( rate );
	state.shared = out.shared.data ( );
	out.channels = from.out [ 1 ].empty ( ) ? 1 : 2;
	out.knob_count = state.knobs;

	for ( int32_t k = 0; k < state.knobs; k++ ) {

		const tone_knob& knob = from.knobs [ k ];

		out.knobs [ k ].name = knob.name;
		out.knobs [ k ].offset = static_cast < int32_t > ( reinterpret_cast < uint8_t* > ( &state.values [ k ] ) - reinterpret_cast < uint8_t* > ( &state ) );
		out.knobs [ k ].least = knob.least;
		out.knobs [ k ].most = knob.most;
		out.knobs [ k ].usual = knob.usual;

	}

	out.seed = static_cast < int32_t > ( reinterpret_cast < uint8_t* > ( &state.chance ) - reinterpret_cast < uint8_t* > ( &state ) );
	state.chance = stock::random_seeded ( 1 );
	out.defaults.resize ( state.lanes_at + state.steps * BLOCK_CHUNK * static_cast < int32_t > ( sizeof ( float ) ) );
	stock::bytes_zero ( out.defaults.data ( ), out.defaults.count ( ) );
	stock::bytes_copy ( out.defaults.data ( ), &state, sizeof ( state ) );
	stock::bytes_copy ( out.defaults.data ( ) + state.steps_at, steps.data ( ), steps.count ( ) * static_cast < int64_t > ( sizeof ( weave_step ) ) );
	stock::bytes_copy ( out.defaults.data ( ) + grains_at, grains.data ( ), grains.count ( ) * static_cast < int64_t > ( sizeof ( weave_grain ) ) );
	out.run = weave_run;

	return true;

}

void sound::weave_wave ( const tone_wave& from, stock::list < float >& out ) {

	for ( int32_t level = 0; level < WEAVE_WAVE_LEVELS; level++ ) {

		int32_t parts = stock::min ( from.parts.count ( ), TONE_PARTS_MOST >> level );

		for ( int32_t i = -1; i < WEAVE_WAVE_FRAMES + WEAVE_WAVE_GUARD - 1; i++ ) {

			double sum = 0.0;

			for ( int32_t p = 0; p < parts; p++ )
				sum += static_cast < double > ( from.parts [ p ] ) * stock::sin ( stock::tau * ( ( ( i + WEAVE_WAVE_FRAMES ) * ( p + 1 ) ) % WEAVE_WAVE_FRAMES ) / WEAVE_WAVE_FRAMES );

			out.push ( static_cast < float > ( sum ) );

		}

	}

}

void sound::weave_run ( void* self, lathe::sound_span& span ) {

	weave_state& state = *static_cast < weave_state* > ( self );
	const float* lanes = reinterpret_cast < const float* > ( static_cast < uint8_t* > ( self ) + state.lanes_at );
	float fade = stock::max ( WEAVE_FADE_SECONDS * state.rate, 1.0f );

	if ( span.frame == 0 )
		for ( int32_t k = 0; k < state.knobs; k++ )
			state.before [ k ] = state.values [ k ];

	for ( int32_t at = 0; at < span.frames; at += BLOCK_CHUNK ) {

		int32_t frames = stock::min ( span.frames - at, BLOCK_CHUNK );
		int64_t frame = span.frame + at;

		weave_chunk ( state, frame, frames );

		for ( int32_t c = 0; c < span.channels; c++ ) {

			const float* from = lanes + state.outs [ c & 1 ] * BLOCK_CHUNK;

			for ( int32_t i = 0; i < frames; i++ )
				span.samples [ c ] [ at + i ] = from [ i ] * ( state.frames > 0 ? stock::clamp ( static_cast < float > ( state.frames - frame - i ) / fade, 0.0f, 1.0f ) : 1.0f );

		}

	}

	span.ended = state.frames > 0 && span.frame + span.frames >= state.frames;

}

void sound::weave_chunk ( weave_state& state, int64_t frame, int32_t frames ) {

	uint8_t* memory = reinterpret_cast < uint8_t* > ( &state );
	weave_step* steps = reinterpret_cast < weave_step* > ( memory + state.steps_at );
	float* lanes = reinterpret_cast < float* > ( memory + state.lanes_at );
	float knobs [ BLOCK_KNOBS_MOST ] [ BLOCK_CHUNK ];
	float inputs [ TONE_INPUTS_MOST ] [ BLOCK_CHUNK ];

	for ( int32_t k = 0; k < state.knobs; k++ ) {

		for ( int32_t i = 0; i < frames; i++ )
			knobs [ k ] [ i ] = state.before [ k ] + ( state.values [ k ] - state.before [ k ] ) * static_cast < float > ( i + 1 ) / static_cast < float > ( frames );

		state.before [ k ] = state.values [ k ];

	}

	for ( int32_t s = 0; s < state.steps; s++ ) {

		weave_part part;

		part.state = &state;
		part.step = steps + s;
		part.out = lanes + s * BLOCK_CHUNK;
		part.frame = frame;
		part.frames = frames;

		for ( int32_t i = 0; i < steps [ s ].count; i++ ) {

			int32_t source = steps [ s ].inputs [ i ].source;

			weave_gather ( state, steps [ s ].inputs [ i ], source <= WEAVE_KNOB ? knobs [ WEAVE_KNOB - source ] : nullptr, frames, inputs [ i ] );
			part.inputs [ i ] = inputs [ i ];

		}

		weave_step_run ( part );

	}

}

void sound::weave_gather ( const weave_state& state, const weave_input& from, const float* knob, int32_t frames, float* out ) {

	const float* lanes = reinterpret_cast < const float* > ( reinterpret_cast < const uint8_t* > ( &state ) + state.lanes_at );
	const float* source = knob ? knob : from.source >= 0 ? lanes + from.source * BLOCK_CHUNK : nullptr;

	for ( int32_t i = 0; i < frames; i++ )
		out [ i ] = stock::clamp ( source ? source [ i ] * from.times + from.plus : from.plus, from.least, from.most );

}

void sound::weave_step_run ( weave_part& part ) {

	const float* const* in = part.inputs;

	switch ( part.step->kind ) {

		case tone_kind::NOISE:

			for ( int32_t i = 0; i < part.frames; i++ )
				part.out [ i ] = stock::random_between ( part.state->chance, -1.0f, 1.0f ) * in [ 0 ] [ i ];

			break;

		case tone_kind::MIX:

			for ( int32_t i = 0; i < part.frames; i++ )
				part.out [ i ] = ( in [ 0 ] [ i ] + in [ 1 ] [ i ] + in [ 2 ] [ i ] + in [ 3 ] [ i ] ) * in [ 4 ] [ i ];

			break;

		case tone_kind::BEND:

			for ( int32_t i = 0; i < part.frames; i++ )
				part.out [ i ] = in [ 0 ] [ i ] * ( 1.0f + in [ 1 ] [ i ] ) / ( 1.0f + in [ 1 ] [ i ] * stock::abs ( in [ 0 ] [ i ] ) );

			break;

		case tone_kind::STEPS:

			for ( int32_t i = 0; i < part.frames; i++ ) {

				if ( part.step->held [ 0 ] >= 1.0 ) {

					part.step->held [ 0 ] -= stock::floor ( part.step->held [ 0 ] );
					part.step->held [ 1 ] = static_cast < double > ( stock::random_unit ( part.state->chance ) );

				}

				part.out [ i ] = in [ 1 ] [ i ] + ( in [ 2 ] [ i ] - in [ 1 ] [ i ] ) * static_cast < float > ( part.step->held [ 1 ] );
				part.step->held [ 0 ] += static_cast < double > ( in [ 0 ] [ i ] / part.state->rate );

			}

			break;

		case tone_kind::LINE:
		case tone_kind::ENVELOPE:

			weave_shape ( part );

			break;

		case tone_kind::LOWPASS:
		case tone_kind::HIGHPASS:
		case tone_kind::BANDPASS:

			weave_filter ( part );

			break;

		case tone_kind::GRAINS:

			weave_grains_run ( part );

			break;

		default:

			weave_sweep ( part );

			break;

	}

}

void sound::weave_sweep ( weave_part& part ) {

	const float* const* in = part.inputs;
	const float* level = in [ part.step->count - 1 ];
	float rate = part.state->rate;

	for ( int32_t i = 0; i < part.frames; i++ ) {

		float pitch = in [ 0 ] [ i ];
		double phase = weave_turn ( part.step->held [ 0 ], pitch, rate );
		float made = 0.0f;

		if ( part.step->kind == tone_kind::SAW ) {

			float round = static_cast < float > ( phase );

			made = 2.0f * round - 1.0f - weave_corner ( round, pitch / rate );

		} else if ( part.step->kind == tone_kind::SQUARE ) {

			float round = static_cast < float > ( phase );
			float since = round - in [ 1 ] [ i ];

			made = since < 0.0f ? 1.0f : -1.0f;
			made += weave_corner ( round, pitch / rate ) - weave_corner ( since < 0.0f ? since + 1.0f : since, pitch / rate );

		} else {

			phase += static_cast < double > ( in [ 1 ] [ i ] );
			phase -= stock::floor ( phase );

			if ( part.step->kind == tone_kind::SINE )
				made = static_cast < float > ( stock::sin ( stock::tau * phase ) );
			else if ( part.step->kind == tone_kind::TRIANGLE )
				made = weave_bow ( static_cast < float > ( phase ), stock::abs ( pitch ) / rate );
			else
				made = weave_table ( part.state->shared + part.step->table, phase, stock::abs ( pitch ), rate );

		}

		part.out [ i ] = made * level [ i ];

	}

}

void sound::weave_filter ( weave_part& part ) {

	const float* const* in = part.inputs;
	double* held = part.step->held;
	float rate = part.state->rate;
	float g = 0.0f;

	for ( int32_t i = 0; i < part.frames; i++ ) {

		if ( i % WEAVE_FILTER_FRAMES == 0 )
			g = stock::tan ( static_cast < float > ( stock::pi ) * stock::min ( in [ 1 ] [ i ], WEAVE_CUT_SHARE * rate ) / rate );

		double k = 1.0 / static_cast < double > ( in [ 2 ] [ i ] );
		double wide = static_cast < double > ( g );
		double given = static_cast < double > ( in [ 0 ] [ i ] );
		double band = ( held [ 0 ] + wide * ( given - held [ 1 ] ) ) / ( 1.0 + wide * ( wide + k ) );
		double low = held [ 1 ] + wide * band;

		held [ 0 ] = 2.0 * band - held [ 0 ];
		held [ 1 ] = 2.0 * low - held [ 1 ];
		part.out [ i ] = static_cast < float > ( part.step->kind == tone_kind::LOWPASS ? low : part.step->kind == tone_kind::BANDPASS ? k * band : given - k * band - low );

	}

}

void sound::weave_shape ( weave_part& part ) {

	const float* const* in = part.inputs;
	float whole = static_cast < float > ( part.state->frames ) / part.state->rate;

	for ( int32_t i = 0; i < part.frames; i++ ) {

		float time = static_cast < float > ( static_cast < double > ( part.frame + i ) / static_cast < double > ( part.state->rate ) );

		if ( part.step->kind == tone_kind::LINE ) {

			part.out [ i ] = in [ 0 ] [ i ] + ( in [ 1 ] [ i ] - in [ 0 ] [ i ] ) * ( time < in [ 2 ] [ i ] ? time / in [ 2 ] [ i ] : 1.0f );

			continue;

		}

		float fallen = time - in [ 0 ] [ i ] - in [ 1 ] [ i ];
		float level = time < in [ 0 ] [ i ] ? time / in [ 0 ] [ i ] : fallen <= 0.0f ? 1.0f : fallen < in [ 2 ] [ i ] ? 1.0f + ( in [ 3 ] [ i ] - 1.0f ) * fallen / in [ 2 ] [ i ] : in [ 3 ] [ i ];
		float left = whole - time;

		part.out [ i ] = whole > 0.0f && left < in [ 4 ] [ i ] ? level * stock::max ( left, 0.0f ) / in [ 4 ] [ i ] : level;

	}

}

void sound::weave_grains_run ( weave_part& part ) {

	const float* const* in = part.inputs;
	weave_step& step = *part.step;
	weave_grain* grains = reinterpret_cast < weave_grain* > ( reinterpret_cast < uint8_t* > ( part.state ) + step.grains );
	const float* table = part.state->shared + step.table;
	float rate = part.state->rate;
	double last = static_cast < double > ( step.table_frames - 1 );

	for ( int32_t i = 0; i < part.frames; i++ ) {

		if ( step.held [ 0 ] >= 1.0 ) {

			double off = static_cast < double > ( stock::random_between ( part.state->chance, -1.0f, 1.0f ) * in [ 1 ] [ i ] * rate * step.ratio );

			step.held [ 0 ] -= stock::floor ( step.held [ 0 ] );

			for ( int32_t g = 0; g < WEAVE_GRAINS; g++ ) {

				if ( grains [ g ].age < grains [ g ].size )
					continue;

				grains [ g ].at = stock::clamp ( static_cast < double > ( in [ 0 ] [ i ] ) * last + off, 0.0, last );
				grains [ g ].step = static_cast < double > ( in [ 4 ] [ i ] * step.ratio );
				grains [ g ].age = 0;
				grains [ g ].size = stock::max ( static_cast < int32_t > ( in [ 2 ] [ i ] * rate ), 1 );

				break;

			}

		}

		float sum = 0.0f;

		for ( int32_t g = 0; g < WEAVE_GRAINS; g++ ) {

			weave_grain& one = grains [ g ];

			if ( one.age >= one.size )
				continue;

			if ( one.at < last ) {

				int32_t whole = static_cast < int32_t > ( one.at );
				float share = static_cast < float > ( one.at - whole );
				float off = ( static_cast < float > ( one.age ) + 0.5f ) / static_cast < float > ( one.size ) * 2.0f - 1.0f;
				float window = 1.0f - off * off;

				sum += ( table [ whole ] + ( table [ whole + 1 ] - table [ whole ] ) * share ) * window * window;

			}

			one.at += one.step;
			one.age++;

		}

		part.out [ i ] = sum * in [ 5 ] [ i ] / stock::sqrt ( stock::max ( in [ 2 ] [ i ] * in [ 3 ] [ i ], 1.0f ) );
		step.held [ 0 ] += static_cast < double > ( in [ 3 ] [ i ] / rate );

	}

}

double sound::weave_turn ( double& phase, float pitch, float rate ) {

	double now = phase;

	phase += static_cast < double > ( pitch ) / static_cast < double > ( rate );
	phase -= stock::floor ( phase );

	return now;

}

float sound::weave_table ( const float* table, double phase, float pitch, float rate ) {

	float at = static_cast < float > ( phase * WEAVE_WAVE_FRAMES );
	float room = rate * 0.5f / stock::max ( pitch, 1.0f );
	int32_t level = 0;

	while ( level < WEAVE_WAVE_LEVELS - 1 && static_cast < float > ( TONE_PARTS_MOST >> level ) > room )
		level++;

	const float* full = table + level * ( WEAVE_WAVE_FRAMES + WEAVE_WAVE_GUARD );
	float parts = static_cast < float > ( TONE_PARTS_MOST >> level );
	float made = weave_read ( full, at );

	float share = ( room / parts - 1.0f ) * WEAVE_WAVE_BLEND;

	if ( level == WEAVE_WAVE_LEVELS - 1 || share >= 1.0f )
		return made;

	return weave_read ( full + WEAVE_WAVE_FRAMES + WEAVE_WAVE_GUARD, at ) * ( 1.0f - share ) + made * share;

}

float sound::weave_read ( const float* table, float at ) {

	int32_t whole = stock::min ( static_cast < int32_t > ( at ), WEAVE_WAVE_FRAMES - 1 );
	float part = at - static_cast < float > ( whole );
	const float* from = table + whole;
	float slope = ( from [ 2 ] - from [ 0 ] ) * 0.5f;
	float bend = from [ 0 ] - 2.5f * from [ 1 ] + 2.0f * from [ 2 ] - 0.5f * from [ 3 ];
	float twist = ( from [ 3 ] - from [ 0 ] ) * 0.5f + ( from [ 1 ] - from [ 2 ] ) * 1.5f;

	return from [ 1 ] + part * ( slope + part * ( bend + part * twist ) );

}

float sound::weave_corner ( float phase, float step ) {

	if ( phase < step ) {

		float into = phase / step - 1.0f;

		return -into * into;

	}

	if ( phase > 1.0f - step ) {

		float into = ( phase - 1.0f ) / step + 1.0f;

		return into * into;

	}

	return 0.0f;

}

float sound::weave_bow ( float phase, float step ) {

	float top = phase < 0.75f ? phase - 0.25f : phase - 1.25f;
	float made = 1.0f - 4.0f * stock::abs ( top );
	float near = 1.0f - stock::abs ( top ) / stock::max ( step, 1e-9f );
	float under = 1.0f - ( 0.5f - stock::abs ( top ) ) / stock::max ( step, 1e-9f );

	if ( near > 0.0f )
		made -= 4.0f / 3.0f * step * near * near * near;

	if ( under > 0.0f )
		made += 4.0f / 3.0f * step * under * under * under;

	return made;

}