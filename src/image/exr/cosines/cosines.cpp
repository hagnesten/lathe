#include "image/exr/cosines/cosines.h"
#include "image/exr/piz/piz.h"
#include "image/exr/unpacking/unpacking.h"
#include "image/jpeg/jpeg.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"

bool image::dwa_unpack ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, stock::list < uint16_t >& curve, stock::list < uint8_t >& planes ) {

	dwa_reader in;

	if ( size < DWA_HEAD )
		return false;

	for ( int32_t i = 0; i < DWA_NUMBERS; i++ ) {

		in.numbers [ i ] = static_cast < int64_t > ( stock::read_le64 ( from + i * 8 ) );

		if ( in.numbers [ i ] < 0 || in.numbers [ i ] > EXR_BLOCK_MOST * 2 )
			return false;

	}

	int64_t version = in.numbers [ static_cast < int32_t > ( dwa_number::VERSION ) ];
	int32_t head = DWA_HEAD;

	if ( version > DWA_NEWEST )
		return false;

	if ( version == DWA_NEWEST ) {

		int32_t length = size - head >= 2 ? stock::read_le16 ( from + head ) : 0;

		if ( length < 2 || length > size - head || !dwa_rules_read ( in, from + head + 2, length - 2 ) )
			return false;

		head += length;

	} else {

		dwa_rules_old ( in );

	}

	int64_t told = in.numbers [ static_cast < int32_t > ( dwa_number::PACKED_SIZE ) ] + in.numbers [ static_cast < int32_t > ( dwa_number::WAVES_SIZE ) ] + in.numbers [ static_cast < int32_t > ( dwa_number::MEANS_SIZE ) ] + in.numbers [ static_cast < int32_t > ( dwa_number::RUNS_SIZE ) ];

	if ( told > size - head )
		return false;

	dwa_channels_sort ( in, part, box );

	if ( !dwa_parts_read ( in, part, from + head ) )
		return false;

	dwa_curve ( curve );

	int32_t which [ 3 ];

	while ( dwa_trio ( in, part, which ) )
		if ( !dwa_waves ( in, part, which, 3, curve.data ( ), planes.data ( ) ) )
			return false;

	for ( int32_t c = 0; c < in.channels.count ( ); c++ ) {

		const dwa_channel& one = in.channels [ c ];
		int32_t bytes = exr_sample_bytes ( part.channels [ c ].kind );
		int32_t count = one.wide * one.high;
		uint8_t* target = planes.data ( ) + one.target;

		if ( one.done || count == 0 )
			continue;

		if ( one.scheme == dwa_scheme::WAVES ) {

			if ( !dwa_waves ( in, part, &c, 1, part.channels [ c ].logarithmic ? nullptr : curve.data ( ), planes.data ( ) ) )
				return false;

			continue;

		}

		if ( one.scheme == dwa_scheme::PACKED ) {

			stock::bytes_copy ( target, in.packed.data ( ) + one.source, count * bytes );

			continue;

		}

		for ( int32_t k = 0; k < bytes; k++ )
			for ( int32_t i = 0; i < count; i++ )
				target [ i * bytes + k ] = in.runs [ one.source + k * count + i ];

	}

	return true;

}

bool image::dwa_rules_read ( dwa_reader& in, const uint8_t* from, int32_t size ) {

	int32_t at = 0;

	while ( at < size ) {

		dwa_rule rule;
		int32_t end = at;

		while ( end < size && from [ end ] != 0 )
			end++;

		if ( size - end < 3 )
			return false;

		int32_t place = ( from [ end + 1 ] >> 4 ) - 1;
		int32_t scheme = ( from [ end + 1 ] >> 2 ) & 3;

		if ( place > 2 || scheme > static_cast < int32_t > ( dwa_scheme::RUNS ) || from [ end + 2 ] > 2 )
			return false;

		rule.ending = stock::text ( reinterpret_cast < const char* > ( from + at ), end - at );
		rule.place = place;
		rule.scheme = static_cast < dwa_scheme > ( scheme );
		rule.kind = static_cast < exr_sample > ( from [ end + 2 ] );
		rule.any_case = ( from [ end + 1 ] & 1 ) != 0;
		in.rules.push ( stock::move ( rule ) );
		at = end + 3;

	}

	return true;

}

