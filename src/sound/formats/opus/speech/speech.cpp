#include "sound/formats/opus/speech/speech.h"
#include "sound/formats/opus/scaling/scaling.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constexpr uint8_t opus_gain_odds [ 3 ] [ 8 ] = {

	{ 224, 112, 44, 15, 3, 2, 1, 0 },
	{ 254, 237, 192, 132, 70, 23, 4, 0 },
	{ 255, 252, 226, 155, 61, 11, 2, 0 }

};

constexpr uint8_t opus_gain_steps [ 41 ] = {

	250, 245, 234, 203, 71, 50, 42, 38, 35, 33, 31, 29, 28, 27, 26, 25, 24, 23, 22, 21,
	20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1,
	0

};

constexpr uint8_t opus_lag_odds [ 32 ] = {

	253, 250, 244, 233, 212, 182, 150, 131, 120, 110, 98, 85, 72, 60, 49, 40, 32, 25, 19, 15,
	13, 11, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0

};

constexpr uint8_t opus_lag_steps [ 21 ] = { 210, 208, 206, 203, 199, 193, 183, 168, 142, 104, 74, 52, 37, 27, 20, 14, 10, 6, 4, 2, 0 };

constexpr uint8_t opus_bend_odds [ 34 ] = {

	223, 201, 183, 167, 152, 138, 124, 111, 98, 88, 79, 70, 62, 56, 50, 44, 39, 35, 31, 27,
	24, 21, 18, 16, 14, 12, 10, 8, 6, 4, 3, 2, 1, 0

};

constexpr uint8_t opus_bend_odds_low [ 11 ] = { 188, 176, 155, 138, 119, 97, 67, 43, 26, 10, 0 };

constexpr uint8_t opus_bend_odds_short [ 12 ] = { 165, 119, 80, 61, 47, 35, 27, 20, 14, 9, 4, 0 };

constexpr uint8_t opus_bend_odds_low_short [ 3 ] = { 113, 63, 0 };

constexpr int8_t opus_bends [ 4 ] [ 34 ] = {

	{ 0, 0, 1, -1, 0, 1, -1, 0, -1, 1, -2, 2, -2, -2, 2, -3, 2, 3, -3, -4, 3, -4, 4, 4, -5, 5, -6, -5, 6, -7, 6, 5, 8, -9 },
	{ 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0, 1, -1, 0, 1, -1, -1, 1, -1, 2, 1, -1, 2, -2, -2, 2, -2, 2, 2, 3, -3 },
	{ 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1, -1, 1, 0, 0, 2, 1, -1, 2, -1, -1, 2, -1, 2, 2, -1, 3, -2, -2, -2, 3 },
	{ 0, 1, 0, 0, 1, 0, 1, -1, 2, -1, 2, -1, 2, 3, -2, 3, -2, -2, 4, 4, -3, 5, -3, -4, 6, -4, 6, 5, -5, 8, -6, -5, -7, 9 }

};

