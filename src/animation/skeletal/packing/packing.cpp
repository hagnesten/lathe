#include "animation/skeletal/packing/packing.h"
#include "animation/skeletal/sampling/sampling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

float animation::packing_limit ( const packing_limits& limits, int32_t path ) {

	if ( path == MODEL_TURN )
		return limits.turn;

	if ( path == MODEL_SIZE )
		return limits.size;

	if ( path == MODEL_WEIGHTS )
		return limits.weight;

	return limits.move;

}

void animation::packing_pack ( const models::model_clip& from, const packing_limits& limits, packed_clip& out ) {

	out = packed_clip ( );
	out.name = from.name;
	out.length = from.length;

	stock::list < float > times;
	stock::list < float > values;
	stock::list < int32_t > kept;

	for ( const models::model_channel& channel : from.channels ) {

		packed_track track;
		int32_t parts = models::model_channel_parts ( channel );
		float tolerance = packing_limit ( limits, channel.path );

		track.node = channel.node;
		track.path = channel.path;
		track.blend = channel.blend == MODEL_STEP ? MODEL_STEP : MODEL_LINEAR;
		track.parts = parts;
		track.first_key = out.times.count ( );
		track.first_range = out.ranges.count ( );
		track.values_at = out.values.count ( );

		if ( parts <= 0 || parts > MODEL_MORPHS_MOST || channel.times.empty ( ) ) {

			track.keys = 0;
			out.tracks.push ( track );

			continue;

		}

		packing_dense ( channel, tolerance, times, values );
		packing_reduce ( channel, track.blend, tolerance * 0.5f, times, values, kept );
		packing_store ( out, track, tolerance, times, values, kept );
		out.tracks.push ( track );

	}

}

void animation::packing_dense ( const models::model_channel& channel, float tolerance, stock::list < float >& times, stock::list < float >& values ) {

	int32_t parts = models::model_channel_parts ( channel );
	int32_t keys = channel.times.count ( );

	times.clear ( );
	values.clear ( );

	if ( keys == 0 )
		return;

	bool cubic = channel.blend == MODEL_CUBIC;
	int32_t stride = cubic ? parts * 3 : parts;
	int32_t middle = cubic ? parts : 0;

	if ( channel.values.count ( ) < keys * stride )
		return;

	if ( channel.blend == MODEL_STEP || ( !cubic && channel.path != MODEL_TURN ) ) {

		times = channel.times;
		values.add ( channel.values.data ( ), keys * parts );

		return;

	}

	times.push ( channel.times [ 0 ] );
	values.add ( channel.values.data ( ) + middle, parts );

	for ( int32_t k = 0; k + 1 < keys; k++ ) {

		const float* low = channel.values.data ( ) + k * stride + middle;
		const float* high = channel.values.data ( ) + ( k + 1 ) * stride + middle;

		packing_dense_span ( channel, channel.times [ k ], channel.times [ k + 1 ], low, high, tolerance * 0.25f, 0, times, values );

	}

}

void animation::packing_dense_span ( const models::model_channel& channel, float from, float to, const float* low, const float* high, float tolerance, int32_t depth, stock::list < float >& times, stock::list < float >& values ) {

	int32_t parts = models::model_channel_parts ( channel );
	float actual [ MODEL_MORPHS_MOST ] = { };
	float guess [ MODEL_MORPHS_MOST ] = { };
	bool fits = true;

	for ( int32_t q = 1; fits && q < 4 && depth < PACKING_DEPTH; q++ ) {

		float share = static_cast < float > ( q ) * 0.25f;

		models::model_sample ( channel, from + ( to - from ) * share, actual );
		packing_between ( channel.path, low, high, share, parts, guess );
		fits = packing_gap ( channel.path, actual, guess, parts ) <= tolerance;

	}

	if ( fits ) {

		times.push ( to );
		values.add ( high, parts );

		return;

	}

	float middle = from + ( to - from ) * 0.5f;
	float halfway [ MODEL_MORPHS_MOST ] = { };

	models::model_sample ( channel, middle, halfway );
	packing_dense_span ( channel, from, middle, low, halfway, tolerance, depth + 1, times, values );
	packing_dense_span ( channel, middle, to, halfway, high, tolerance, depth + 1, times, values );

}

