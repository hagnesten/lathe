#include "tests/squeezing_tests/squeezing_tests.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/pressing/pressing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::squeezing_sample ( int32_t kind, int32_t size, stock::list < uint8_t >& out ) {

	stock::random_state random = stock::random_seeded ( static_cast < uint32_t > ( kind + 1 ) );
	stock::writer words;

	out.clear ( );

	while ( kind == 3 && words.size ( ) < size )
		words.add ( "position " ).number ( static_cast < int64_t > ( stock::random_next ( random ) % 1000 ) ).add ( " name \"crate_" ).number ( static_cast < int64_t > ( stock::random_next ( random ) % 50 ) ).add ( "\"\n" );

	for ( int32_t i = 0; i < size; i++ ) {

		int32_t value = 0;

		switch ( kind ) {

			case 0: value = 0; break;
			case 1: value = static_cast < int32_t > ( stock::random_next ( random ) ); break;
			case 2: value = i / 4 % 256 * ( i % 4 != 3 ) + 255 * ( i % 4 == 3 ); break;
			case 3: value = words.get ( ) [ i ]; break;
			case 4: value = static_cast < int32_t > ( stock::random_next ( random ) % 6 ); break;
			case 5: value = i % 12 < 4 ? i / 12 >> ( i % 4 * 8 ) : static_cast < int32_t > ( 100.0f * stock::sin ( static_cast < float > ( i ) * 0.01f ) ); break;
			default: value = i < ( size + 1 ) / 2 ? static_cast < int32_t > ( stock::random_next ( random ) ) : out [ i - ( size + 1 ) / 2 ];

		}

		out.push ( static_cast < uint8_t > ( value ) );

	}

}

void tests::squeezing_gives_back_what_it_took ( check& report ) {

	const int32_t sizes [ 7 ] = { 1, 2, 3, 17, 4096, 100003, PRESS_BLOCK_MOST + 5 };

	for ( int32_t kind = 0; kind < SQUEEZING_KINDS; kind++ ) {

		for ( int32_t size : sizes ) {

			stock::list < uint8_t > raw;
			stock::list < uint8_t > packed;
			stock::list < uint8_t > again;

			squeezing_sample ( kind, size, raw );
			stock::press_all ( raw.data ( ), raw.count ( ), packed );
			report.expect ( packed.count ( ) <= size + 8, "nothing grows by more than its heads" );
			report.expect ( stock::unpress_all ( packed.data ( ), packed.count ( ), size, again ) && again.count ( ) == size && stock::bytes_equal ( raw.data ( ), again.data ( ), size ), "every byte comes back" );
			report.expect ( !stock::unpress_all ( packed.data ( ), packed.count ( ), size + 1, again ) && !stock::unpress_all ( packed.data ( ), packed.count ( ) - 1, size, again ), "another length is refused" );

		}

	}

	stock::list < uint8_t > empty;

	report.expect ( stock::unpress_all ( nullptr, 0, 0, empty ) && empty.empty ( ), "nothing gives nothing" );

}

void tests::squeezing_reads_a_block_written_by_hand ( check& report ) {

	const uint8_t block [ ] = { 0, 4, 0, 'a', 'b', 'c', '!', 2, 0, 3, 0, 2, 0, 3, 0, 2, 0, 5, 1 };
	stock::list < stock::press_room > room;
	uint8_t out [ 13 ] = { };

	room.resize ( 1 );
	report.expect ( stock::unpress_block ( block, sizeof ( block ), out, 13, room [ 0 ] ) && stock::bytes_equal ( out, "abcabcabcccc!", 13 ), "three letters, six from three back, three from the place before that, which begins as one back, and a letter" );

}

void tests::squeezing_makes_game_files_small ( check& report ) {

	int64_t total = 0;
	int64_t deflated = 0;

	for ( int32_t kind = 2; kind < 6; kind++ ) {

		stock::list < uint8_t > raw;
		stock::list < uint8_t > packed;
		stock::list < uint8_t > other;

		squeezing_sample ( kind, 400000, raw );
		stock::press_all ( raw.data ( ), raw.count ( ), packed );
		stock::deflate ( raw.data ( ), raw.count ( ), other );
		total += packed.count ( );
		deflated += other.count ( );

	}

	report.expect ( total * 100 < deflated * 95, "pictures, text, tables and numbers take less room than deflate leaves them" );

}

void tests::squeezing_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 9 );

	for ( int32_t round = 0; round < SQUEEZING_ROUNDS; round++ ) {

		stock::list < uint8_t > raw;
		stock::list < uint8_t > packed;
		stock::list < uint8_t > again;

		squeezing_sample ( round % SQUEEZING_KINDS, 3000, raw );
		stock::press_all ( raw.data ( ), raw.count ( ), packed );

		if ( round % 4 == 0 )
			packed.cut ( static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( packed.count ( ) ) ) );

		for ( int32_t i = 0; i < round % 6 && !packed.empty ( ); i++ )
			packed [ static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( stock::min ( packed.count ( ), round % 2 ? 60 : packed.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		if ( stock::unpress_all ( packed.data ( ), packed.count ( ), 3000, again ) )
			report.same ( again.count ( ), 3000, "a damaged block that still reads gives its length" );

	}

}

void tests::squeezing_tests ( suite& into ) {

	into.add ( "squeezing_gives_back_what_it_took", squeezing_gives_back_what_it_took );
	into.add ( "squeezing_reads_a_block_written_by_hand", squeezing_reads_a_block_written_by_hand );
	into.add ( "squeezing_makes_game_files_small", squeezing_makes_game_files_small );
	into.add ( "squeezing_survives_damage", squeezing_survives_damage );

}