constexpr int8_t opus_bends_low [ 4 ] [ 11 ] = {

	{ 0, 2, -1, -1, -1, 0, 0, 1, 1, 0, 1 },
	{ 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
	{ 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0 },
	{ 0, -1, 2, 1, 0, 1, 1, 0, 0, -1, -1 }

};

constexpr int8_t opus_bends_short [ 2 ] [ 12 ] = {

	{ 0, 0, 1, -1, 1, -1, 2, -2, 2, -2, 3, -3 },
	{ 0, 1, 0, 1, -1, 2, -1, 2, -2, 3, -2, 3 }

};

constexpr int8_t opus_bends_low_short [ 2 ] [ 3 ] = {

	{ 0, 1, 0 },
	{ 0, 0, 1 }

};

constexpr uint8_t opus_habit_odds [ 3 ] = { 179, 99, 0 };

constexpr uint8_t opus_echo_odds_0 [ 8 ] = { 71, 56, 43, 30, 21, 12, 6, 0 };

constexpr uint8_t opus_echo_odds_1 [ 16 ] = { 199, 165, 144, 124, 109, 96, 84, 71, 61, 51, 42, 32, 23, 15, 8, 0 };

constexpr uint8_t opus_echo_odds_2 [ 32 ] = {

	241, 225, 211, 199, 187, 175, 164, 153, 142, 132, 123, 114, 105, 96, 88, 80, 72, 64, 57, 50,
	44, 38, 33, 29, 24, 20, 16, 12, 9, 5, 2, 0

};

constexpr int8_t opus_echoes_0 [ 8 ] [ 5 ] = {

	{ 4, 6, 24, 7, 5 },
	{ 0, 0, 2, 0, 0 },
	{ 12, 28, 41, 13, -4 },
	{ -9, 15, 42, 25, 14 },
	{ 1, -2, 62, 41, -9 },
	{ -10, 37, 65, -4, 3 },
	{ -6, 4, 66, 7, -8 },
	{ 16, 14, 38, -3, 33 }

};

constexpr int8_t opus_echoes_1 [ 16 ] [ 5 ] = {

	{ 13, 22, 39, 23, 12 },
	{ -1, 36, 64, 27, -6 },
	{ -7, 10, 55, 43, 17 },
	{ 1, 1, 8, 1, 1 },
	{ 6, -11, 74, 53, -9 },
	{ -12, 55, 76, -12, 8 },
	{ -3, 3, 93, 27, -4 },
	{ 26, 39, 59, 3, -8 },
	{ 2, 0, 77, 11, 9 },
	{ -8, 22, 44, -6, 7 },
	{ 40, 9, 26, 3, 9 },
	{ -7, 20, 101, -7, 4 },
	{ 3, -8, 42, 26, 0 },
	{ -15, 33, 68, 2, 23 },
	{ -2, 55, 46, -2, 15 },
	{ 3, -1, 21, 16, 41 }

};

constexpr int8_t opus_echoes_2 [ 32 ] [ 5 ] = {

	{ -6, 27, 61, 39, 5 },
	{ -11, 42, 88, 4, 1 },
	{ -2, 60, 65, 6, -4 },
	{ -1, -5, 73, 56, 1 },
	{ -9, 19, 94, 29, -9 },
	{ 0, 12, 99, 6, 4 },
	{ 8, -19, 102, 46, -13 },
	{ 3, 2, 13, 3, 2 },
	{ 9, -21, 84, 72, -18 },
	{ -11, 46, 104, -22, 8 },
	{ 18, 38, 48, 23, 0 },
	{ -16, 70, 83, -21, 11 },
	{ 5, -11, 117, 22, -8 },
	{ -6, 23, 117, -12, 3 },
	{ 3, -8, 95, 28, 4 },
	{ -10, 15, 77, 60, -15 },
	{ -1, 4, 124, 2, -4 },
	{ 3, 38, 84, 24, -25 },
	{ 2, 13, 42, 13, 31 },
	{ 21, -4, 56, 46, -1 },
	{ -1, 35, 79, -13, 19 },
	{ -7, 65, 88, -9, -14 },
	{ 20, 4, 81, 49, -29 },
	{ 20, 0, 75, 3, -17 },
	{ 5, -9, 44, 92, -8 },
	{ 1, -3, 22, 69, 31 },
	{ -6, 95, 41, -12, 5 },
	{ 39, 67, 16, -4, 1 },
	{ 0, -6, 120, 55, -36 },
	{ -13, 44, 122, 4, -24 },
	{ 81, 5, 11, 3, 7 },
	{ 2, 0, 9, 10, 88 }

};

constexpr uint8_t opus_block_odds [ 10 ] [ 18 ] = {

	{ 125, 51, 26, 18, 15, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 },
	{ 198, 105, 45, 22, 15, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 },
	{ 213, 162, 116, 83, 59, 43, 32, 24, 18, 15, 12, 9, 7, 6, 5, 3, 2, 0 },
	{ 239, 187, 116, 59, 28, 16, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 },
	{ 250, 229, 188, 135, 86, 51, 30, 19, 13, 10, 8, 6, 5, 4, 3, 2, 1, 0 },
	{ 249, 235, 213, 185, 156, 128, 103, 83, 66, 53, 42, 33, 26, 21, 17, 13, 10, 0 },
	{ 254, 249, 235, 206, 164, 118, 77, 46, 27, 16, 10, 7, 5, 4, 3, 2, 1, 0 },
	{ 255, 253, 249, 239, 220, 191, 156, 119, 85, 57, 37, 23, 15, 10, 6, 4, 2, 0 },
	{ 255, 253, 251, 246, 237, 223, 203, 179, 152, 124, 98, 75, 55, 40, 29, 21, 15, 0 },
	{ 255, 254, 253, 247, 220, 162, 106, 67, 42, 28, 18, 12, 9, 6, 4, 3, 2, 0 }

};

constexpr uint8_t opus_rate_odds [ 2 ] [ 9 ] = {

	{ 241, 190, 178, 132, 87, 74, 41, 14, 0 },
	{ 223, 193, 157, 140, 106, 57, 39, 18, 0 }

};

constexpr uint8_t opus_split_odds_1 [ 152 ] = {

	128, 0, 214, 42, 0, 235, 128, 21, 0, 244, 184, 72, 11, 0, 248, 214, 128, 42, 7, 0,
	248, 225, 170, 80, 25, 5, 0, 251, 236, 198, 126, 54, 18, 3, 0, 250, 238, 211, 159, 82,
	35, 15, 5, 0, 250, 231, 203, 168, 128, 88, 53, 25, 6, 0, 252, 238, 216, 185, 148, 108,
	71, 40, 18, 4, 0, 253, 243, 225, 199, 166, 128, 90, 57, 31, 13, 3, 0, 254, 246, 233,
	212, 183, 147, 109, 73, 44, 23, 10, 2, 0, 255, 250, 240, 223, 198, 166, 128, 90, 58, 33,
	16, 6, 1, 0, 255, 251, 244, 231, 210, 181, 146, 110, 75, 46, 25, 12, 5, 1, 0, 255,
	253, 248, 238, 221, 196, 164, 128, 92, 60, 35, 18, 8, 3, 1, 0, 255, 253, 249, 242, 229,
	208, 180, 146, 110, 76, 48, 27, 14, 7, 3, 1, 0

};

constexpr uint8_t opus_split_odds_2 [ 152 ] = {

	129, 0, 207, 50, 0, 236, 129, 20, 0, 245, 185, 72, 10, 0, 249, 213, 129, 42, 6, 0,
	250, 226, 169, 87, 27, 4, 0, 251, 233, 194, 130, 62, 20, 4, 0, 250, 236, 207, 160, 99,
	47, 17, 3, 0, 255, 240, 217, 182, 131, 81, 41, 11, 1, 0, 255, 254, 233, 201, 159, 107,
	61, 20, 2, 1, 0, 255, 249, 233, 206, 170, 128, 86, 50, 23, 7, 1, 0, 255, 250, 238,
	217, 186, 148, 108, 70, 39, 18, 6, 1, 0, 255, 252, 243, 226, 200, 166, 128, 90, 56, 30,
	13, 4, 1, 0, 255, 252, 245, 231, 209, 180, 146, 110, 76, 47, 25, 11, 4, 1, 0, 255,
	253, 248, 237, 219, 194, 163, 128, 93, 62, 37, 19, 8, 3, 1, 0, 255, 254, 250, 241, 226,
	205, 177, 145, 111, 79, 51, 30, 15, 6, 2, 1, 0

};

constexpr uint8_t opus_split_odds_4 [ 152 ] = {

	129, 0, 203, 54, 0, 234, 129, 23, 0, 245, 184, 73, 10, 0, 250, 215, 129, 41, 5, 0,
	252, 232, 173, 86, 24, 3, 0, 253, 240, 200, 129, 56, 15, 2, 0, 253, 244, 217, 164, 94,
	38, 10, 1, 0, 253, 245, 226, 189, 132, 71, 27, 7, 1, 0, 253, 246, 231, 203, 159, 105,
	56, 23, 6, 1, 0, 255, 248, 235, 213, 179, 133, 85, 47, 19, 5, 1, 0, 255, 254, 243,
	221, 194, 159, 117, 70, 37, 12, 2, 1, 0, 255, 254, 248, 234, 208, 171, 128, 85, 48, 22,
	8, 2, 1, 0, 255, 254, 250, 240, 220, 189, 149, 107, 67, 36, 16, 6, 2, 1, 0, 255,
	254, 251, 243, 227, 201, 166, 128, 90, 55, 29, 13, 5, 2, 1, 0, 255, 254, 252, 246, 234,
	213, 183, 147, 109, 73, 43, 22, 10, 4, 2, 1, 0

};

constexpr uint8_t opus_split_odds_8 [ 152 ] = {

	130, 0, 200, 58, 0, 231, 130, 26, 0, 244, 184, 76, 12, 0, 249, 214, 130, 43, 6, 0,
	252, 232, 173, 87, 24, 3, 0, 253, 241, 203, 131, 56, 14, 2, 0, 254, 246, 221, 167, 94,
	35, 8, 1, 0, 254, 249, 232, 193, 130, 65, 23, 5, 1, 0, 255, 251, 239, 211, 162, 99,
	45, 15, 4, 1, 0, 255, 251, 243, 223, 186, 131, 74, 33, 11, 3, 1, 0, 255, 252, 245,
	230, 202, 158, 105, 57, 24, 8, 2, 1, 0, 255, 253, 247, 235, 214, 179, 132, 84, 44, 19,
	7, 2, 1, 0, 255, 254, 250, 240, 223, 196, 159, 112, 69, 36, 15, 6, 2, 1, 0, 255,
	254, 253, 245, 231, 209, 176, 136, 93, 55, 27, 11, 3, 2, 1, 0, 255, 254, 253, 252, 239,
	221, 194, 158, 117, 76, 42, 18, 4, 3, 2, 1, 0

};

constexpr uint8_t opus_split_rows [ 17 ] = { 0, 0, 2, 5, 9, 14, 20, 27, 35, 44, 54, 65, 77, 90, 104, 119, 135 };

constexpr uint8_t opus_sign_odds [ 6 ] [ 7 ] = {

	{ 254, 49, 67, 77, 82, 93, 99 },
	{ 198, 11, 18, 24, 31, 36, 45 },
	{ 255, 46, 66, 78, 87, 94, 104 },
	{ 208, 14, 21, 32, 42, 51, 66 },
	{ 255, 94, 104, 109, 112, 115, 118 },
	{ 248, 53, 69, 80, 88, 95, 102 }

};

constexpr int16_t opus_lean_steps [ 16 ] = { -13732, -10050, -8266, -7526, -6500, -5000, -2950, -820, 820, 2950, 5000, 6500, 7526, 8266, 10050, 13732 };

constexpr uint8_t opus_lean_odds [ 25 ] = {

	249, 247, 246, 245, 244, 234, 210, 202, 201, 200, 197, 174, 82, 59, 56, 55, 54, 46, 22, 12,
	11, 10, 9, 7, 0

};

constexpr uint8_t opus_heard_odds [ 4 ] = { 232, 158, 10, 0 };

constexpr uint8_t opus_quiet_odds [ 2 ] = { 230, 0 };

constexpr uint8_t opus_between_odds [ 5 ] = { 243, 221, 192, 181, 0 };

constexpr uint8_t opus_half_odds [ 2 ] = { 120, 0 };

constexpr uint8_t opus_scale_odds [ 3 ] = { 128, 64, 0 };

constexpr uint8_t opus_middle_odds [ 2 ] = { 64, 0 };

constexpr uint8_t opus_spare_odds_2 [ 3 ] = { 203, 150, 0 };

constexpr uint8_t opus_spare_odds_3 [ 7 ] = { 215, 195, 166, 125, 110, 82, 0 };

constexpr uint8_t opus_even_3 [ 3 ] = { 171, 85, 0 };

constexpr uint8_t opus_even_4 [ 4 ] = { 192, 128, 64, 0 };

constexpr uint8_t opus_even_5 [ 5 ] = { 205, 154, 102, 51, 0 };

constexpr uint8_t opus_even_6 [ 6 ] = { 213, 171, 128, 85, 43, 0 };

constexpr uint8_t opus_even_8 [ 8 ] = { 224, 192, 160, 128, 96, 64, 32, 0 };

constexpr int32_t opus_scales [ 3 ] = { 15565, 12288, 8192 };

constexpr int32_t opus_offsets [ 2 ] [ 2 ] = { { 100, 240 }, { 32, 100 } };

void sound::opus_voice_rate ( opus_voice& of, int32_t rate ) {

	if ( of.rate == rate )
		return;

	opus_raise_open ( of.raise, rate );
	opus_voice_forget ( of );
	of.rate = rate;

}

void sound::opus_voice_forget ( opus_voice& of ) {

	of.fresh = true;
	of.lag = 100;
	of.level = 10;
	of.kind = 0;
	stock::bytes_zero ( of.past, sizeof ( of.past ) );
	stock::bytes_zero ( of.tail, sizeof ( of.tail ) );

}

void sound::opus_voice_picks ( opus_voice& of, opus_range& from, bool heard, opus_follow follow ) {

	opus_picks& to = of.picks;
	int32_t first = heard ? opus_range_pick ( from, opus_heard_odds, 8 ) + 2 : opus_range_pick ( from, opus_quiet_odds, 8 );
	bool whole = of.parts == OPUS_SPEECH_PARTS;
	bool linked = follow == opus_follow::LINKED;

	to.kind = first >> 1;
	to.rough = first & 1;

	for ( int32_t i = 0; i < of.parts; i++ ) {

		if ( i > 0 || linked ) {

			to.gains [ i ] = static_cast < int8_t > ( opus_range_pick ( from, opus_gain_steps, 8 ) );

			continue;

		}

		int32_t high = opus_range_pick ( from, opus_gain_odds [ to.kind ], 8 );

		to.gains [ i ] = static_cast < int8_t > ( high * 8 + opus_range_pick ( from, opus_even_8, 8 ) );

	}

	opus_shape_read ( from, opus_book_of ( of.rate ), to.kind == OPUS_SPEECH_VOICED, to.shape );
	to.between = whole ? opus_range_pick ( from, opus_between_odds, 8 ) : 4;

	if ( to.kind == OPUS_SPEECH_VOICED ) {

		const uint8_t* const odds [ 3 ] = { opus_echo_odds_0, opus_echo_odds_1, opus_echo_odds_2 };
		int32_t step = linked && of.last_kind == OPUS_SPEECH_VOICED ? opus_range_pick ( from, opus_lag_steps, 8 ) : 0;

		if ( step > 0 ) {

			to.lag = static_cast < int16_t > ( of.last_lag + step - 9 );

		} else {

			to.lag = opus_range_pick ( from, opus_lag_odds, 8 ) * ( of.rate >> 1 );
			to.lag += opus_range_pick ( from, of.rate == 16 ? opus_even_8 : of.rate == 12 ? opus_even_6 : opus_even_4, 8 );

		}

		of.last_lag = to.lag;
		to.bend = opus_range_pick ( from, of.rate == 8 ? whole ? opus_bend_odds_low : opus_bend_odds_low_short : whole ? opus_bend_odds : opus_bend_odds_short, 8 );
		to.habit = opus_range_pick ( from, opus_habit_odds, 8 );

		for ( int32_t i = 0; i < of.parts; i++ )
			to.echoes [ i ] = opus_range_pick ( from, odds [ to.habit ], 8 );

		to.scale = follow == opus_follow::ALONE ? opus_range_pick ( from, opus_scale_odds, 8 ) : 0;

	}

	of.last_kind = to.kind;
	to.seed = opus_range_pick ( from, opus_even_4, 8 );

}

void sound::opus_voice_split ( opus_range& from, int32_t sum, int32_t count, int32_t* out ) {

	const uint8_t* odds = count == 16 ? opus_split_odds_8 : count == 8 ? opus_split_odds_4 : count == 4 ? opus_split_odds_2 : opus_split_odds_1;
	int32_t left = sum > 0 ? opus_range_pick ( from, odds + opus_split_rows [ sum ], 8 ) : 0;

	if ( count == 2 ) {

		out [ 0 ] = left;
		out [ 1 ] = sum - left;

		return;

	}

	opus_voice_split ( from, left, count / 2, out );
	opus_voice_split ( from, sum - left, count / 2, out + count / 2 );

}

void sound::opus_voice_pulses ( const opus_voice& of, opus_range& from, int32_t* pulses ) {

	int32_t count = of.parts * of.rate * 5;
	int32_t blocks = ( count + 15 ) / 16;
	int32_t sums [ OPUS_SPEECH_BLOCKS ] = { };
	int32_t deeps [ OPUS_SPEECH_BLOCKS ] = { };
	const uint8_t* odds = opus_block_odds [ opus_range_pick ( from, opus_rate_odds [ of.picks.kind >> 1 ], 8 ) ];
	const uint8_t* signs = opus_sign_odds [ of.picks.kind * 2 + of.picks.rough ];

	for ( int32_t i = 0; i < blocks; i++ ) {

		sums [ i ] = opus_range_pick ( from, odds, 8 );

		while ( sums [ i ] == 17 ) {

			deeps [ i ]++;
			sums [ i ] = opus_range_pick ( from, opus_block_odds [ 9 ] + ( deeps [ i ] == 10 ? 1 : 0 ), 8 );

		}

	}

	for ( int32_t i = 0; i < blocks; i++ )
		opus_voice_split ( from, sums [ i ], 16, pulses + i * 16 );

	for ( int32_t i = 0; i < blocks * 16; i++ )
		for ( int32_t d = 0; d < deeps [ i / 16 ]; d++ )
			pulses [ i ] = pulses [ i ] * 2 + opus_range_pick ( from, opus_half_odds, 8 );

	for ( int32_t i = 0; i < blocks * 16; i++ ) {

		uint8_t sign [ 2 ] = { signs [ stock::min ( sums [ i / 16 ], 6 ) ], 0 };

		if ( pulses [ i ] > 0 && opus_range_pick ( from, sign, 8 ) == 0 )
			pulses [ i ] = -pulses [ i ];

	}

}

void sound::opus_voice_plan ( opus_voice& of, opus_follow follow, opus_plan& plan ) {

	const opus_picks& picks = of.picks;
	const opus_book& book = opus_book_of ( of.rate );
	int32_t lines [ OPUS_ORDER_MOST ] = { };
	int32_t between [ OPUS_ORDER_MOST ] = { };

	for ( int32_t i = 0; i < of.parts; i++ ) {

		if ( i == 0 && follow != opus_follow::LINKED ) {

			of.level = stock::max ( static_cast < int32_t > ( picks.gains [ i ] ), of.level - 16 );

		} else {

			int32_t step = picks.gains [ i ] - 4;
			int32_t wide = 8 + of.level;

			of.level += step > wide ? step * 2 - wide : step;

		}

		of.level = stock::clamp ( of.level, 0, 63 );
		plan.gains [ i ] = opus_power ( stock::min ( opus_scale ( 1907825, of.level ) + 2090, 3967 ) );

	}

	opus_shape_lines ( book, picks.shape, lines );
	opus_shape_filter ( lines, book.order, plan.filters [ 1 ] );

	if ( of.fresh )
		of.picks.between = 4;

	for ( int32_t i = 0; i < book.order; i++ )
		between [ i ] = of.lines [ i ] + ( picks.between * ( lines [ i ] - of.lines [ i ] ) >> 2 );

	if ( picks.between < 4 )
		opus_shape_filter ( between, book.order, plan.filters [ 0 ] );
	else
		stock::bytes_copy ( plan.filters [ 0 ], plan.filters [ 1 ], sizeof ( plan.filters [ 0 ] ) );

	for ( int32_t k = 0; of.lost && k < 2; k++ )
		opus_shape_widen ( plan.filters [ k ], book.order, OPUS_SPEECH_WIDER );

	stock::bytes_copy ( of.lines, lines, sizeof ( lines ) );
	stock::bytes_copy ( of.filter, plan.filters [ 1 ], sizeof ( of.filter ) );

	if ( picks.kind != OPUS_SPEECH_VOICED ) {

		for ( int32_t i = 0; of.lost && of.kind == OPUS_SPEECH_VOICED && i < 2; i++ ) {

			plan.lags [ i ] = of.lag;
			plan.echoes [ i ] [ 2 ] = 4096;

		}

		return;

	}

	const int8_t* const echoes [ 3 ] = { opus_echoes_0 [ 0 ], opus_echoes_1 [ 0 ], opus_echoes_2 [ 0 ] };
	bool whole = of.parts == OPUS_SPEECH_PARTS;

	for ( int32_t i = 0; i < of.parts; i++ ) {

		int32_t bend = of.rate == 8 ? whole ? opus_bends_low [ i ] [ picks.bend ] : opus_bends_low_short [ i ] [ picks.bend ] : whole ? opus_bends [ i ] [ picks.bend ] : opus_bends_short [ i ] [ picks.bend ];

		plan.lags [ i ] = stock::clamp ( of.rate * 2 + picks.lag + bend, of.rate * 2, of.rate * 18 );

		for ( int32_t k = 0; k < OPUS_SPEECH_REACH; k++ )
			plan.echoes [ i ] [ k ] = static_cast < int16_t > ( echoes [ picks.habit ] [ picks.echoes [ i ] * OPUS_SPEECH_REACH + k ] * 128 );

	}

	plan.scale = opus_scales [ picks.scale ];

}

void sound::opus_voice_sound ( opus_voice& of, opus_plan& plan, const int32_t* pulses, int16_t* out ) {

	const opus_picks& picks = of.picks;
	int32_t order = opus_book_of ( of.rate ).order;
	int32_t part = of.rate * 5;
	int32_t memory = of.rate * 20;
	int32_t offset = opus_offsets [ picks.kind >> 1 ] [ picks.rough ] * 16;
	int32_t seed = picks.seed;
	int32_t echo [ OPUS_SPEECH_MOST * 2 ] = { };
	int32_t tail [ OPUS_ORDER_MOST + OPUS_SPEECH_MOST / OPUS_SPEECH_PARTS ] = { };
	bool whole = picks.kind == OPUS_SPEECH_VOICED;

	stock::bytes_copy ( tail, of.tail, sizeof ( of.tail ) );

	for ( int32_t k = 0; k < of.parts; k++ ) {

		const int16_t* filter = plan.filters [ k >> 1 ];
		int16_t* to = out + k * part;
		int32_t gain = plan.gains [ k ];
		int32_t over = opus_over ( gain, 47 );
		int32_t change = gain != of.gain ? opus_divide ( of.gain, gain, 16 ) : 65536;
		int32_t at = memory + k * part;
		int32_t lag = plan.lags [ k ];
		bool voiced = lag > 0;

		if ( change != 65536 )
			for ( int32_t i = 0; i < OPUS_ORDER_MOST; i++ )
				tail [ i ] = opus_scale ( change, tail [ i ] );

		of.gain = gain;

		if ( voiced && ( k == 0 || ( k == 2 && picks.between < 4 ) ) ) {

			int32_t start = memory - lag - 2;

			if ( k == 2 )
				stock::bytes_copy ( of.past + memory, out, 2 * part * 2 );

			if ( k == 0 )
				over = opus_shift ( opus_scale ( over, plan.scale ), 2 );

			for ( int32_t i = start; i < memory; i++ ) {

				const int16_t* from = of.past + i + k * part;
				int32_t sum = 0;

				for ( int32_t j = 0; j < order; j++ )
					sum = opus_add ( sum, from [ -1 - j ] * filter [ j ] );

				echo [ at - memory + i ] = opus_scale ( over, opus_clip ( opus_round ( opus_add ( from [ 0 ] * 4096, -sum ), 12 ) ) );

			}

		} else if ( voiced && change != 65536 ) {

			for ( int32_t i = 1; i <= lag + 2; i++ )
				echo [ at - i ] = opus_scale ( change, echo [ at - i ] );

		}

		for ( int32_t i = 0; i < part; i++ ) {

			int32_t pulse = pulses [ k * part + i ];

			seed = opus_add ( opus_multiply ( seed, 196314165 ), 907633515 );

			int32_t value = opus_add ( opus_shift ( pulse, 14 ) - ( pulse > 0 ? 1280 : pulse < 0 ? -1280 : 0 ), offset );

			if ( seed < 0 )
				value = opus_add ( 0, -value );

			seed = opus_add ( seed, pulse );

			if ( voiced ) {

				const int32_t* from = echo + at + i - lag + 2;
				int32_t sum = 2;

				for ( int32_t j = 0; j < OPUS_SPEECH_REACH; j++ )
					sum = opus_add ( sum, opus_scale ( from [ -j ], plan.echoes [ k ] [ j ] ) );

				value = opus_add ( value, opus_shift ( sum, 1 ) );
				echo [ at + i ] = opus_shift ( value, 1 );

			}

			int32_t sum = order >> 1;

			for ( int32_t j = 0; j < order; j++ )
				sum = opus_add ( sum, opus_scale ( tail [ OPUS_ORDER_MOST + i - 1 - j ], filter [ j ] ) );

			tail [ OPUS_ORDER_MOST + i ] = opus_add ( value, opus_shift ( sum, 4 ) );
			to [ i ] = opus_clip ( opus_round ( opus_scale ( tail [ OPUS_ORDER_MOST + i ], gain >> 6 ), 8 ) );

		}

		stock::bytes_move ( tail, tail + part, sizeof ( of.tail ) );

	}

	stock::bytes_copy ( of.tail, tail, sizeof ( of.tail ) );
	of.kind = picks.kind;
	of.lag = whole ? plan.lags [ of.parts - 1 ] : 0;
	of.fresh = false;

}

void sound::opus_voice_guess ( opus_voice& of, int16_t* out ) {

	int32_t pulses [ OPUS_SPEECH_MOST ] = { };
	opus_plan plan;

	of.picks.kind = of.kind;
	of.picks.rough = 0;
	of.picks.between = 4;
	of.picks.seed = of.noise++;
	of.echo = of.lost ? of.echo : OPUS_SPEECH_ECHO;
	plan.scale = 16384;

	for ( int32_t i = 0; i < of.parts; i++ ) {

		plan.gains [ i ] = stock::max ( opus_scale ( i > 0 ? plan.gains [ i - 1 ] : of.gain, OPUS_SPEECH_FADE ), 65536 );
		plan.lags [ i ] = of.kind == OPUS_SPEECH_VOICED ? stock::clamp ( of.lag, of.rate * 2, of.rate * 18 ) : 0;
		plan.echoes [ i ] [ 2 ] = static_cast < int16_t > ( of.echo );
		of.echo = opus_scale ( of.echo, OPUS_SPEECH_ECHO_FADE );

	}

	stock::bytes_copy ( plan.filters [ 0 ], of.filter, sizeof ( of.filter ) );
	stock::bytes_copy ( plan.filters [ 1 ], of.filter, sizeof ( of.filter ) );

	bool fresh = of.fresh;

	opus_voice_sound ( of, plan, pulses, out );
	of.fresh = fresh;
	of.level = 10;

}

void sound::opus_voice_meet ( opus_voice& of, bool lost, int16_t* out ) {

	int32_t count = of.parts * of.rate * 5;
	float power = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		power += static_cast < float > ( out [ i ] ) * static_cast < float > ( out [ i ] );

	power /= static_cast < float > ( count );

	if ( !lost && of.lost && power > of.power ) {

		float weight = stock::sqrt ( of.power / power );
		float step = ( 1.0f - weight ) * 4.0f / static_cast < float > ( count );

		for ( int32_t i = 0; i < count && weight < 1.0f; i++ ) {

			out [ i ] = static_cast < int16_t > ( static_cast < float > ( out [ i ] ) * weight );
			weight += step;

		}

	}

	of.lost = lost;
	of.power = power;

}

void sound::opus_voice_keep ( opus_voice& of, const int16_t* out ) {

	int32_t count = of.parts * of.rate * 5;
	int32_t kept = of.rate * 20 - count;

	stock::bytes_move ( of.past, of.past + count, kept * 2 );
	stock::bytes_copy ( of.past + kept, out, count * 2 );

}

void sound::opus_speech_leans ( opus_range& from, int32_t* leans ) {

	int32_t both = opus_range_pick ( from, opus_lean_odds, 8 );
	int32_t steps [ 2 ] = { both / 5 * 3, both % 5 * 3 };

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t at = steps [ i ] + opus_range_pick ( from, opus_even_3, 8 );
		int32_t inside = opus_range_pick ( from, opus_even_5, 8 );

		leans [ i ] = opus_lean_steps [ at ] + opus_scale ( opus_lean_steps [ at + 1 ] - opus_lean_steps [ at ], 6554 ) * ( 2 * inside + 1 );

	}

	leans [ 0 ] -= leans [ 1 ];

}

