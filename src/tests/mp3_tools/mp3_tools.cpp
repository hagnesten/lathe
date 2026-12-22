#include "tests/mp3_tools/mp3_tools.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void tests::mp3_put_side ( bit_writer& into, const mp3_plan& plan, int32_t back ) {

	int32_t channels = plan.mode == MP3_MONO ? 1 : 2;

	bits_put ( into, static_cast < uint64_t > ( back ), plan.halved ? 8 : 9 );
	bits_put ( into, 0, plan.halved ? channels : channels == 1 ? 5 : 3 );
	bits_put ( into, 0, plan.halved ? 0 : 4 * channels );

	for ( int32_t g = 0; g < ( plan.halved ? 1 : 2 ); g++ ) {

		for ( int32_t c = 0; c < channels; c++ ) {

			const mp3_note& note = plan.notes [ c ];

			bits_put ( into, static_cast < uint64_t > ( mp3_note_bits ( plan, note ) ), 12 );
			bits_put ( into, 0, 9 );
			bits_put ( into, static_cast < uint64_t > ( note.gain ), 8 );
			bits_put ( into, static_cast < uint64_t > ( note.packing ), plan.halved ? 9 : 4 );
			bits_put ( into, note.block > 0 ? 1 : 0, 1 );
			bits_put ( into, static_cast < uint64_t > ( note.block ), note.block > 0 ? 2 : 0 );
			bits_put ( into, 0, note.block > 0 ? 20 : 22 );
			bits_put ( into, 0, plan.halved ? 1 : 2 );
			bits_put ( into, 1, 1 );

		}

	}

}

void tests::mp3_put_note ( bit_writer& into, const mp3_plan& plan, const mp3_note& note ) {

	if ( !plan.halved && note.packing == 15 )
		for ( int32_t band = 0; band < 21; band++ )
			bits_put ( into, static_cast < uint64_t > ( note.scale ), band < 11 ? 4 : 3 );

	if ( note.line < 0 )
		return;

	for ( int32_t i = 0; i < note.line / 4; i++ )
		bits_put ( into, 15, 4 );

	bits_put ( into, 15u ^ 8u >> note.line % 4, 4 );
	bits_put ( into, note.negative ? 1 : 0, 1 );

}

int32_t tests::mp3_note_bits ( const mp3_plan& plan, const mp3_note& note ) {

	return ( !plan.halved && note.packing == 15 ? 11 * 4 + 10 * 3 : 0 ) + ( note.line < 0 ? 0 : note.line / 4 * 4 + 5 );

}

void tests::mp3_build ( const mp3_plan& plan, stock::list < uint8_t >& out ) {

	const uint8_t head [ 4 ] = { 0xff, static_cast < uint8_t > ( plan.halved ? 0xf3 : 0xfb ), static_cast < uint8_t > ( plan.halved ? 0x80 : 0x90 ), static_cast < uint8_t > ( plan.mode << 6 | plan.joint << 4 ) };
	int32_t channels = plan.mode == MP3_MONO ? 1 : 2;
	int32_t size = plan.halved ? 208 : 417;
	int32_t front = 4 + ( plan.halved ? ( channels == 1 ? 9 : 17 ) : ( channels == 1 ? 17 : 32 ) );
	int32_t room = size - front;
	int32_t used = 0;
	bit_writer body;
	stock::list < uint8_t > whole;
	stock::list < int32_t > backs;

	for ( int32_t g = 0; g < ( plan.halved ? 1 : 2 ); g++ )
		for ( int32_t c = 0; c < channels; c++ )
			mp3_put_note ( body, plan, plan.notes [ c ] );

	bits_put ( body, 0, 7 );
	whole.resize ( room * plan.frames );
	stock::bytes_zero ( whole.data ( ), whole.count ( ) );

	for ( int32_t i = 0; i < plan.frames; i++ ) {

		int32_t start = plan.reserved ? stock::max ( used, i * room - ( plan.halved ? 255 : 511 ) ) : i * room;

		stock::bytes_copy ( whole.data ( ) + start, body.bytes.data ( ), body.bytes.count ( ) );
		backs.push ( i * room - start );
		used = start + body.bytes.count ( );

	}

	out.clear ( );

	for ( int32_t i = 0; i < plan.frames; i++ ) {

		bit_writer side;

		mp3_put_side ( side, plan, backs [ i ] );
		bits_put ( side, 0, 7 );
		out.add ( head, 4 );
		out.add ( side.bytes.data ( ), front - 4 );
		out.add ( whole.data ( ) + i * room, room );

	}

}