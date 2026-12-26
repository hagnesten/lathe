#include "sound/formats/opus/bands/bands.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constexpr uint8_t opus_deals [ 30 ] = { 1, 0, 3, 0, 2, 1, 7, 0, 4, 3, 6, 1, 5, 2, 15, 0, 8, 7, 12, 3, 11, 4, 14, 1, 9, 6, 13, 2, 10, 5 };

constexpr uint8_t opus_joins [ 16 ] = { 0, 1, 1, 1, 2, 3, 3, 3, 2, 3, 3, 3, 2, 3, 3, 3 };

constexpr uint8_t opus_splits [ 16 ] = { 0x00, 0x03, 0x0c, 0x0f, 0x30, 0x33, 0x3c, 0x3f, 0xc0, 0xc3, 0xcc, 0xcf, 0xf0, 0xf3, 0xfc, 0xff };

constexpr int32_t opus_angle_powers [ 8 ] = { 16384, 17866, 19483, 21247, 23170, 25267, 27554, 30048 };

uint32_t sound::opus_band_seed ( uint32_t seed ) {

	return seed * 1664525 + 1013904223;

}

void sound::opus_band_level ( float* values, int32_t count, float gain ) {

	float sum = OPUS_BAND_LEAST;

	for ( int32_t i = 0; i < count; i++ )
		sum += values [ i ] * values [ i ];

	gain /= stock::sqrt ( sum );

	for ( int32_t i = 0; i < count; i++ )
		values [ i ] *= gain;

}

int32_t sound::opus_band_cosine ( int32_t angle ) {

	int32_t square = ( angle * angle + 4096 ) >> 13;
	int32_t value = ( -626 * square + 16384 ) >> 15;

	value = ( ( 8277 + value ) * square + 16384 ) >> 15;
	value = ( ( value - 7651 ) * square + 16384 ) >> 15;

	return 32768 - square + value;

}

int32_t sound::opus_band_tangent ( int32_t side, int32_t middle ) {

	int32_t sides [ 2 ] = { side, middle };
	int32_t sizes [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t wide = stock::bit_width ( static_cast < uint32_t > ( sides [ i ] ) );
		int32_t value = sides [ i ] << ( 15 - wide );

		sizes [ i ] = wide * 2048 + ( ( value * ( ( ( value * -2597 + 16384 ) >> 15 ) + 7932 ) + 16384 ) >> 15 );

	}

	return sizes [ 0 ] - sizes [ 1 ];

}

uint32_t sound::opus_band_row ( int32_t count, int32_t pulses, uint32_t* row ) {

	row [ 0 ] = 0;
	row [ 1 ] = 1;

	for ( int32_t k = 2; k <= pulses + 1; k++ )
		row [ k ] = static_cast < uint32_t > ( ( static_cast < uint64_t > ( 2 * count - 1 ) * row [ k - 1 ] - row [ k - 2 ] ) / static_cast < uint64_t > ( k - 1 ) + row [ k - 2 ] );

	return row [ pulses ] + row [ pulses + 1 ];

}

void sound::opus_band_pulses ( opus_range& from, int32_t count, int32_t pulses, int32_t* values ) {

	uint32_t row [ OPUS_PULSES_MOST ] = { };
	uint32_t all = opus_band_row ( count, pulses, row );
	uint32_t which = from.made ? 0 : opus_range_even ( from, all );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t before = pulses;
		uint32_t last = 0;

		if ( from.made ) {

			pulses -= stock::abs ( values [ i ] );
			which += row [ pulses ] + ( values [ i ] < 0 ? row [ before + 1 ] : 0 );

		} else {

			bool below = which >= row [ pulses + 1 ];

			if ( below )
				which -= row [ pulses + 1 ];

			while ( row [ pulses ] > which )
				pulses--;

			which -= row [ pulses ];
			values [ i ] = below ? pulses - before : before - pulses;

		}

		for ( int32_t k = 1; k <= pulses + 1; k++ ) {

			uint32_t now = row [ k ] - row [ k - 1 ] - last;

			row [ k - 1 ] = last;
			last = now;

		}

		row [ pulses + 1 ] = last;

	}

	if ( from.made )
		opus_range_even ( from, all, which );

}

