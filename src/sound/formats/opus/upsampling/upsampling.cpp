#include "sound/formats/opus/upsampling/upsampling.h"
#include "sound/formats/opus/scaling/scaling.h"

constexpr int32_t opus_raise_even [ 3 ] = { 1746, 14986, -26453 };

constexpr int32_t opus_raise_odd [ 3 ] = { 6854, 25769, -9994 };

constexpr int16_t opus_raise_between [ 12 ] [ 4 ] = {

	{ 189, -600, 617, 30567 }, { 117, -159, -1070, 29704 }, { 52, 221, -2392, 28276 }, { -4, 529, -3350, 26341 },
	{ -48, 758, -3956, 23973 }, { -80, 905, -4235, 21254 }, { -99, 972, -4222, 18278 }, { -107, 967, -3957, 15143 },
	{ -103, 896, -3487, 11950 }, { -91, 773, -2865, 8798 }, { -71, 611, -2143, 5784 }, { -46, 425, -1375, 2996 }

};

void sound::opus_raise_open ( opus_raise& to, int32_t rate ) {

	to = opus_raise ( );
	to.rate = rate;

}

int16_t sound::opus_raise_turn ( int32_t* turns, int32_t value, const int32_t* by ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t gap = opus_add ( value, -turns [ i ] );
		int32_t part = opus_scale ( gap, by [ i ] );

		if ( i == 2 )
			part = opus_add ( part, gap );

		int32_t out = opus_add ( turns [ i ], part );

		turns [ i ] = opus_add ( value, part );
		value = out;

	}

	return opus_clip ( opus_round ( value, 10 ) );

}

void sound::opus_raise_run ( opus_raise& of, const int16_t* in, int32_t count, float* out ) {

	int32_t late = of.rate == 16 ? 7 : of.rate == 12 ? 4 : 0;
	int32_t step = of.rate == 16 ? 43691 : of.rate == 12 ? 32768 : 21846;

	for ( int32_t start = 0; start < count; start += of.rate ) {

		int16_t twice [ OPUS_RAISE_REACH + 32 ] = { };

		for ( int32_t i = 0; i < OPUS_RAISE_REACH; i++ )
			twice [ i ] = of.past [ i ];

		for ( int32_t i = 0; i < of.rate; i++ ) {

			int32_t at = start + i - late;
			int32_t value = ( at < 0 ? of.waiting [ at + late ] : in [ at ] ) * 1024;

			twice [ OPUS_RAISE_REACH + 2 * i ] = opus_raise_turn ( of.turns, value, opus_raise_even );
			twice [ OPUS_RAISE_REACH + 2 * i + 1 ] = opus_raise_turn ( of.turns + 3, value, opus_raise_odd );

		}

		for ( int32_t i = 0; i < 48; i++ ) {

			const int16_t* from = twice + ( i * step >> 16 );
			int32_t part = ( i * step & 65535 ) * 12 >> 16;
			int32_t sum = 0;

			for ( int32_t k = 0; k < 4; k++ )
				sum = opus_add ( sum, from [ k ] * opus_raise_between [ part ] [ k ] + from [ 7 - k ] * opus_raise_between [ 11 - part ] [ k ] );

			*out++ = static_cast < float > ( opus_clip ( opus_round ( sum, 15 ) ) ) / 32768.0f;

		}

		for ( int32_t i = 0; i < OPUS_RAISE_REACH; i++ )
			of.past [ i ] = twice [ 2 * of.rate + i ];

	}

	for ( int32_t i = 0; i < late; i++ )
		of.waiting [ i ] = in [ count - late + i ];

}