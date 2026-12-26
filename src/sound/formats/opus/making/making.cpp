#include "sound/formats/opus/making/making.h"
#include "sound/formats/opus/packets/packets.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constexpr int32_t opus_shared_bits [ 6 ] [ 2 ] = { { 700, 8 }, { 1000, 12 }, { 1360, 16 }, { 1680, 18 }, { 2040, 19 }, { 2600, 20 } };

void sound::opus_maker_open ( opus_maker& to, const float* first, const float* second, int64_t frames, int32_t end ) {

	to = opus_maker ( );
	to.planes [ 0 ] = first;
	to.planes [ 1 ] = second;
	to.frames = frames;
	to.channels = second ? 2 : 1;
	to.music.outs = to.channels;
	to.music.channels = to.channels;
	to.music.end = end;
	opus_music_forget ( to.music );

}

float sound::opus_maker_sample ( const opus_maker& of, int32_t channel, int64_t at ) {

	int64_t past = at < 0 ? -at : at - of.frames + 1;
	float weight = 1.0f;

	if ( past > 0 ) {

		weight = 1.0f - static_cast < float > ( past ) / OPUS_FRAME_MOST;
		at = at < 0 ? past - 1 : of.frames - past;

		if ( weight <= 0.0f || at < 0 || at >= of.frames )
			return 0.0f;

	}

	float value = of.planes [ channel ] [ at ];

	return value == value ? stock::clamp ( value, -OPUS_MAKING_LOUDEST, OPUS_MAKING_LOUDEST ) * weight * 32768.0f : 0.0f;

}

void sound::opus_maker_look ( opus_maker& of, opus_music_plans& plans, opus_judge& judge, int64_t index, int32_t bits, bool fresh ) {

	float held [ 2 ] [ OPUS_JUDGE_BEFORE + OPUS_JUDGE_SPAN ];
	float heard [ OPUS_JUDGE_SPAN ];
	int64_t start = index * OPUS_FRAME_MOST - OPUS_MAKING_SKIP - OPUS_JUDGE_BEFORE;
	float attack = 0.0f;
	float loudest = 0.0f;
	opus_choices& plan = of.plan;

	plan = opus_choices ( );

	for ( int32_t c = 0; c < of.channels; c++ ) {

		float before = opus_maker_sample ( of, c, start - 1 );

		for ( int32_t i = 0; i < OPUS_JUDGE_BEFORE + OPUS_JUDGE_SPAN; i++ ) {

			float now = opus_maker_sample ( of, c, start + i );

			held [ c ] [ i ] = now - OPUS_MUSIC_EMPHASIS * before;
			before = now;

			if ( i >= OPUS_JUDGE_BEFORE )
				loudest = stock::max ( loudest, stock::abs ( now ) );

		}

		attack = stock::max ( attack, opus_judge_attack ( held [ c ] + OPUS_JUDGE_BEFORE ) );

	}

	plan.fresh = fresh;
	plan.silent = loudest < OPUS_MAKING_QUIET;
	plan.brief = attack > OPUS_JUDGE_ATTACK;

	if ( !plan.brief && !fresh ) {

		float mixed [ OPUS_JUDGE_BEFORE + OPUS_JUDGE_SPAN ];

		for ( int32_t i = 0; i < OPUS_JUDGE_BEFORE + OPUS_JUDGE_SPAN; i++ )
			mixed [ i ] = of.channels == 2 ? held [ 0 ] [ i ] + held [ 1 ] [ i ] : held [ 0 ] [ i ];

		plan.comb = opus_judge_comb ( mixed + OPUS_JUDGE_BEFORE, of.comb );

	}

	for ( int32_t c = 0; c < of.channels; c++ ) {

		const float* past = held [ c ] + OPUS_JUDGE_BEFORE;

		stock::bytes_copy ( heard, past, sizeof ( heard ) );
		opus_music_comb ( plans, heard, past, OPUS_OVERLAP, of.comb, of.comb, -1.0f );
		opus_music_comb ( plans, heard + OPUS_OVERLAP, past + OPUS_OVERLAP, OPUS_FRAME_MOST, of.comb, plan.comb, -1.0f );

		int32_t blocks = plan.brief ? 8 : 1;

		for ( int32_t b = 0; b < blocks; b++ )
			opus_turning_forth ( plans.turnings [ plan.brief ? 0 : OPUS_JUDGE_SCALE ], heard + b * 120, blocks, plans.slope.data ( ), of.bins [ c ] + b );

		for ( int32_t i = 0; i < of.music.end; i++ ) {

			int32_t at = opus_edge ( i ) << OPUS_JUDGE_SCALE;
			float level = stock::log2 ( opus_judge_length ( of.bins [ c ] + at, ( opus_edge ( i + 1 ) << OPUS_JUDGE_SCALE ) - at ) ) - opus_music_mean ( i );

			of.wanted [ c ] [ i ] = stock::max ( level, OPUS_MAKING_FLOOR );

		}

	}

	of.comb = plan.comb;

	for ( float& need : plan.needs )
		need = -20.0f;

	for ( int32_t c = 0; c < of.channels; c++ ) {

		float around [ OPUS_JUDGE_HEARD ];
		float masks [ OPUS_JUDGE_PARTS ];
		int64_t first = start + OPUS_JUDGE_BEFORE + ( OPUS_JUDGE_SPAN - OPUS_JUDGE_HEARD ) / 2;

		for ( int32_t i = 0; i < OPUS_JUDGE_HEARD; i++ )
			around [ i ] = opus_maker_sample ( of, c, first + i );

		opus_judge_masks ( judge, around, masks );
		opus_judge_needs ( judge, of.bins [ c ], masks, of.music.end, plan.needs );

	}

	plan.second = opus_judge_changes ( of.bins, of.channels, of.music.end, plan.brief, plan.changes );
	plan.spread = plan.brief ? opus_spread::NORMAL : opus_judge_spread ( of.bins, of.channels, of.music.end );

	for ( int32_t i = 5; i >= 0; i-- )
		if ( bits < opus_shared_bits [ i ] [ 0 ] )
			plan.shared = opus_shared_bits [ i ] [ 1 ];

	plan.apart = of.channels == 2 && opus_judge_apart ( of.bins, of.music.end );

}