void sound::opus_band_search ( const float* values, int32_t count, int32_t pulses, int32_t* out ) {

	float sizes [ OPUS_BAND_MOST ] = { };
	float total = 0.0f;
	float across = 0.0f;
	float square = 0.0f;
	int32_t left = pulses;

	for ( int32_t i = 0; i < count; i++ ) {

		sizes [ i ] = stock::abs ( values [ i ] );
		total += sizes [ i ];

	}

	if ( !( total > OPUS_BAND_LEAST ) ) {

		out [ 0 ] = pulses;

		return;

	}

	for ( int32_t i = 0; pulses > count / 2 && i < count; i++ ) {

		out [ i ] = stock::to_int32 ( sizes [ i ] * static_cast < float > ( pulses - 1 ) / total );
		left -= out [ i ];
		across += sizes [ i ] * static_cast < float > ( out [ i ] );
		square += static_cast < float > ( out [ i ] * out [ i ] );

	}

	for ( ; left > 0; left-- ) {

		int32_t best = 0;
		float best_top = -1.0f;
		float best_low = 1.0f;

		for ( int32_t i = 0; i < count; i++ ) {

			float top = across + sizes [ i ];
			float low = square + static_cast < float > ( 2 * out [ i ] + 1 );

			top *= top;

			if ( top * best_low <= best_top * low )
				continue;

			best = i;
			best_top = top;
			best_low = low;

		}

		across += sizes [ best ];
		square += static_cast < float > ( 2 * out [ best ]++ + 1 );

	}

	for ( int32_t i = 0; i < count; i++ )
		if ( values [ i ] < 0.0f )
			out [ i ] = -out [ i ];

}

void sound::opus_band_turn ( float* values, int32_t count, int32_t step, float c, float s ) {

	for ( int32_t i = 0; i < count - step; i++ ) {

		float a = values [ i ];
		float b = values [ i + step ];

		values [ i + step ] = c * b + s * a;
		values [ i ] = c * a - s * b;

	}

	for ( int32_t i = count - 2 * step - 1; i >= 0; i-- ) {

		float a = values [ i ];
		float b = values [ i + step ];

		values [ i + step ] = c * b + s * a;
		values [ i ] = c * a - s * b;

	}

}

void sound::opus_band_smear ( float* values, int32_t count, int32_t blocks, int32_t pulses, opus_spread spread, bool back ) {

	int32_t step = 0;

	if ( 2 * pulses >= count || spread == opus_spread::NONE )
		return;

	int32_t factor = spread == opus_spread::LIGHT ? 15 : spread == opus_spread::NORMAL ? 10 : 5;
	float gain = static_cast < float > ( count ) / static_cast < float > ( count + factor * pulses );
	float angle = gain * gain * 0.5f * static_cast < float > ( stock::half_pi );
	float c = stock::cos ( angle );
	float s = stock::sin ( angle );

	if ( count >= 8 * blocks ) {

		step = 1;

		while ( ( step * step + step ) * blocks + ( blocks >> 2 ) < count )
			step++;

	}

	int32_t each = count / blocks;

	for ( int32_t i = 0; i < blocks; i++ ) {

		if ( back )
			opus_band_turn ( values + i * each, each, 1, c, -s );

		if ( step > 0 )
			opus_band_turn ( values + i * each, each, step, s, back ? -c : c );

		if ( !back )
			opus_band_turn ( values + i * each, each, 1, c, s );

	}

}

void sound::opus_band_pairs ( float* values, int32_t count, int32_t step ) {

	for ( int32_t i = 0; i < step; i++ ) {

		for ( int32_t j = 0; j < count / 2; j++ ) {

			float* first = values + step * 2 * j + i;
			float a = first [ 0 ] * 0.70710678f;
			float b = first [ step ] * 0.70710678f;

			first [ 0 ] = a + b;
			first [ step ] = a - b;

		}

	}

}

void sound::opus_band_deal ( opus_band_work& of, float* values, int32_t count, int32_t blocks, bool ordered, bool back ) {

	const uint8_t* order = opus_deals + blocks - 2;

	for ( int32_t i = 0; i < blocks; i++ ) {

		int32_t place = ordered ? order [ i ] : i;

		for ( int32_t j = 0; j < count; j++ ) {

			if ( back )
				of.moved [ j * blocks + i ] = values [ place * count + j ];
			else
				of.moved [ place * count + j ] = values [ j * blocks + i ];

		}

	}

	stock::bytes_copy ( values, of.moved, count * blocks * 4 );

}