void image::dwa_rules_old ( dwa_reader& in ) {

	const char* names [ 14 ] = { "r", "red", "g", "grn", "green", "b", "blu", "blue", "y", "by", "ry", "a", "a", "a" };
	const int32_t places [ 14 ] = { 0, 0, 1, 1, 1, 2, 2, 2, -1, -1, -1, -1, -1, -1 };

	for ( int32_t i = 0; i < 25; i++ ) {

		dwa_rule rule;
		int32_t name = i < 22 ? i / 2 : i - 11;

		rule.ending = names [ name ];
		rule.place = places [ name ];
		rule.scheme = i < 22 ? dwa_scheme::WAVES : dwa_scheme::RUNS;
		rule.kind = static_cast < exr_sample > ( i < 22 ? 1 + i % 2 : i - 22 );
		rule.any_case = true;
		in.rules.push ( stock::move ( rule ) );

	}

}

void image::dwa_channels_sort ( dwa_reader& in, const exr_part& part, const exr_box& box ) {

	int32_t target = 0;
	int32_t sources [ 3 ] = { };

	for ( const exr_channel& one : part.channels ) {

		dwa_channel made;
		int32_t dot = one.name.find_last ( '.' );
		stock::text ending = one.name.part ( dot + 1, one.name.size ( ) - dot - 1 );

		for ( const dwa_rule& rule : in.rules ) {

			if ( rule.kind != one.kind || !( rule.any_case ? stock::equal_folded ( rule.ending.get ( ), ending.get ( ) ) : rule.ending == ending ) )
				continue;

			made.scheme = rule.scheme;
			made.place = rule.place >= 0 ? rule.place : made.place;

		}

		made.layer = one.name.part ( 0, dot < 0 ? 0 : dot );
		made.wide = exr_samples ( box.x, box.width, one.x_step );
		made.high = exr_samples ( box.y, box.height, one.y_step );
		made.target = target;

		int32_t bytes = made.wide * made.high * exr_sample_bytes ( one.kind );

		made.source = sources [ static_cast < int32_t > ( made.scheme ) ];
		sources [ static_cast < int32_t > ( made.scheme ) ] += bytes;
		target += bytes;
		in.channels.push ( stock::move ( made ) );

	}

}

bool image::dwa_parts_read ( dwa_reader& in, const exr_part& part, const uint8_t* from ) {

	int32_t packed_size = static_cast < int32_t > ( in.numbers [ static_cast < int32_t > ( dwa_number::PACKED_SIZE ) ] );
	int32_t waves_size = static_cast < int32_t > ( in.numbers [ static_cast < int32_t > ( dwa_number::WAVES_SIZE ) ] );
	int32_t means_size = static_cast < int32_t > ( in.numbers [ static_cast < int32_t > ( dwa_number::MEANS_SIZE ) ] );
	int32_t runs_size = static_cast < int32_t > ( in.numbers [ static_cast < int32_t > ( dwa_number::RUNS_SIZE ) ] );
	int64_t runs_whole = in.numbers [ static_cast < int32_t > ( dwa_number::RUNS_WHOLE ) ];
	int64_t waves_count = in.numbers [ static_cast < int32_t > ( dwa_number::WAVES_COUNT ) ];
	int64_t means_count = in.numbers [ static_cast < int32_t > ( dwa_number::MEANS_COUNT ) ];
	int64_t packed_whole = 0;
	int64_t runs_raw = 0;
	int64_t blocks = 0;

	for ( int32_t c = 0; c < in.channels.count ( ); c++ ) {

		const dwa_channel& one = in.channels [ c ];
		int64_t bytes = static_cast < int64_t > ( one.wide ) * one.high * exr_sample_bytes ( part.channels [ c ].kind );

		packed_whole += one.scheme == dwa_scheme::PACKED ? bytes : 0;
		runs_raw += one.scheme == dwa_scheme::RUNS ? bytes : 0;

		if ( one.scheme != dwa_scheme::WAVES )
			continue;

		if ( part.channels [ c ].kind == exr_sample::UINT32 )
			return false;

		blocks += static_cast < int64_t > ( ( one.wide + 7 ) / 8 ) * ( ( one.high + 7 ) / 8 );

	}

	if ( packed_whole > 0 && ( stock::inflate_zlib ( from, packed_size, in.packed, packed_whole ) != stock::inflate_error::NONE || in.packed.count ( ) != packed_whole ) )
		return false;

	from += packed_size;

	if ( means_count != blocks || waves_count > blocks * DWA_BLOCK )
		return false;

	in.waves.resize ( static_cast < int32_t > ( waves_count ) );

	if ( waves_count > 0 && in.numbers [ static_cast < int32_t > ( dwa_number::WAVES_PACKING ) ] == 0 ) {

		if ( !piz_symbols ( from, waves_size, in.waves ) )
			return false;

	} else if ( waves_count > 0 ) {

		stock::list < uint8_t > words;

		if ( in.numbers [ static_cast < int32_t > ( dwa_number::WAVES_PACKING ) ] != 1 || stock::inflate_zlib ( from, waves_size, words, waves_count * 2 ) != stock::inflate_error::NONE || words.count ( ) != waves_count * 2 )
			return false;

		stock::bytes_copy ( in.waves.data ( ), words.data ( ), words.count ( ) );

	}

	from += waves_size;

	if ( means_count > 0 ) {

		if ( stock::inflate_zlib ( from, means_size, in.means, means_count * 2 ) != stock::inflate_error::NONE || in.means.count ( ) != means_count * 2 )
			return false;

		exr_unpack_halves ( in.means );

	}

	from += means_size;

	if ( runs_raw == 0 )
		return true;

	stock::list < uint8_t > runs;

	return runs_whole <= runs_raw * 2 && stock::inflate_zlib ( from, runs_size, runs, runs_whole ) == stock::inflate_error::NONE && exr_unpack_runs ( runs.data ( ), runs.count ( ), static_cast < int32_t > ( runs_raw ), in.runs );

}

