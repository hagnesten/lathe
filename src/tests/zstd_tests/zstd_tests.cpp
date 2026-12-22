#include "tests/zstd_tests/zstd_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "image/output/output.h"
#include "stock/codecs/xxhash/xxhash.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void tests::zstd_bit_list::high_first ( uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- )
		bits.push ( ( value >> i ) & 1 );

}

void tests::zstd_bit_list::low_first ( uint32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		bits.push ( ( value >> i ) & 1 );

}

void tests::zstd_bit_list::close_backward ( stock::list < uint8_t >& into ) const {

	int32_t first = into.count ( );
	int32_t count = bits.count ( );

	image::put_zeros ( into, count / 8 + 1 );
	into [ first + count / 8 ] |= static_cast < uint8_t > ( 1 << ( count & 7 ) );

	for ( int32_t i = 0; i < count; i++ )
		into [ first + ( count - 1 - i ) / 8 ] |= static_cast < uint8_t > ( bits [ i ] << ( ( count - 1 - i ) & 7 ) );

}

void tests::zstd_bit_list::close_forward ( stock::list < uint8_t >& into ) const {

	int32_t first = into.count ( );

	image::put_zeros ( into, ( bits.count ( ) + 7 ) / 8 );

	for ( int32_t i = 0; i < bits.count ( ); i++ )
		into [ first + i / 8 ] |= static_cast < uint8_t > ( bits [ i ] << ( i & 7 ) );

}

void tests::zstd_put_frame ( stock::list < uint8_t >& into, int32_t kind, const stock::list < uint8_t >& body, int32_t length ) {

	image::put_le32 ( into, ZSTD_MAGIC );
	image::put8 ( into, 0 );
	image::put8 ( into, 0x38 );

	uint32_t head = 1u | static_cast < uint32_t > ( kind ) << 1 | static_cast < uint32_t > ( length ) << 3;

	image::put_le16 ( into, head & 0xffff );
	image::put8 ( into, head >> 16 );
	image::put_bytes ( into, body.data ( ), body.count ( ) );

}

void tests::zstd_put_shares ( stock::list < uint8_t >& into, const int16_t* shares, int32_t symbols, int32_t accuracy ) {

	zstd_bit_list out;
	int32_t left = 1 << accuracy;

	out.low_first ( static_cast < uint32_t > ( accuracy - 5 ), 4 );

	for ( int32_t s = 0; s < symbols && left > 0; s++ ) {

		int32_t wide = 1;

		while ( ( 1 << wide ) <= left + 1 )
			wide++;

		int32_t spare = ( 1 << wide ) - 2 - left;
		int32_t value = shares [ s ] + 1;

		if ( value < spare )
			out.low_first ( static_cast < uint32_t > ( value ), wide - 1 );
		else
			out.low_first ( static_cast < uint32_t > ( value < 1 << ( wide - 1 ) ? value : value + spare ), wide );

		left -= shares [ s ] < 0 ? 1 : shares [ s ];

	}

	out.close_forward ( into );

}

void tests::zstd_put_runs ( stock::list < uint8_t >& into, const zstd_run* runs, int32_t count, bool described ) {

	stock::zstd_frame* frame = stock::create < stock::zstd_frame > ( stock::memory_tag::TESTS );
	stock::zstd_field* fields [ 3 ] = { &frame->runs, &frame->offsets, &frame->matches };
	const uint8_t* nothing = nullptr;
	stock::list < int32_t > states [ 3 ];

	image::put8 ( into, static_cast < uint32_t > ( count ) );
	image::put8 ( into, described ? 0xa8 : 0 );

	for ( int32_t f = 0; f < 3; f++ ) {

		fields [ f ]->read ( 0, nothing, nothing );

		if ( described )
			zstd_put_shares ( into, fields [ f ]->usual, fields [ f ]->symbols, fields [ f ]->usual_bits );

		states [ f ].resize ( count );

		for ( int32_t i = count - 1; i >= 0; i-- ) {

			int32_t symbol = f == 0 ? runs [ i ].run : f == 1 ? runs [ i ].offset_code : runs [ i ].match - 3;

			for ( int32_t s = 0; s < 1 << fields [ f ]->usual_bits; s++ ) {

				const stock::zstd_state& one = fields [ f ]->states.states [ s ];
				int32_t rest = i + 1 < count ? states [ f ] [ i + 1 ] - one.base : 0;

				if ( one.symbol == symbol && rest >= 0 && rest < 1 << one.bits )
					states [ f ] [ i ] = s;

			}

		}

	}

	zstd_bit_list out;
	const int32_t order [ 3 ] = { 0, 2, 1 };

	for ( int32_t f = 0; f < 3; f++ )
		out.high_first ( static_cast < uint32_t > ( states [ f ] [ 0 ] ), fields [ f ]->usual_bits );

	for ( int32_t i = 0; i < count; i++ ) {

		out.high_first ( runs [ i ].offset_rest, runs [ i ].offset_code );

		for ( int32_t f : order ) {

			const stock::zstd_state& one = fields [ f ]->states.states [ states [ f ] [ i ] ];

			if ( i + 1 < count )
				out.high_first ( static_cast < uint32_t > ( states [ f ] [ i + 1 ] - one.base ), one.bits );

		}

	}

	out.close_backward ( into );
	stock::destroy ( frame );

}