int32_t sound::opus_band_tilt ( const float* first, const float* second, int32_t count ) {

	float a = OPUS_BAND_LEAST;
	float b = OPUS_BAND_LEAST;

	for ( int32_t i = 0; i < count; i++ ) {

		a += first [ i ] * first [ i ];
		b += second [ i ] * second [ i ];

	}

	return stock::round_to_int32 ( stock::atan2 ( stock::sqrt ( b ), stock::sqrt ( a ) ) * 16384.0f / static_cast < float > ( stock::half_pi ) );

}

sound::opus_band_angle sound::opus_band_meet ( opus_band_work& of, int32_t count, int32_t bits, int32_t scale, int32_t blocks, bool stereo, int32_t tilt ) {

	opus_range& from = *of.from;
	opus_band_angle to;
	bool pair = stereo && count == 2;
	int32_t most = opus_band_size ( of.band ) + scale * 8;
	int32_t offset = ( most >> 1 ) - ( pair ? 16 : 4 );
	int32_t free = 2 * count - ( pair ? 2 : 1 );
	int32_t share = stock::min ( stock::min ( bits - most - 32, ( bits + free * offset ) / free ), 64 );
	int32_t steps = share < 4 ? 1 : ( ( opus_angle_powers [ share & 7 ] >> ( 14 - ( share >> 3 ) ) ) + 1 ) >> 1 << 1;
	int32_t before = opus_range_eighths ( from );

	if ( stereo && of.band >= of.shared )
		steps = 1;

	int32_t half = steps / 2;

	if ( steps == 1 ) {

		to.opposite = stereo && bits > 16 && of.left > 16 && opus_range_rare ( from, 2, tilt > 8192 );

	} else {

		bool stepped = stereo && count > 2;
		bool even = !stepped && ( blocks > 1 || stereo );
		int32_t all = stepped ? 3 * ( half + 1 ) + half : even ? steps + 1 : ( half + 1 ) * ( half + 1 );
		int32_t got = 0;
		int32_t low = 0;
		int32_t size = 1;

		to.angle = ( tilt * steps + 8192 ) >> 14;

		if ( even ) {

			to.angle = static_cast < int32_t > ( opus_range_even ( from, static_cast < uint32_t > ( all ), static_cast < uint32_t > ( to.angle ) ) );

		} else {

			if ( !from.made )
				got = static_cast < int32_t > ( opus_range_find ( from, static_cast < uint32_t > ( all ) ) );

			if ( stepped ) {

				if ( !from.made )
					to.angle = got < ( half + 1 ) * 3 ? got / 3 : got - 2 * ( half + 1 );

				size = to.angle <= half ? 3 : 1;
				low = to.angle <= half ? to.angle * 3 : to.angle + 2 * ( half + 1 );

			} else {

				if ( !from.made )
					to.angle = got < half * ( half + 1 ) >> 1 ? ( static_cast < int32_t > ( stock::sqrt ( static_cast < double > ( 8 * got + 1 ) ) ) - 1 ) >> 1 : ( 2 * ( steps + 1 ) - static_cast < int32_t > ( stock::sqrt ( static_cast < double > ( 8 * ( all - got - 1 ) + 1 ) ) ) ) >> 1;

				size = to.angle < half ? to.angle + 1 : steps + 1 - to.angle;
				low = to.angle < half ? to.angle * ( to.angle + 1 ) >> 1 : all - ( size * ( size + 1 ) >> 1 );

			}

			opus_range_take ( from, static_cast < uint32_t > ( low ), static_cast < uint32_t > ( low + size ), static_cast < uint32_t > ( all ) );

		}

	}

	to.angle = to.angle * 16384 / steps;
	to.used = opus_range_eighths ( from ) - before;
	to.middle = to.angle == 0 ? 32767 : to.angle == 16384 ? 0 : opus_band_cosine ( to.angle );
	to.side = to.angle == 0 ? 0 : to.angle == 16384 ? 32767 : opus_band_cosine ( 16384 - to.angle );
	to.lean = to.angle == 0 ? -16384 : to.angle == 16384 ? 16384 : ( ( ( count - 1 ) << 7 ) * opus_band_tangent ( to.side, to.middle ) + 16384 ) >> 15;

	return to;

}