void sound::opus_speech_sides ( opus_speech& of, const int32_t* leans, int32_t count, int16_t* mid, int16_t* side ) {

	int32_t rate = of.voices [ 0 ].rate;
	int32_t slide = rate * 8;
	int32_t now [ 2 ] = { of.leans [ 0 ], of.leans [ 1 ] };
	int32_t steps [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ )
		steps [ i ] = opus_round ( ( leans [ i ] - of.leans [ i ] ) * ( 65536 / slide ), 16 );

	for ( int32_t i = 1; i <= count; i++ ) {

		for ( int32_t k = 0; k < 2; k++ )
			now [ k ] = i <= slide ? now [ k ] + steps [ k ] : leans [ k ];

		int32_t sum = ( mid [ i - 1 ] + mid [ i + 1 ] + mid [ i ] * 2 ) * 512;

		sum = opus_add ( side [ i ] * 256, opus_scale ( sum, now [ 0 ] ) );
		sum = opus_add ( sum, opus_scale ( mid [ i ] * 2048, now [ 1 ] ) );
		side [ i ] = opus_clip ( opus_round ( sum, 8 ) );

	}

	for ( int32_t i = 1; i <= count; i++ ) {

		int32_t left = mid [ i ] + side [ i ];
		int32_t right = mid [ i ] - side [ i ];

		mid [ i ] = opus_clip ( left );
		side [ i ] = opus_clip ( right );

	}

	of.leans [ 0 ] = leans [ 0 ];
	of.leans [ 1 ] = leans [ 1 ];

}