void tests::zstd_put_letters ( stock::list < uint8_t >& into, const uint8_t* letters, int32_t count, bool four ) {

	const uint8_t codes [ 4 ] [ 2 ] = { { 1, 1 }, { 1, 2 }, { 0, 3 }, { 1, 3 } };
	stock::list < uint8_t > coded;
	stock::list < uint8_t > parts [ 4 ];
	int32_t part = four ? ( count + 3 ) / 4 : count;

	image::put8 ( coded, 130 );
	image::put8 ( coded, 0x32 );
	image::put8 ( coded, 0x10 );

	for ( int32_t p = 0; p < ( four ? 4 : 1 ); p++ ) {

		zstd_bit_list out;

		for ( int32_t i = part * p; i < stock::min ( part * ( p + 1 ), count ); i++ )
			out.high_first ( codes [ letters [ i ] ] [ 0 ], codes [ letters [ i ] ] [ 1 ] );

		out.close_backward ( parts [ p ] );

	}

	for ( int32_t p = 0; four && p < 3; p++ )
		image::put_le16 ( coded, static_cast < uint32_t > ( parts [ p ].count ( ) ) );

	for ( const stock::list < uint8_t >& one : parts )
		image::put_bytes ( coded, one.data ( ), one.count ( ) );

	uint32_t head = 2u | ( four ? 4u : 0u ) | static_cast < uint32_t > ( count ) << 4 | static_cast < uint32_t > ( coded.count ( ) ) << 14;

	image::put_le16 ( into, head & 0xffff );
	image::put8 ( into, head >> 16 );
	image::put_bytes ( into, coded.data ( ), coded.count ( ) );

}

void tests::zstd_block ( stock::list < uint8_t >& into, bool described ) {

	const uint8_t letters [ 12 ] = { 0, 1, 2, 3, 0, 0, 1, 3, 2, 0, 1, 0 };
	const zstd_run runs [ 3 ] = { { 4, 6, 2, 3 }, { 3, 5, 3, 0 }, { 1, 3, 2, 0 } };
	stock::list < uint8_t > body;

	zstd_put_letters ( body, letters, 12, described );
	zstd_put_runs ( body, runs, 3, described );
	zstd_put_frame ( into, 2, body, body.count ( ) );

}

bool tests::zstd_gives ( const stock::list < uint8_t >& file, const char* wanted, int32_t size ) {

	stock::list < uint8_t > out;

	return stock::zstd_unpack ( file.data ( ), file.count ( ), 1000, out ) && out.count ( ) == size && stock::bytes_equal ( out.data ( ), wanted, size );

}

void tests::xxhash_matches_its_known_sums ( check& report ) {

	const uint8_t letters [ ] = "Nobody inspects the spammish repetition";

	report.expect ( stock::xxhash_64 ( letters, 0 ) == 0xef46db3751d8e999ull, "nothing" );
	report.expect ( stock::xxhash_64 ( reinterpret_cast < const uint8_t* > ( "abc" ), 3 ) == 0x44bc2cf5ad770999ull, "three letters" );
	report.expect ( stock::xxhash_64 ( letters, 39 ) == 0xfbcea83c8a378bf1ull, "more than one round of four lanes" );

}