uint32_t sound::opus_band_leaf ( opus_band_work& of, float* to, int32_t count, int32_t bits, int32_t blocks, const float* fold, int32_t scale, float gain, uint32_t filled ) {

	const uint8_t* costs = opus_costs ( of.band, scale );
	uint32_t all = ( 1u << blocks ) - 1;
	int32_t low = 0;
	int32_t high = costs [ 0 ];

	bits--;

	for ( int32_t i = 0; i < 6; i++ ) {

		int32_t middle = ( low + high + 1 ) >> 1;

		if ( costs [ middle ] >= bits )
			high = middle;
		else
			low = middle;

	}

	int32_t step = bits - ( low == 0 ? -1 : costs [ low ] ) <= costs [ high ] - bits ? low : high;
	int32_t cost = step == 0 ? 0 : costs [ step ] + 1;

	while ( cost > of.left && step > 0 ) {

		step--;
		cost = step == 0 ? 0 : costs [ step ] + 1;

	}

	of.left -= cost;

	if ( step > 0 ) {

		int32_t pulses = step < 8 ? step : ( 8 + ( step & 7 ) ) << ( ( step >> 3 ) - 1 );
		int32_t values [ OPUS_BAND_MOST ] = { };
		int32_t sum = 0;
		uint32_t got = blocks > 1 ? 0 : 1;

		if ( of.from->made ) {

			opus_band_smear ( to, count, blocks, pulses, of.spread, true );
			opus_band_search ( to, count, pulses, values );

		}

		opus_band_pulses ( *of.from, count, pulses, values );

		if ( of.from->made )
			return got;

		for ( int32_t i = 0; i < count; i++ ) {

			sum += values [ i ] * values [ i ];

			if ( blocks > 1 && values [ i ] != 0 )
				got |= 1u << ( i / ( count / blocks ) );

		}

		float weight = gain / stock::sqrt ( static_cast < float > ( sum ) );

		for ( int32_t i = 0; i < count; i++ )
			to [ i ] = weight * static_cast < float > ( values [ i ] );

		opus_band_smear ( to, count, blocks, pulses, of.spread, false );

		return got;

	}

	filled &= all;

	if ( of.from->made )
		return filled;

	if ( filled == 0 ) {

		for ( int32_t i = 0; i < count; i++ )
			to [ i ] = 0.0f;

		return 0;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		of.seed = opus_band_seed ( of.seed );
		to [ i ] = fold ? fold [ i ] + ( of.seed & 0x8000 ? 1.0f / 256.0f : -1.0f / 256.0f ) : static_cast < float > ( static_cast < int32_t > ( of.seed ) >> 20 );

	}

	opus_band_level ( to, count, gain );

	return fold ? filled : all;

}

uint32_t sound::opus_band_part ( opus_band_work& of, float* to, int32_t count, int32_t bits, int32_t blocks, const float* fold, int32_t scale, float gain, uint32_t filled ) {

	const uint8_t* costs = opus_costs ( of.band, scale );

	if ( scale == -1 || count <= 2 || bits <= costs [ costs [ 0 ] ] + 12 )
		return opus_band_leaf ( of, to, count, bits, blocks, fold, scale, gain, filled );

	int32_t before = blocks;

	count >>= 1;
	scale--;

	if ( blocks == 1 )
		filled = ( filled & 1 ) | filled << 1;

	blocks = ( blocks + 1 ) >> 1;

	opus_band_angle met = opus_band_meet ( of, count, bits, scale, before, false, of.from->made ? opus_band_tilt ( to, to + count, count ) : 0 );
	uint32_t all = ( 1u << blocks ) - 1;

	bits -= met.used;
	of.left -= met.used;

	if ( met.angle == 0 )
		filled &= all;
	else if ( met.angle == 16384 )
		filled &= all << blocks;
	else if ( before > 1 && met.angle > 8192 )
		met.lean -= met.lean >> ( 4 - scale );
	else if ( before > 1 )
		met.lean = stock::min ( met.lean + ( count << 3 >> ( 5 - scale ) ), 0 );

	int32_t first = stock::clamp ( ( bits - met.lean ) / 2, 0, stock::max ( bits, 0 ) );
	int32_t second = bits - first;
	int32_t left = of.left;
	const float* fold_second = fold ? fold + count : nullptr;
	float first_gain = gain * static_cast < float > ( met.middle ) / 32768.0f;
	float second_gain = gain * static_cast < float > ( met.side ) / 32768.0f;
	uint32_t got = 0;
	uint32_t other = 0;

	if ( first >= second ) {

		got = opus_band_part ( of, to, count, first, blocks, fold, scale, first_gain, filled );

		int32_t saved = first - ( left - of.left );

		if ( saved > 24 && met.angle != 0 )
			second += saved - 24;

		other = opus_band_part ( of, to + count, count, second, blocks, fold_second, scale, second_gain, filled >> blocks );

	} else {

		other = opus_band_part ( of, to + count, count, second, blocks, fold_second, scale, second_gain, filled >> blocks );

		int32_t saved = second - ( left - of.left );

		if ( saved > 24 && met.angle != 16384 )
			first += saved - 24;

		got = opus_band_part ( of, to, count, first, blocks, fold, scale, first_gain, filled );

	}

	return got | other << ( before >> 1 );

}