void sound::opus_speech_starts ( opus_speech& of, opus_range& from ) {

	bool spare [ 2 ] = { };
	int32_t frames = of.voices [ 0 ].frames;

	for ( int32_t c = 0; c < of.channels; c++ ) {

		for ( int32_t i = 0; i < frames; i++ )
			of.voices [ c ].heard [ i ] = opus_range_rare ( from, 1 );

		spare [ c ] = opus_range_rare ( from, 1 );

	}

	for ( int32_t c = 0; c < of.channels; c++ ) {

		int32_t which = !spare [ c ] ? 0 : frames == 1 ? 1 : opus_range_pick ( from, frames == 2 ? opus_spare_odds_2 : opus_spare_odds_3, 8 ) + 1;

		for ( int32_t i = 0; i < OPUS_SPEECH_FRAMES; i++ )
			of.voices [ c ].spare [ i ] = ( which >> i & 1 ) != 0;

	}

	for ( int32_t i = 0; i < frames; i++ ) {

		for ( int32_t c = 0; c < of.channels; c++ ) {

			opus_voice& voice = of.voices [ c ];
			int32_t pulses [ OPUS_SPEECH_MOST ] = { };
			int32_t leans [ 2 ] = { };

			if ( !voice.spare [ i ] )
				continue;

			if ( of.channels == 2 && c == 0 ) {

				opus_speech_leans ( from, leans );

				if ( !of.voices [ 1 ].spare [ i ] )
					opus_range_pick ( from, opus_middle_odds, 8 );

			}

			opus_voice_picks ( voice, from, true, i > 0 && voice.spare [ i - 1 ] ? opus_follow::LINKED : opus_follow::ALONE );
			opus_voice_pulses ( voice, from, pulses );

		}

	}

}