void tests::zstd_reads_stored_and_repeated_blocks ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > body;
	stock::list < uint8_t > out;

	image::put_bytes ( body, "lathe", 5 );
	image::put_le32 ( file, ZSTD_SKIP_MAGIC + 3 );
	image::put_le32 ( file, 4 );
	image::put_bytes ( file, "note", 4 );
	zstd_put_frame ( file, 0, body, 5 );
	report.expect ( zstd_gives ( file, "lathe", 5 ), "a note is passed over and stored bytes come out as they are" );
	body.clear ( );
	image::put8 ( body, 'e' );
	zstd_put_frame ( file, 1, body, 4 );
	report.expect ( zstd_gives ( file, "latheeeee", 9 ), "a second frame adds its byte four times" );
	report.expect ( !stock::zstd_unpack ( file.data ( ), file.count ( ), 8, out ) && out.empty ( ), "a file larger than the caller allows is refused" );

	const uint8_t summed [ 14 ] = { 0x28, 0xb5, 0x2f, 0xfd, 0x24, 1, 9, 0, 0, 'x', 0xb9, 0xb5, 0xc1, 0x5c };

	report.expect ( !stock::zstd_unpack ( summed, 14, 100, out ), "a wrong checksum is refused" );

}

void tests::zstd_reads_coded_letters_and_runs ( check& report ) {

	const uint8_t wanted [ 26 ] = { 0, 1, 2, 3, 0, 1, 2, 3, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 3, 3, 3, 3, 2, 0, 1, 0 };

	for ( int32_t described = 0; described < 2; described++ ) {

		stock::list < uint8_t > file;
		stock::list < uint8_t > out;

		zstd_block ( file, described == 1 );
		report.expect ( stock::zstd_unpack ( file.data ( ), file.count ( ), 1000, out ), described ? "four streams of letters and tables described in the file" : "one stream of letters and the usual tables" );
		report.expect ( out.count ( ) == 26 && stock::bytes_equal ( out.data ( ), wanted, 26 ), "letters and repeats come out in order" );

	}

}

void tests::zstd_repeats_recent_offsets ( check& report ) {

	stock::zstd_frame* frame = stock::create < stock::zstd_frame > ( stock::memory_tag::TESTS );

	report.same ( frame->offset ( 13, false ), 10, "a value above three is an offset of three less" );
	report.same ( frame->offset ( 2, false ), 1, "two is the offset before the last" );
	report.expect ( frame->recent [ 0 ] == 1 && frame->recent [ 1 ] == 10 && frame->recent [ 2 ] == 4, "which moves to the front" );
	report.same ( frame->offset ( 1, true ), 10, "with no letters before it, one means the second" );
	report.same ( frame->offset ( 3, true ), 9, "and three means one less than the first" );
	report.expect ( frame->recent [ 0 ] == 9 && frame->recent [ 1 ] == 10 && frame->recent [ 2 ] == 1, "in the order they were used" );
	stock::destroy ( frame );

}

void tests::zstd_survives_damage ( check& report ) {

	stock::list < uint8_t > good;
	stock::list < uint8_t > out;
	uint32_t state = 91;
	bool fine = true;

	zstd_block ( good, true );
	zstd_block ( good, false );

	for ( int32_t cut = 0; cut < good.count ( ); cut++ )
		fine = ( stock::zstd_unpack ( good.data ( ), cut, 1000, out ) || out.empty ( ) ) && fine;

	for ( int32_t round = 0; round < 20000; round++ ) {

		stock::list < uint8_t > broken = good;

		for ( uint32_t i = 0; i <= image_files_noise ( state ) % 4; i++ )
			broken [ static_cast < int32_t > ( image_files_noise ( state ) % static_cast < uint32_t > ( broken.count ( ) ) ) ] = static_cast < uint8_t > ( image_files_noise ( state ) );

		bool read = stock::zstd_unpack ( broken.data ( ), broken.count ( ), 1000, out );

		fine = ( read ? out.count ( ) <= 1000 : out.empty ( ) ) && fine;

	}

	report.expect ( fine, "a file cut anywhere or scrambled 20000 times never harms" );

}

void tests::zstd_tests ( suite& into ) {

	into.add ( "xxhash_matches_its_known_sums", xxhash_matches_its_known_sums );
	into.add ( "zstd_reads_stored_and_repeated_blocks", zstd_reads_stored_and_repeated_blocks );
	into.add ( "zstd_reads_coded_letters_and_runs", zstd_reads_coded_letters_and_runs );
	into.add ( "zstd_repeats_recent_offsets", zstd_repeats_recent_offsets );
	into.add ( "zstd_survives_damage", zstd_survives_damage );

}