void sound::opus_maker_levels ( opus_maker& of, opus_range& to ) {

	uint8_t bytes [ OPUS_PART_MOST ];
	float before [ 2 ] [ OPUS_BANDS ];
	float reached [ 2 ] [ OPUS_BANDS ];
	opus_range tried = to;

	stock::bytes_copy ( bytes, to.made, to.size );
	stock::bytes_copy ( before, of.music.levels, sizeof ( before ) );
	tried.bytes = bytes;
	tried.made = bytes;
	opus_range_rare ( tried, 3, true );
	opus_music_coarse ( of.music, tried, true, OPUS_JUDGE_SCALE, of.wanted );
	stock::bytes_copy ( reached, of.music.levels, sizeof ( reached ) );
	stock::bytes_copy ( of.music.levels, before, sizeof ( before ) );

	opus_range usual = to;

	opus_range_rare ( usual, 3, false );
	opus_music_coarse ( of.music, usual, false, OPUS_JUDGE_SCALE, of.wanted );

	if ( !of.plan.fresh && opus_range_eighths ( usual ) <= opus_range_eighths ( tried ) ) {

		to = usual;

		return;

	}

	stock::bytes_copy ( to.made, bytes, to.size );
	stock::bytes_copy ( of.music.levels, reached, sizeof ( reached ) );
	tried.bytes = to.made;
	tried.made = to.made;
	to = tried;

}

int32_t sound::opus_maker_size ( const opus_maker& of, int32_t rate ) {

	float usual = static_cast < float > ( rate * ( of.channels == 2 ? 8 : 5 ) ) / 400.0f;
	float level = OPUS_MAKING_LEVEL + static_cast < float > ( rate ) / OPUS_MAKING_RISE;
	float bits = OPUS_MAKING_HEAD * of.channels;

	if ( of.plan.silent )
		return 2;

	for ( int32_t i = 0; i < of.music.end; i++ )
		bits += stock::max ( of.plan.needs [ i ] + level, 0.0f ) * static_cast < float > ( of.channels * ( opus_edge ( i + 1 ) - opus_edge ( i ) ) << OPUS_JUDGE_SCALE );

	bits = stock::clamp ( usual + ( bits - usual ) * OPUS_MAKING_BEND, usual * OPUS_MAKING_LOW, usual * OPUS_MAKING_MOST );

	return stock::clamp ( stock::round_to_int32 ( bits / 8.0f ), OPUS_MAKING_LEAST, OPUS_PART_MOST );

}

void sound::opus_maker_share ( const opus_maker& of, int32_t trim, int32_t total, opus_shares& shares ) {

	uint8_t bytes [ OPUS_PART_MOST ];
	opus_range to;

	opus_range_write ( to, bytes, OPUS_PART_MOST );
	opus_shares_most ( shares, OPUS_JUDGE_SCALE, of.channels );
	shares.shared = of.plan.shared;
	shares.apart = of.plan.apart;
	shares.kept = of.kept;

	for ( int32_t i = 0; i < of.music.end; i++ ) {

		shares.extra [ i ] = of.plan.boosts [ i ];
		total -= of.plan.boosts [ i ] > 0 ? 24 : 0;

	}

	opus_shares_make ( shares, to, 0, of.music.end, trim, total, OPUS_JUDGE_SCALE, of.channels );

	for ( int32_t i = 0; i < of.music.end; i++ )
		shares.bits [ i ] += shares.fine [ i ] * of.channels << 3;

}