uint32_t sound::opus_band_single ( opus_band_work& of, float* to, int32_t count, int32_t bits, int32_t blocks, int32_t change, const float* fold, int32_t scale, float* keep, float gain, uint32_t filled ) {

	bool made = of.from->made != nullptr;
	bool ordered = blocks == 1;
	int32_t joined = stock::max ( change, 0 );
	int32_t halved = 0;

	if ( count == 1 ) {

		bool below = of.left >= 8 && opus_range_bits ( *of.from, 1, to [ 0 ] < 0.0f ? 1 : 0 ) != 0;

		if ( of.left >= 8 )
			of.left -= 8;

		to [ 0 ] = below ? -1.0f : 1.0f;

		if ( keep )
			keep [ 0 ] = to [ 0 ];

		return 1;

	}

	int32_t each = count / blocks;
	float* bent = made ? to : fold ? of.folded : nullptr;

	if ( fold && ( joined > 0 || ( ( each & 1 ) == 0 && change < 0 ) || blocks > 1 ) ) {

		stock::bytes_copy ( of.folded, fold, count * 4 );
		fold = of.folded;

	}

	for ( int32_t i = 0; i < joined; i++ ) {

		if ( bent )
			opus_band_pairs ( bent, count >> i, 1 << i );

		filled = opus_joins [ filled & 15 ] | static_cast < uint32_t > ( opus_joins [ filled >> 4 & 15 ] ) << 2;

	}

	blocks >>= joined;
	each <<= joined;

	while ( ( each & 1 ) == 0 && change < 0 ) {

		if ( bent )
			opus_band_pairs ( bent, each, blocks );

		filled |= filled << blocks;
		blocks <<= 1;
		each >>= 1;
		halved++;
		change++;

	}

	if ( blocks > 1 && bent )
		opus_band_deal ( of, bent, each >> joined, blocks << joined, ordered, false );

	uint32_t got = opus_band_part ( of, to, count, bits, blocks, fold, scale, gain, filled );

	if ( made )
		return got;

	if ( blocks > 1 )
		opus_band_deal ( of, to, each >> joined, blocks << joined, ordered, true );

	for ( int32_t i = 0; i < halved; i++ ) {

		blocks >>= 1;
		each <<= 1;
		got |= got >> blocks;
		opus_band_pairs ( to, each, blocks );

	}

	for ( int32_t i = 0; i < joined; i++ ) {

		got = opus_splits [ got & 15 ];
		opus_band_pairs ( to, count >> i, 1 << i );

	}

	blocks <<= joined;

	if ( keep ) {

		float weight = stock::sqrt ( static_cast < float > ( count ) );

		for ( int32_t i = 0; i < count; i++ )
			keep [ i ] = weight * to [ i ];

	}

	return got & ( ( 1u << blocks ) - 1 );

}

int32_t sound::opus_band_couple ( float* left, float* right, int32_t count, bool sides ) {

	float across = 0.0f;

	if ( !sides ) {

		for ( int32_t i = 0; i < count; i++ )
			across += left [ i ] * right [ i ];

		return across < 0.0f ? 16384 : 0;

	}

	opus_band_level ( left, count, 0.70710678f );
	opus_band_level ( right, count, 0.70710678f );

	for ( int32_t i = 0; i < count; i++ ) {

		float a = left [ i ];
		float b = right [ i ];

		left [ i ] = a + b;
		right [ i ] = b - a;

	}

	return opus_band_tilt ( left, right, count );

}