int32_t sound::opus_speech_frame ( opus_speech& of, opus_range* from, int32_t outs, float* const* out ) {

	int16_t made [ 2 ] [ OPUS_SPEECH_MOST + 2 ] = { };
	int32_t leans [ 2 ] = { of.leans [ 0 ], of.leans [ 1 ] };
	opus_voice& first = of.voices [ 0 ];
	int32_t at = first.frame;
	int32_t count = first.parts * first.rate * 5;
	bool middle = from ? false : of.middle;

	if ( from && at == 0 )
		opus_speech_starts ( of, *from );

	if ( from && of.channels == 2 ) {

		opus_speech_leans ( *from, leans );
		middle = !of.voices [ 1 ].heard [ at ] && opus_range_pick ( *from, opus_middle_odds, 8 ) == 1;

		if ( !middle && of.middle )
			opus_voice_forget ( of.voices [ 1 ] );

	}

	for ( int32_t c = 0; c < of.channels; c++ ) {

		opus_voice& voice = of.voices [ c ];
		int32_t pulses [ OPUS_SPEECH_MOST ] = { };
		opus_follow follow = at == 0 ? opus_follow::ALONE : c == 1 && of.middle ? opus_follow::STEADY : opus_follow::LINKED;
		opus_plan plan;

		voice.frame++;

		if ( c == 1 && middle )
			continue;

		if ( from ) {

			opus_voice_picks ( voice, *from, voice.heard [ at ], follow );
			opus_voice_pulses ( voice, *from, pulses );
			opus_voice_plan ( voice, follow, plan );
			opus_voice_sound ( voice, plan, pulses, made [ c ] + 2 );

		} else {

			opus_voice_guess ( voice, made [ c ] + 2 );

		}

		opus_voice_keep ( voice, made [ c ] + 2 );
		opus_voice_meet ( voice, !from, made [ c ] + 2 );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		made [ 0 ] [ i ] = of.mids [ i ];
		made [ 1 ] [ i ] = of.sides [ i ];
		of.mids [ i ] = made [ 0 ] [ count + i ];

		if ( of.channels == 2 )
			of.sides [ i ] = made [ 1 ] [ count + i ];

	}

	if ( of.channels == 2 && outs == 2 )
		opus_speech_sides ( of, leans, count, made [ 0 ], made [ 1 ] );

	opus_raise_run ( first.raise, made [ 0 ] + 1, count, out [ 0 ] );

	if ( outs == 2 && of.channels == 2 )
		opus_raise_run ( of.voices [ 1 ].raise, made [ 1 ] + 1, count, out [ 1 ] );
	else if ( outs == 2 && of.folding )
		opus_raise_run ( of.voices [ 1 ].raise, made [ 0 ] + 1, count, out [ 1 ] );
	else if ( outs == 2 )
		stock::bytes_copy ( out [ 1 ], out [ 0 ], first.parts * 240 * 4 );

	of.middle = middle;
	of.folding = false;

	return first.parts * 240;

}

