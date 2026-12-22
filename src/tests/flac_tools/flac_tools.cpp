#include "tests/flac_tools/flac_tools.h"
#include "sound/formats/flac/frames/frames.h"
#include "sound/formats/flac/reading/reading.h"
#include "sound/formats/ogg/ogg.h"
#include "image/output/output.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

void tests::flac_put_channel ( bit_writer& into, const flac_plan& plan, const int64_t* samples, int32_t count, int32_t bits ) {

	const int64_t fixed [ 5 ] [ 4 ] = { { }, { 1 }, { 2, -1 }, { 3, -3, 1 }, { 4, -6, 4, -1 } };
	const int64_t linear [ 4 ] = { 13, -5, 1, -1 };
	const int64_t* weights = plan.shape == flac_shape::LINEAR ? linear : fixed [ plan.order ];
	int32_t shift = plan.shape == flac_shape::LINEAR ? 3 : 0;
	uint32_t kind = plan.shape == flac_shape::VERBATIM ? 1u : static_cast < uint32_t > ( plan.order ) + ( plan.shape == flac_shape::FIXED ? 8u : 31u );
	stock::list < int64_t > values;

	bits_put ( into, kind << 1 | ( plan.wasted > 0 ? 1u : 0u ), 8 );

	if ( plan.wasted > 0 )
		bits_put ( into, 1, plan.wasted );

	bits -= plan.wasted;

	for ( int32_t i = 0; i < count; i++ )
		values.push ( samples [ i ] >> plan.wasted );

	int32_t plain = plan.shape == flac_shape::VERBATIM ? count : plan.order;

	for ( int32_t i = 0; i < plain; i++ )
		bits_put ( into, static_cast < uint64_t > ( values [ i ] ), bits );

	if ( plan.shape == flac_shape::VERBATIM )
		return;

	if ( plan.shape == flac_shape::LINEAR ) {

		bits_put ( into, 5 - 1, 4 );
		bits_put ( into, static_cast < uint64_t > ( shift ), 5 );

		for ( int32_t k = 0; k < plan.order; k++ )
			bits_put ( into, static_cast < uint64_t > ( linear [ k ] ), 5 );

	}

	for ( int32_t i = count - 1; i >= plan.order; i-- ) {

		int64_t sum = 0;

		for ( int32_t k = 0; k < plan.order; k++ )
			sum += weights [ k ] * values [ i - 1 - k ];

		values [ i ] -= sum >> shift;

	}

	flac_put_leftovers ( into, plan, values.data ( ), count );

}

void tests::flac_put_leftovers ( bit_writer& into, const flac_plan& plan, const int64_t* values, int32_t count ) {

	int32_t parts = count % FLAC_TOOLS_PARTS == 0 && count / FLAC_TOOLS_PARTS >= plan.order ? FLAC_TOOLS_PARTS : 1;

	bits_put ( into, 1, 2 );
	bits_put ( into, parts == 1 ? 0 : 2, 4 );

	for ( int32_t part = 0; part < parts; part++ ) {

		int32_t from = part == 0 ? plan.order : part * count / parts;
		int32_t to = ( part + 1 ) * count / parts;
		int64_t most = 0;
		int32_t low = 0;

		for ( int32_t i = from; i < to; i++ )
			most = stock::max ( most, values [ i ] < 0 ? -values [ i ] : values [ i ] );

		while ( most >> low > 4 )
			low++;

		if ( plan.raw_part && part == parts - 1 ) {

			bits_put ( into, 31, 5 );
			bits_put ( into, static_cast < uint64_t > ( low ) + 4, 5 );

			for ( int32_t i = from; i < to; i++ )
				bits_put ( into, static_cast < uint64_t > ( values [ i ] ), low + 4 );

			continue;

		}

		bits_put ( into, static_cast < uint64_t > ( low ), 5 );

		for ( int32_t i = from; i < to; i++ ) {

			uint64_t folded = static_cast < uint64_t > ( values [ i ] < 0 ? -values [ i ] * 2 - 1 : values [ i ] * 2 );

			for ( uint64_t high = folded >> low; high > 0; high-- )
				bits_put ( into, 0, 1 );

			bits_put ( into, 1, 1 );
			bits_put ( into, folded, low );

		}

	}

}