uint32_t sound::opus_band_both ( opus_band_work& of, float* mid, float* side, int32_t count, int32_t bits, int32_t blocks, int32_t change, const float* fold, int32_t scale, float* keep, uint32_t filled ) {

	if ( count == 1 ) {

		opus_band_single ( of, mid, 1, bits, blocks, change, nullptr, scale, keep, 1.0f, filled );
		opus_band_single ( of, side, 1, bits, blocks, change, nullptr, scale, nullptr, 1.0f, filled );

		return 1;

	}

	bool made = of.from->made != nullptr;
	opus_band_angle met = opus_band_meet ( of, count, bits, scale, blocks, true, made ? opus_band_couple ( mid, side, count, of.band < of.shared ) : 0 );
	uint32_t all = ( 1u << blocks ) - 1;
	uint32_t before = filled;
	uint32_t got = 0;
	float weight = static_cast < float > ( met.middle ) / 32768.0f;
	float rest = static_cast < float > ( met.side ) / 32768.0f;

	bits -= met.used;
	of.left -= met.used;

	for ( int32_t i = 0; made && of.band >= of.shared && i < count; i++ )
		mid [ i ] += met.opposite ? -side [ i ] : side [ i ];

	if ( met.angle == 0 )
		filled &= all;
	else if ( met.angle == 16384 )
		filled &= all << blocks;

	if ( count == 2 ) {

		bool swapped = met.angle > 8192;
		float* first = swapped ? side : mid;
		float* second = swapped ? mid : side;
		float sign = 1.0f;

		if ( met.angle != 0 && met.angle != 16384 ) {

			bits -= 8;
			of.left -= 8;
			sign = opus_range_bits ( *of.from, 1, first [ 0 ] * second [ 1 ] < first [ 1 ] * second [ 0 ] ? 1 : 0 ) != 0 ? -1.0f : 1.0f;

		}

		got = opus_band_single ( of, first, 2, bits, blocks, change, fold, scale, keep, 1.0f, before );

		if ( made )
			return got;

		second [ 0 ] = -sign * first [ 1 ];
		second [ 1 ] = sign * first [ 0 ];

		for ( int32_t i = 0; i < 2; i++ ) {

			float a = mid [ i ] * weight;
			float b = side [ i ] * rest;

			mid [ i ] = a - b;
			side [ i ] = a + b;

		}

	} else {

		int32_t first = stock::clamp ( ( bits - met.lean ) / 2, 0, stock::max ( bits, 0 ) );
		int32_t second = bits - first;
		int32_t left = of.left;

		if ( first >= second ) {

			got = opus_band_single ( of, mid, count, first, blocks, change, fold, scale, keep, 1.0f, filled );

			int32_t saved = first - ( left - of.left );

			if ( saved > 24 && met.angle != 0 )
				second += saved - 24;

			got |= opus_band_single ( of, side, count, second, blocks, change, nullptr, scale, nullptr, rest, filled >> blocks );

		} else {

			got = opus_band_single ( of, side, count, second, blocks, change, nullptr, scale, nullptr, rest, filled >> blocks );

			int32_t saved = second - ( left - of.left );

			if ( saved > 24 && met.angle != 16384 )
				first += saved - 24;

			got |= opus_band_single ( of, mid, count, first, blocks, change, fold, scale, keep, 1.0f, filled );

		}

		if ( made )
			return got;

		opus_band_merge ( mid, side, weight, count );

	}

	for ( int32_t i = 0; met.opposite && i < count; i++ )
		side [ i ] = -side [ i ];

	return got;

}

void sound::opus_band_merge ( float* mid, float* side, float weight, int32_t count ) {

	float across = 0.0f;
	float square = weight * weight;

	for ( int32_t i = 0; i < count; i++ ) {

		across += mid [ i ] * side [ i ];
		square += side [ i ] * side [ i ];

	}

	float left = square - 2.0f * weight * across;
	float right = square + 2.0f * weight * across;

	if ( left < 6.0e-4f || right < 6.0e-4f ) {

		stock::bytes_copy ( side, mid, count * 4 );

		return;

	}

	left = 1.0f / stock::sqrt ( left );
	right = 1.0f / stock::sqrt ( right );

	for ( int32_t i = 0; i < count; i++ ) {

		float a = mid [ i ] * weight;
		float b = side [ i ];

		mid [ i ] = left * ( a - b );
		side [ i ] = right * ( a + b );

	}

}