void sound::opus_speech_read ( opus_speech& of, opus_range* from, int32_t rate, int32_t frames, int32_t parts, int32_t channels, float* const* out, int32_t outs ) {

	float* to [ 2 ] = { out [ 0 ], outs == 2 ? out [ 1 ] : nullptr };
	int32_t before = of.channels;

	if ( channels > before ) {

		of.voices [ 1 ] = opus_voice ( );
		of.leans [ 0 ] = 0;
		of.leans [ 1 ] = 0;
		of.sides [ 0 ] = 0;
		of.sides [ 1 ] = 0;

	}

	of.folding = channels < before && of.voices [ 0 ].rate == rate;
	of.channels = channels;

	for ( int32_t c = 0; c < channels; c++ ) {

		opus_voice_rate ( of.voices [ c ], rate );
		of.voices [ c ].frames = frames;
		of.voices [ c ].parts = parts;
		of.voices [ c ].frame = 0;

	}

	if ( channels == 2 && before == 1 )
		of.voices [ 1 ].raise = of.voices [ 0 ].raise;

	for ( int32_t i = 0; i < frames; i++ ) {

		int32_t made = opus_speech_frame ( of, from, outs, to );

		to [ 0 ] += made;

		if ( to [ 1 ] )
			to [ 1 ] += made;

	}

}