bool image::dwa_trio ( const dwa_reader& in, const exr_part& part, int32_t* which ) {

	bool any = false;

	for ( int32_t c = 0; c < in.channels.count ( ); c++ ) {

		const dwa_channel& first = in.channels [ c ];
		int32_t found [ 3 ] = { -1, -1, -1 };

		if ( first.done || first.place != 0 || ( any && !( first.layer < in.channels [ which [ 0 ] ].layer ) ) )
			continue;

		for ( int32_t i = 0; i < in.channels.count ( ); i++ )
			if ( in.channels [ i ].place >= 0 && in.channels [ i ].layer == first.layer )
				found [ in.channels [ i ].place ] = i;

		bool whole = found [ 0 ] == c && found [ 1 ] >= 0 && found [ 2 ] >= 0;

		for ( int32_t i = 0; whole && i < 3; i++ )
			whole = in.channels [ found [ i ] ].scheme == dwa_scheme::WAVES && !in.channels [ found [ i ] ].done && part.channels [ found [ i ] ].x_step == part.channels [ c ].x_step && part.channels [ found [ i ] ].y_step == part.channels [ c ].y_step;

		if ( !whole )
			continue;

		for ( int32_t i = 0; i < 3; i++ )
			which [ i ] = found [ i ];

		any = true;

	}

	return any;

}

bool image::dwa_waves ( dwa_reader& in, const exr_part& part, const int32_t* which, int32_t count, const uint16_t* curve, uint8_t* planes ) {

	int32_t wide = in.channels [ which [ 0 ] ].wide;
	int32_t high = in.channels [ which [ 0 ] ].high;
	int32_t across = ( wide + 7 ) / 8;
	int32_t down = ( high + 7 ) / 8;
	const uint8_t* means = in.means.data ( ) + static_cast < int64_t > ( in.mean_at ) * 2;
	float values [ 3 ] [ DWA_BLOCK ];

	if ( static_cast < int64_t > ( across ) * down * count > in.means.count ( ) / 2 - in.mean_at )
		return false;

	in.mean_at += across * down * count;

	for ( int32_t i = 0; i < across * down; i++ ) {

		int32_t left = i % across * 8;
		int32_t top = i / across * 8;

		for ( int32_t c = 0; c < count; c++ )
			if ( !dwa_block ( in, stock::read_le16 ( means + ( static_cast < int64_t > ( c ) * across * down + i ) * 2 ), values [ c ] ) )
				return false;

		for ( int32_t k = 0; count == 3 && k < DWA_BLOCK; k++ ) {

			float light = values [ 0 ] [ k ];
			float blue = values [ 1 ] [ k ];
			float red = values [ 2 ] [ k ];

			values [ 0 ] [ k ] = light + 1.5747f * red;
			values [ 1 ] [ k ] = light - 0.1873f * blue - 0.4682f * red;
			values [ 2 ] [ k ] = light + 1.8556f * blue;

		}

		for ( int32_t c = 0; c < count; c++ ) {

			bool half = part.channels [ which [ c ] ].kind == exr_sample::HALF;
			uint8_t* target = planes + in.channels [ which [ c ] ].target;

			for ( int32_t y = top; y < stock::min ( top + 8, high ); y++ ) {

				for ( int32_t x = left; x < stock::min ( left + 8, wide ); x++ ) {

					uint16_t bits = stock::half_from_float ( values [ c ] [ ( y - top ) * 8 + x - left ] );
					int64_t at = static_cast < int64_t > ( y ) * wide + x;

					bits = curve != nullptr ? curve [ bits ] : bits;

					if ( half )
						store16 ( target + at * 2, bits );
					else
						store_float ( target + at * 4, stock::half_to_float ( bits ) );

				}

			}

		}

	}

	for ( int32_t c = 0; c < count; c++ )
		in.channels [ which [ c ] ].done = true;

	return true;

}