void sound::opus_bands_read ( opus_range& from, const opus_shares& shares, float ( *to ) [ OPUS_FRAME_MOST ], int32_t channels, int32_t first, int32_t end, bool brief, opus_spread spread, const int32_t* changes, int32_t total, int32_t scale, uint32_t& seed, uint8_t ( *filled ) [ OPUS_BANDS ] ) {

	float keeps [ 2 ] [ OPUS_FOLD_MOST ] = { };
	opus_band_work work;
	int32_t spare = shares.spare;
	int32_t blocks = brief ? 1 << scale : 1;
	int32_t source = 0;
	int32_t start = opus_edge ( first ) << scale;
	bool renew = true;
	bool apart = shares.apart;

	work.from = &from;
	work.spread = spread;
	work.shared = shares.shared;
	work.seed = seed;

	for ( int32_t i = first; i < end; i++ ) {

		int32_t at = opus_edge ( i ) << scale;
		int32_t count = ( opus_edge ( i + 1 ) << scale ) - at;
		int32_t used = opus_range_eighths ( from );
		int32_t bits = 0;
		int32_t reach = -1;
		uint32_t masks [ 2 ] = { ( 1u << blocks ) - 1, ( 1u << blocks ) - 1 };

		if ( i > first )
			spare -= used;

		work.band = i;
		work.left = total - used - 1;

		if ( i < shares.coded )
			bits = stock::clamp ( stock::min ( work.left + 1, shares.bits [ i ] + spare / stock::min ( 3, shares.coded - i ) ), 0, 16383 );

		if ( ( at - count >= start || i == first + 1 ) && ( renew || source == 0 ) )
			source = i;

		if ( i == first + 1 ) {

			int32_t before = at - start;

			for ( int32_t c = 0; c < channels && count > before; c++ )
				stock::bytes_move ( keeps [ c ] + at, keeps [ c ] + at + before - count, ( count - before ) * 4 );

		}

		if ( !from.made && source != 0 && ( spread != opus_spread::HEAVY || blocks > 1 || changes [ i ] < 0 ) ) {

			reach = stock::max ( start, ( opus_edge ( source ) << scale ) - count );

			int32_t low = source - 1;
			int32_t high = source;

			while ( opus_edge ( low ) << scale > reach )
				low--;

			while ( high < i && opus_edge ( high ) << scale < reach + count )
				high++;

			masks [ 0 ] = 0;
			masks [ 1 ] = 0;

			for ( int32_t k = low; k < high; k++ )
				for ( int32_t c = 0; c < 2; c++ )
					masks [ c ] |= filled [ c * ( channels - 1 ) ] [ k ];

		}

		if ( apart && i == shares.shared ) {

			apart = false;

			for ( int32_t k = start; k < at; k++ )
				keeps [ 0 ] [ k ] = ( keeps [ 0 ] [ k ] + keeps [ 1 ] [ k ] ) * 0.5f;

		}

		const float* fold = reach >= 0 ? keeps [ 0 ] + reach : nullptr;

		if ( channels == 2 && apart ) {

			masks [ 0 ] = opus_band_single ( work, to [ 0 ] + at, count, bits / 2, blocks, changes [ i ], fold, scale, keeps [ 0 ] + at, 1.0f, masks [ 0 ] );
			masks [ 1 ] = opus_band_single ( work, to [ 1 ] + at, count, bits / 2, blocks, changes [ i ], fold ? keeps [ 1 ] + reach : nullptr, scale, keeps [ 1 ] + at, 1.0f, masks [ 1 ] );

		} else {

			uint32_t mask = masks [ 0 ] | masks [ 1 ];

			mask = channels == 2 ? opus_band_both ( work, to [ 0 ] + at, to [ 1 ] + at, count, bits, blocks, changes [ i ], fold, scale, keeps [ 0 ] + at, mask ) : opus_band_single ( work, to [ 0 ] + at, count, bits, blocks, changes [ i ], fold, scale, keeps [ 0 ] + at, 1.0f, mask );
			masks [ 0 ] = mask;
			masks [ 1 ] = mask;

		}

		for ( int32_t c = 0; c < channels; c++ )
			filled [ c ] [ i ] = static_cast < uint8_t > ( masks [ c ] );

		spare += shares.bits [ i ] + used;
		renew = bits > count << 3;

	}

	seed = work.seed;

}