void animation::packing_between ( int32_t path, const float* a, const float* b, float share, int32_t parts, float* out ) {

	if ( path == MODEL_TURN ) {

		stock::quaternion turned = stock::nlerp ( { a [ 0 ], a [ 1 ], a [ 2 ], a [ 3 ] }, { b [ 0 ], b [ 1 ], b [ 2 ], b [ 3 ] }, share );

		out [ 0 ] = turned.x;
		out [ 1 ] = turned.y;
		out [ 2 ] = turned.z;
		out [ 3 ] = turned.w;

		return;

	}

	for ( int32_t p = 0; p < parts; p++ )
		out [ p ] = a [ p ] + ( b [ p ] - a [ p ] ) * share;

}

float animation::packing_gap ( int32_t path, const float* a, const float* b, int32_t parts ) {

	if ( path == MODEL_TURN ) {

		float size_a = stock::sqrt ( a [ 0 ] * a [ 0 ] + a [ 1 ] * a [ 1 ] + a [ 2 ] * a [ 2 ] + a [ 3 ] * a [ 3 ] );
		float size_b = stock::sqrt ( b [ 0 ] * b [ 0 ] + b [ 1 ] * b [ 1 ] + b [ 2 ] * b [ 2 ] + b [ 3 ] * b [ 3 ] );

		if ( !( size_a > 0.0f ) || !( size_b > 0.0f ) )
			return 0.0f;

		float along = a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ];
		float side = along < 0.0f ? -1.0f : 1.0f;
		float apart = 0.0f;

		for ( int32_t p = 0; p < 4; p++ ) {

			float gap = a [ p ] / size_a - side * b [ p ] / size_b;

			apart += gap * gap;

		}

		return 4.0f * stock::asin ( stock::min ( stock::sqrt ( apart ) * 0.5f, 1.0f ) );

	}

	float worst = 0.0f;

	for ( int32_t p = 0; p < parts; p++ )
		worst = stock::max ( worst, stock::abs ( a [ p ] - b [ p ] ) );

	return worst;

}

bool animation::packing_fits ( const models::model_channel& channel, int32_t blend, float tolerance, const stock::list < float >& times, const stock::list < float >& values, int32_t from, int32_t to ) {

	int32_t path = channel.path;
	int32_t parts = models::model_channel_parts ( channel );
	float guess [ MODEL_MORPHS_MOST ] = { };
	float actual [ MODEL_MORPHS_MOST * 3 ] = { };
	const float* low = values.data ( ) + static_cast < int64_t > ( from ) * parts;
	const float* high = values.data ( ) + static_cast < int64_t > ( to ) * parts;
	float span = times [ to ] - times [ from ];

	for ( int32_t k = from; k < to; k++ ) {

		const float* here = values.data ( ) + static_cast < int64_t > ( k ) * parts;

		if ( blend == MODEL_STEP ) {

			if ( k > from && packing_gap ( path, low, here, parts ) > tolerance )
				return false;

			continue;

		}

		float share = span > 0.0f ? ( times [ k ] - times [ from ] ) / span : 0.0f;

		if ( k > from ) {

			packing_between ( path, low, high, share, parts, guess );

			if ( packing_gap ( path, guess, here, parts ) > tolerance )
				return false;

		}

		float middle = ( times [ k ] + times [ k + 1 ] ) * 0.5f;

		models::model_sample ( channel, middle, actual );
		packing_between ( path, low, high, span > 0.0f ? ( middle - times [ from ] ) / span : 0.0f, parts, guess );

		if ( packing_gap ( path, guess, actual, parts ) > tolerance )
			return false;

	}

	return true;

}

void animation::packing_reduce ( const models::model_channel& channel, int32_t blend, float tolerance, const stock::list < float >& times, const stock::list < float >& values, stock::list < int32_t >& kept ) {

	int32_t path = channel.path;
	int32_t parts = models::model_channel_parts ( channel );
	int32_t count = times.count ( );
	bool still = true;

	kept.clear ( );

	if ( count == 0 )
		return;

	for ( int32_t k = 1; still && k < count; k++ )
		still = packing_gap ( path, values.data ( ), values.data ( ) + static_cast < int64_t > ( k ) * parts, parts ) <= tolerance;

	kept.push ( 0 );

	if ( still )
		return;

	if ( blend == MODEL_STEP ) {

		for ( int32_t k = 1; k < count; k++ )
			if ( packing_gap ( path, values.data ( ) + static_cast < int64_t > ( kept.back ( ) ) * parts, values.data ( ) + static_cast < int64_t > ( k ) * parts, parts ) > tolerance )
				kept.push ( k );

		return;

	}

	int32_t at = 0;

	while ( at < count - 1 ) {

		int32_t reach = at + 1;

		while ( reach + 1 < count && reach + 1 - at <= MODEL_MORPHS_MOST && packing_fits ( channel, blend, tolerance, times, values, at, reach + 1 ) )
			reach++;

		kept.push ( reach );
		at = reach;

	}

}