void tests::flac_put_frame ( bit_writer& into, const flac_plan& plan, const stock::list < int64_t >* samples, int32_t channels, int32_t from, int32_t count ) {

	int32_t start = into.bytes.count ( );
	int32_t arrangement = plan.arrangement < 0 ? channels - 1 : plan.arrangement;
	int32_t number = from / plan.block;

	bits_put ( into, 0xfff8, 16 );
	bits_put ( into, 0x70, 8 );
	bits_put ( into, static_cast < uint64_t > ( arrangement ) << 4, 8 );

	if ( number < 128 )
		bits_put ( into, static_cast < uint64_t > ( number ), 8 );
	else
		bits_put ( into, 0xc080u | static_cast < uint64_t > ( number >> 6 ) << 8 | static_cast < uint64_t > ( number & 63 ), 16 );

	bits_put ( into, static_cast < uint64_t > ( count - 1 ), 16 );
	bits_put ( into, sound::flac_sum_8 ( into.bytes.data ( ) + start, into.bytes.count ( ) - start ), 8 );

	for ( int32_t c = 0; c < channels; c++ ) {

		stock::list < int64_t > mixed;
		bool side = arrangement == FLAC_SIDE_RIGHT ? c == 0 : arrangement >= FLAC_LEFT_SIDE && c == 1;

		for ( int32_t i = from; i < from + count; i++ ) {

			if ( side )
				mixed.push ( samples [ 0 ] [ i ] - samples [ 1 ] [ i ] );
			else if ( arrangement == FLAC_MIDDLE_SIDE )
				mixed.push ( ( samples [ 0 ] [ i ] + samples [ 1 ] [ i ] ) >> 1 );
			else
				mixed.push ( samples [ c ] [ i ] );

		}

		flac_put_channel ( into, plan, mixed.data ( ), count, plan.bits + ( side ? 1 : 0 ) );

	}

	if ( into.count > 0 )
		bits_put ( into, 0, 8 - into.count );

	bits_put ( into, sound::flac_sum_16 ( into.bytes.data ( ) + start, into.bytes.count ( ) - start ), 16 );

}

void tests::flac_build ( const flac_plan& plan, const stock::list < int64_t >* samples, int32_t channels, stock::list < uint8_t >& out ) {

	bit_writer into;
	int32_t total = samples [ 0 ].count ( );

	bits_put ( into, 0x664c6143, 32 );
	bits_put ( into, 0x80, 8 );
	bits_put ( into, FLAC_FACTS_BYTES, 24 );
	bits_put ( into, static_cast < uint64_t > ( plan.block ), 16 );
	bits_put ( into, static_cast < uint64_t > ( plan.block ), 16 );
	bits_put ( into, 0, 48 );
	bits_put ( into, static_cast < uint64_t > ( plan.rate ), 20 );
	bits_put ( into, static_cast < uint64_t > ( channels - 1 ), 3 );
	bits_put ( into, static_cast < uint64_t > ( plan.bits - 1 ), 5 );
	bits_put ( into, plan.counted ? static_cast < uint64_t > ( total ) : 0, 36 );
	bits_put ( into, 0, 64 );
	bits_put ( into, 0, 64 );

	for ( int32_t at = 0; at < total; at += plan.block )
		flac_put_frame ( into, plan, samples, channels, at, stock::min ( plan.block, total - at ) );

	out = stock::move ( into.bytes );

}

void tests::flac_build_ogg ( const stock::list < uint8_t >& plain, stock::list < uint8_t >& out ) {

	int32_t head = 4 + 4 + FLAC_FACTS_BYTES;

	out.clear ( );

	for ( int32_t page = 0; page < 2; page++ ) {

		stock::list < uint8_t > body;
		int32_t start = out.count ( );

		if ( page == 0 )
			image::put_bytes ( body, "\x7f" "FLAC" "\x01\x00\x00\x00", FLAC_OGG_PREFIX );

		body.add ( plain.data ( ) + ( page == 0 ? 0 : head ), page == 0 ? head : plain.count ( ) - head );
		image::put_bytes ( out, "OggS", 4 );
		image::put8 ( out, 0 );
		image::put8 ( out, page == 0 ? OGG_FIRST : OGG_LAST );
		image::put_zeros ( out, 8 );
		image::put_le32 ( out, 77 );
		image::put_le32 ( out, static_cast < uint32_t > ( page ) );
		image::put_le32 ( out, 0 );
		image::put8 ( out, static_cast < uint32_t > ( body.count ( ) / 255 + 1 ) );

		for ( int32_t i = 0; i < body.count ( ) / 255; i++ )
			image::put8 ( out, 255 );

		image::put8 ( out, static_cast < uint32_t > ( body.count ( ) % 255 ) );
		out.add ( body.data ( ), body.count ( ) );
		stock::write_le32 ( out.data ( ) + start + 22, sound::ogg_page_crc ( out.data ( ) + start, out.count ( ) - start ) );

	}

}