bool image::dwa_block ( dwa_reader& in, uint16_t mean, float* out ) {

	int32_t next = 1;
	uint32_t rows = 1;

	for ( int32_t i = 0; i < DWA_BLOCK; i++ )
		out [ i ] = 0.0f;

	out [ 0 ] = stock::half_to_float ( mean );

	while ( next < DWA_BLOCK ) {

		if ( in.wave_at >= in.waves.count ( ) )
			return false;

		uint16_t word = in.waves [ in.wave_at++ ];

		if ( word == DWA_RUN )
			break;

		if ( word > DWA_RUN ) {

			next += word & 255;

			continue;

		}

		int32_t place = jpeg_order [ next++ ];

		out [ place ] = stock::half_to_float ( word );
		rows |= 1u << ( place / 8 );

	}

	for ( int32_t row = 0; row < 8; row++ )
		if ( ( rows >> row & 1 ) != 0 )
			dwa_turn ( out + row * 8, 1 );

	for ( int32_t column = 0; column < 8; column++ )
		dwa_turn ( out + column, 8 );

	return true;

}

void image::dwa_turn ( float* values, int32_t step ) {

	constexpr float quarter = 0.35355339f;
	constexpr float one = 0.49039264f;
	constexpr float two = 0.46193977f;
	constexpr float three = 0.41573481f;
	constexpr float five = 0.27778512f;
	constexpr float six = 0.19134172f;
	constexpr float seven = 0.09754516f;
	float in [ 8 ];

	for ( int32_t i = 0; i < 8; i++ )
		in [ i ] = values [ i * step ];

	float sum = ( in [ 0 ] + in [ 4 ] ) * quarter;
	float rest = ( in [ 0 ] - in [ 4 ] ) * quarter;
	float outer = in [ 2 ] * two + in [ 6 ] * six;
	float inner = in [ 2 ] * six - in [ 6 ] * two;
	float even [ 4 ] = { sum + outer, rest + inner, rest - inner, sum - outer };
	float odd [ 4 ] = { in [ 1 ] * one + in [ 3 ] * three + in [ 5 ] * five + in [ 7 ] * seven, in [ 1 ] * three - in [ 3 ] * seven - in [ 5 ] * one - in [ 7 ] * five, in [ 1 ] * five - in [ 3 ] * one + in [ 5 ] * seven + in [ 7 ] * three, in [ 1 ] * seven - in [ 3 ] * five + in [ 5 ] * three - in [ 7 ] * one };

	for ( int32_t i = 0; i < 4; i++ ) {

		values [ i * step ] = even [ i ] + odd [ i ];
		values [ ( 7 - i ) * step ] = even [ i ] - odd [ i ];

	}

}

void image::dwa_curve ( stock::list < uint16_t >& curve ) {

	if ( !curve.empty ( ) )
		return;

	curve.fill ( DWA_CURVE, 0 );

	for ( int32_t i = 1; i < 0x7C00; i++ ) {

		float value = stock::half_to_float ( static_cast < uint16_t > ( i ) );
		float light = value <= 1.0f ? stock::pow ( value, DWA_CURVE_POWER ) : stock::exp ( DWA_CURVE_POWER * ( value - 1.0f ) );

		curve [ i ] = stock::half_from_float ( light );
		curve [ i | 0x8000 ] = static_cast < uint16_t > ( curve [ i ] | 0x8000 );

	}

}