void animation::packing_store ( packed_clip& into, packed_track& track, float tolerance, const stock::list < float >& times, const stock::list < float >& values, const stock::list < int32_t >& kept ) {

	int32_t parts = track.parts;
	float low [ MODEL_MORPHS_MOST ] = { };
	float step [ MODEL_MORPHS_MOST ] = { };
	bool small = true;

	track.first_key = into.times.count ( );
	track.keys = kept.count ( );
	track.first_range = into.ranges.count ( );
	track.values_at = into.values.count ( );

	for ( int32_t k : kept )
		into.times.push ( times [ k ] );

	if ( track.path != MODEL_TURN ) {

		for ( int32_t p = 0; p < parts; p++ ) {

			float least = values [ kept [ 0 ] * parts + p ];
			float most = least;

			for ( int32_t k : kept ) {

				least = stock::min ( least, values [ k * parts + p ] );
				most = stock::max ( most, values [ k * parts + p ] );

			}

			low [ p ] = least;
			step [ p ] = ( most - least ) / PACKING_WHOLE;
			small = small && stock::is_finite ( step [ p ] ) && step [ p ] * 0.5f <= tolerance * 0.125f;

		}

	}

	track.form = small ? PACKING_SHORTS : PACKING_FLOATS;

	if ( track.form == PACKING_SHORTS && track.path != MODEL_TURN ) {

		for ( int32_t p = 0; p < parts; p++ ) {

			into.ranges.push ( low [ p ] );
			into.ranges.push ( step [ p ] );

		}

	}

	for ( int32_t k : kept ) {

		const float* here = values.data ( ) + static_cast < int64_t > ( k ) * parts;

		for ( int32_t p = 0; p < parts; p++ ) {

			if ( track.form == PACKING_FLOATS ) {

				uint8_t bytes [ 4 ] = { };

				stock::bytes_copy ( bytes, &here [ p ], 4 );
				into.values.add ( bytes, 4 );

				continue;

			}

			float scaled = track.path == MODEL_TURN ? ( here [ p ] + 1.0f ) * 0.5f * PACKING_WHOLE : ( step [ p ] > 0.0f ? ( here [ p ] - low [ p ] ) / step [ p ] : 0.0f );
			uint16_t whole = static_cast < uint16_t > ( stock::clamp ( stock::round_to_int32 ( scaled ), 0, 65535 ) );

			into.values.push ( static_cast < uint8_t > ( whole & 0xFFu ) );
			into.values.push ( static_cast < uint8_t > ( whole >> 8 ) );

		}

	}

}

void animation::packing_values ( const packed_clip& clip, const packed_track& track, int32_t key, float* out ) {

	int32_t parts = track.parts;
	int64_t first = static_cast < int64_t > ( key ) * parts;
	const uint8_t* at = clip.values.data ( ) + track.values_at;

	if ( track.form == PACKING_FLOATS ) {

		stock::bytes_copy ( out, at + first * 4, static_cast < int64_t > ( parts ) * 4 );

		return;

	}

	uint16_t whole [ MODEL_MORPHS_MOST ];

	stock::bytes_copy ( whole, at + first * 2, static_cast < int64_t > ( parts ) * 2 );

	if ( track.path == MODEL_TURN ) {

		for ( int32_t p = 0; p < 4; p++ )
			out [ p ] = static_cast < float > ( whole [ p ] ) * ( 2.0f / PACKING_WHOLE ) - 1.0f;

		return;

	}

	const float* ranges = clip.ranges.data ( ) + track.first_range;

	for ( int32_t p = 0; p < parts; p++ )
		out [ p ] = ranges [ p * 2 ] + static_cast < float > ( whole [ p ] ) * ranges [ p * 2 + 1 ];

}

void animation::packing_key ( const packed_clip& clip, const packed_track& track, int32_t key, float* out ) {

	packing_values ( clip, track, key, out );

	if ( track.path != MODEL_TURN )
		return;

	stock::quaternion unit = stock::normalize ( stock::quaternion { out [ 0 ], out [ 1 ], out [ 2 ], out [ 3 ] } );

	stock::bytes_copy ( out, &unit, 16 );

}