void sound::opus_maker_boost ( opus_maker& of, int32_t total ) {

	opus_choices& plan = of.plan;
	float low = -20.0f;
	float high = 20.0f;
	int32_t wants [ OPUS_BANDS ] = { };

	for ( int32_t k = 0; k < 12; k++ ) {

		float middle = ( low + high ) * 0.5f;
		float sum = 0.0f;

		for ( int32_t i = 0; i < of.music.end; i++ ) {

			float count = static_cast < float > ( of.channels * ( opus_edge ( i + 1 ) - opus_edge ( i ) ) << OPUS_JUDGE_SCALE );
			float bits = stock::max ( plan.needs [ i ] + middle, 0.0f ) * count;

			wants [ i ] = stock::to_int32 ( bits * 8.0f );
			sum += bits * 8.0f;

		}

		if ( sum > static_cast < float > ( total ) )
			high = middle;
		else
			low = middle;

	}

	for ( int32_t turn = 0; turn < OPUS_MAKING_TURNS; turn++ ) {

		opus_shares shares;

		opus_maker_share ( of, plan.trim, total, shares );

		for ( int32_t i = 0; i < of.music.end; i++ ) {

			int32_t wide = of.channels * ( opus_edge ( i + 1 ) - opus_edge ( i ) ) << OPUS_JUDGE_SCALE;
			int32_t step = stock::min ( wide << 3, stock::max ( 48, wide ) );
			int32_t more = stock::to_int32 ( static_cast < float > ( stock::min ( wants [ i ], shares.most [ i ] ) - shares.bits [ i ] ) * OPUS_MAKING_BOOST );

			plan.boosts [ i ] = stock::max ( plan.boosts [ i ] + ( more + ( more > 0 ? step / 2 : -step / 2 ) ) / step * step, 0 );

		}

	}

}

void sound::opus_maker_put ( opus_maker& of, uint8_t* bytes, int32_t size ) {

	uint8_t filled [ 2 ] [ OPUS_BANDS ] = { };
	opus_music& music = of.music;
	opus_choices& plan = of.plan;
	opus_shares shares;
	opus_range to;
	uint32_t seed = 0;
	int32_t total = size << 6;

	opus_range_write ( to, bytes, size );
	opus_range_rare ( to, 15, plan.silent );

	if ( plan.silent ) {

		opus_range_close ( to );

		for ( int32_t c = 0; c < 2; c++ )
			for ( int32_t i = 0; i < OPUS_BANDS; i++ )
				music.levels [ c ] [ i ] = OPUS_MUSIC_QUIET;

		return;

	}

	opus_music_tune ( to, plan.comb );
	opus_range_rare ( to, 3, plan.brief );
	opus_maker_levels ( of, to );
	opus_music_changes ( music, to, plan.brief, OPUS_JUDGE_SCALE, plan.changes, plan.second );
	plan.spread = opus_music_spread ( to, plan.spread );
	opus_shares_most ( shares, OPUS_JUDGE_SCALE, of.channels );
	opus_maker_boost ( of, total - opus_range_eighths ( to ) );
	plan.trim = opus_music_trim ( music, to, shares, OPUS_JUDGE_SCALE, plan.boosts, plan.trim );

	int32_t left = total - opus_range_eighths ( to ) - 1;
	int32_t kept = plan.brief && left >= ( OPUS_JUDGE_SCALE + 2 ) << 3 ? 8 : 0;

	shares.shared = plan.shared;
	shares.apart = plan.apart;
	shares.kept = of.kept;
	opus_shares_make ( shares, to, 0, music.end, plan.trim, left - kept, OPUS_JUDGE_SCALE, of.channels );
	opus_music_fine ( music, to, shares, of.wanted );
	opus_bands_read ( to, shares, of.bins, of.channels, 0, music.end, plan.brief, plan.spread, plan.changes, total - kept, OPUS_JUDGE_SCALE, seed, filled );

	if ( kept > 0 )
		opus_range_bits ( to, 1, of.brief ? 0 : 1 );

	opus_music_late ( music, to, shares, size * 8 - opus_range_used ( to ), of.wanted );
	opus_range_close ( to );
	of.kept = shares.coded;
	of.brief = plan.brief;

}