int32_t animation::packing_low ( const float* times, int32_t keys, float time ) {

	int32_t low = 0;
	int32_t high = keys - 1;
	int32_t at = static_cast < int32_t > ( ( time - times [ 0 ] ) / ( times [ high ] - times [ 0 ] ) * static_cast < float > ( high ) );
	bool near = true;

	while ( high - low > 1 ) {

		at = stock::clamp ( at, low + 1, high - 1 );

		if ( times [ at ] <= time )
			low = at;
		else
			high = at;

		at = near ? ( low == at ? at + 1 : at - 1 ) : ( low + high ) / 2;
		near = false;

	}

	return low;

}

void animation::packing_track_sample ( const packed_clip& clip, const packed_track& track, float time, float* out ) {

	int32_t keys = track.keys;

	if ( keys <= 0 )
		return;

	const float* times = clip.times.data ( ) + track.first_key;

	if ( keys == 1 || time <= times [ 0 ] ) {

		packing_key ( clip, track, 0, out );

		return;

	}

	if ( time >= times [ keys - 1 ] ) {

		packing_key ( clip, track, keys - 1, out );

		return;

	}

	int32_t low = packing_low ( times, keys, time );
	int32_t high = low + 1;

	if ( track.blend == MODEL_STEP ) {

		packing_key ( clip, track, low, out );

		return;

	}

	float a [ MODEL_MORPHS_MOST ];
	float b [ MODEL_MORPHS_MOST ];
	float gap = times [ high ] - times [ low ];

	packing_values ( clip, track, low, a );
	packing_values ( clip, track, high, b );
	packing_between ( track.path, a, b, gap > 0.0f ? ( time - times [ low ] ) / gap : 0.0f, track.parts, out );

}

void animation::packing_hold ( const skeleton& on, const packed_clip& clip, pose& into ) {

	float value [ MODEL_MORPHS_MOST ] = { };

	for ( const packed_track& track : clip.tracks ) {

		if ( track.keys != 1 )
			continue;

		packing_key ( clip, track, 0, value );
		sampling_value ( on, track.node, track.path, value, track.parts, into );

	}

}

void animation::packing_move ( const skeleton& on, const packed_clip& clip, float time, pose& into ) {

	float value [ MODEL_MORPHS_MOST ];

	for ( const packed_track& track : clip.tracks ) {

		if ( track.keys < 2 )
			continue;

		packing_track_sample ( clip, track, time, value );
		sampling_value ( on, track.node, track.path, value, track.parts, into );

	}

}

void animation::packing_sample ( const skeleton& on, const packed_clip& clip, float time, pose& into ) {

	packing_hold ( on, clip, into );
	packing_move ( on, clip, time, into );

}

float animation::packing_error ( const models::model_clip& from, const packed_clip& packed, int32_t path, int32_t samples ) {

	float worst = 0.0f;
	float actual [ MODEL_MORPHS_MOST * 3 ] = { };
	float found [ MODEL_MORPHS_MOST ] = { };

	for ( int32_t c = 0; c < from.channels.count ( ) && c < packed.tracks.count ( ); c++ ) {

		const models::model_channel& channel = from.channels [ c ];
		const packed_track& track = packed.tracks [ c ];

		if ( channel.path != path || track.keys <= 0 )
			continue;

		for ( int32_t i = 0; i <= samples + channel.times.count ( ); i++ ) {

			float time = i <= samples ? from.length * static_cast < float > ( i ) / static_cast < float > ( stock::max ( samples, 1 ) ) : channel.times [ i - samples - 1 ];

			models::model_sample ( channel, time, actual );
			packing_track_sample ( packed, track, time, found );
			worst = stock::max ( worst, packing_gap ( path, actual, found, track.parts ) );

		}

	}

	return worst;

}

int64_t animation::packing_bytes ( const packed_clip& clip ) {

	return static_cast < int64_t > ( clip.tracks.count ( ) ) * 16 + static_cast < int64_t > ( clip.times.count ( ) ) * 4 + static_cast < int64_t > ( clip.ranges.count ( ) ) * 4 + clip.values.count ( );

}

int64_t animation::packing_source_bytes ( const models::model_clip& clip ) {

	int64_t total = 0;

	for ( const models::model_channel& channel : clip.channels )
		total += 16 + static_cast < int64_t > ( channel.times.count ( ) ) * 4 + static_cast < int64_t > ( channel.values.count ( ) ) * 4;

	return total;

}