#include "films/coding/pressing/pressing.h"
#include "jobs/loops/loops.h"
#include "stock/codecs/varint/varint.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int32_t films::press_set ( int32_t plane ) {

	return plane == 0 ? 0 : plane == FRAME_ALPHA ? 2 : 1;

}

int32_t films::press_across ( int32_t side ) {

	return ( side + PRESSING_TILE - 1 ) / PRESSING_TILE;

}

int32_t films::press_count ( const frame_shape& shape ) {

	return press_across ( shape.width ) * press_across ( shape.height );

}

films::press_tile films::press_tile_at ( const frame_shape& shape, int32_t plane, int32_t across, int32_t down ) {

	press_tile made;
	int32_t width = 0;
	int32_t height = 0;
	bool color = plane == 1 || plane == 2;
	int32_t wide = color && shape.chroma != frame_chroma::FULL ? PRESSING_TILE / 2 : PRESSING_TILE;
	int32_t tall = color && shape.chroma == frame_chroma::HALF ? PRESSING_TILE / 2 : PRESSING_TILE;

	frame_plane_size ( shape, plane, width, height );
	made.x = across * wide;
	made.y = down * tall;
	made.width = stock::clamp ( width - made.x, 0, wide );
	made.height = stock::clamp ( height - made.y, 0, tall );

	return made;

}

void films::press_block_read ( const frame_plane& from, int32_t x, int32_t y, uint8_t* out ) {

	for ( int32_t row = 0; row < WAVES_SIDE; row++ ) {

		const uint8_t* line = from.bytes.data ( ) + static_cast < int64_t > ( stock::min ( y + row, from.height - 1 ) ) * from.width;

		for ( int32_t i = 0; i < WAVES_SIDE; i++ )
			out [ row * WAVES_SIDE + i ] = line [ stock::min ( x + i, from.width - 1 ) ];

	}

}

void films::press_tile_split ( const frame& from, int32_t across, int32_t down, const int32_t ( &steps ) [ TOKENS_SETS ] [ WAVES_BLOCK ], token_list& out ) {

	for ( int32_t p = 0; p < FRAME_PLANES; p++ ) {

		press_tile tile = press_tile_at ( from.shape, p, across, down );
		int32_t set = press_set ( p );
		int32_t last = 0;

		if ( p == FRAME_ALPHA && from.opaque )
			continue;

		for ( int32_t y = 0; y < tile.height; y += WAVES_SIDE ) {

			for ( int32_t x = 0; x < tile.width; x += WAVES_SIDE ) {

				uint8_t block [ WAVES_BLOCK ];
				int32_t values [ WAVES_BLOCK ];
				int32_t run = 0;

				press_block_read ( from.planes [ p ], tile.x + x, tile.y + y, block );
				waves_apart ( block, WAVES_SIDE, values );

				for ( int32_t i = 0; i < WAVES_BLOCK; i++ ) {

					int32_t spot = waves_order [ i ];
					int32_t step = steps [ set ] [ spot ];
					int32_t size = stock::abs ( values [ spot ] );
					int32_t kept = ( size + ( i == 0 ? step / 2 : stock::to_int32 ( step * PRESSING_DEAD ) ) ) / step;

					kept = stock::min ( kept, WAVES_MOST / step );
					kept = values [ spot ] < 0 ? -kept : kept;

					if ( i == 0 ) {

						int32_t bits = token_size ( kept - last );

						token_put ( out, set * TOKENS_EACH, bits, kept - last, bits );
						last = kept;
						continue;

					}

					if ( kept == 0 ) {

						run++;
						continue;

					}

					for ( ; run > 15; run -= 16 )
						token_put ( out, set * TOKENS_EACH + token_near ( i - run ), TOKENS_FAR, 0, 0 );

					int32_t bits = token_size ( kept );

					token_put ( out, set * TOKENS_EACH + token_near ( i - run ), run << 4 | bits, kept, bits );
					run = 0;

				}

				if ( run > 0 )
					token_put ( out, set * TOKENS_EACH + token_near ( WAVES_BLOCK - run ), TOKENS_END, 0, 0 );

			}

		}

	}

	token_flush ( out );

}

int64_t films::press_frames ( const stock::list < const frame* >& from, int32_t quality, jobs::pool& on, stock::list < uint8_t >& out ) {

	int32_t steps [ TOKENS_SETS ] [ WAVES_BLOCK ];
	const frame& last = *from.back ( );
	stock::list < press_piece > pieces;
	stock::list < const frame* > owners;
	stock::list < token_list > tiles;
	stock::list < stock::list < uint8_t > > packed;
	token_counts counts;
	token_shares shares;

	for ( const frame* one : from ) {

		int32_t across = press_across ( one->shape.width );

		for ( int32_t i = 0; i < press_count ( one->shape ); i++ ) {

			pieces.push ( press_piece { .across = i % across, .down = i / across } );
			owners.push ( one );

		}

	}

	waves_steps ( 0, quality, steps [ 0 ] );
	waves_steps ( 1, quality, steps [ 1 ] );
	waves_steps ( 0, stock::min ( quality + 10, 100 ), steps [ 2 ] );
	tiles.resize ( pieces.count ( ) );
	packed.resize ( pieces.count ( ) );

	jobs::parallel_for ( on, pieces.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int32_t i = static_cast < int32_t > ( part.begin ); i < part.end; i++ )
			press_tile_split ( *owners [ i ], pieces [ i ].across, pieces [ i ].down, steps, tiles [ i ] );

	} );

	for ( const token_list& one : tiles )
		token_count ( one, counts );

	token_share ( counts, shares );

	jobs::parallel_for ( on, pieces.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int32_t i = static_cast < int32_t > ( part.begin ); i < part.end; i++ )
			token_pack ( tiles [ i ], shares, packed [ i ] );

	} );

	out.push ( static_cast < uint8_t > ( stock::clamp ( quality, 1, 100 ) ) );
	out.push ( last.shape.alpha && last.opaque ? PRESSING_OPAQUE : 0 );
	token_shares_write ( shares, out );

	for ( const stock::list < uint8_t >& one : packed )
		stock::varint_put ( out, static_cast < uint32_t > ( one.count ( ) ) );

	int64_t head = out.count ( );

	for ( const stock::list < uint8_t >& one : packed )
		out.add ( one.data ( ), one.count ( ) );

	return head;

}

void films::press_frame ( const frame& from, int32_t quality, jobs::pool& on, stock::list < uint8_t >& out ) {

	stock::list < const frame* > only;

	only.push ( &from );
	press_frames ( only, quality, on, out );

}

bool films::press_block_join ( token_reader& from, int32_t set, const int32_t* steps, int32_t& last, uint8_t* to, int64_t stride ) {

	int32_t values [ WAVES_BLOCK ];
	int32_t bits = token_take ( from, set * TOKENS_EACH );
	bool flat = true;

	if ( bits > TOKENS_BITS_MOST )
		return false;

	last = stock::clamp ( last + token_value ( from, bits ), -WAVES_MOST, WAVES_MOST );

	int32_t first = stock::clamp ( last * steps [ 0 ], -WAVES_MOST, WAVES_MOST );

	for ( int32_t i = 1; i < WAVES_BLOCK; i++ ) {

		int32_t symbol = token_take ( from, set * TOKENS_EACH + token_near ( i ) );

		if ( symbol == TOKENS_END )
			break;

		int32_t size = symbol & 15;

		i += symbol >> 4;

		if ( i >= WAVES_BLOCK || size >= TOKENS_BITS_MOST || ( size == 0 && symbol != TOKENS_FAR ) )
			return false;

		if ( size == 0 )
			continue;

		if ( flat )
			stock::bytes_zero ( values, sizeof ( values ) );

		int32_t spot = waves_order [ i ];

		values [ spot ] = stock::clamp ( token_value ( from, size ) * steps [ spot ], -WAVES_MOST, WAVES_MOST );
		flat = false;

	}

	if ( flat ) {

		waves_flat ( first, to, stride );
		return !from.bad;

	}

	values [ 0 ] = first;
	waves_together ( values, to, stride );

	return !from.bad;

}

bool films::press_tile_join ( const press_scratch& by, const uint8_t* bytes, const press_piece& one, const frame_shape& shape, int32_t left, int32_t top, frame& into ) {

	token_reader from;

	if ( !token_open ( from, by.tables, bytes + one.at, one.size ) )
		return false;

	for ( int32_t p = 0; p < FRAME_PLANES; p++ ) {

		press_tile tile = press_tile_at ( shape, p, one.across, one.down );
		press_tile corner = press_tile_at ( shape, p, left, top );
		frame_plane& plane = into.planes [ p ];
		int32_t set = press_set ( p );
		int32_t last = 0;

		if ( p == FRAME_ALPHA && into.opaque )
			continue;

		for ( int32_t y = 0; y < tile.height; y += WAVES_SIDE ) {

			for ( int32_t x = 0; x < tile.width; x += WAVES_SIDE ) {

				uint8_t* to = plane.bytes.data ( ) + static_cast < int64_t > ( tile.y - corner.y + y ) * plane.width + tile.x - corner.x + x;
				int32_t wide = stock::min ( tile.width - x, WAVES_SIDE );
				int32_t tall = stock::min ( tile.height - y, WAVES_SIDE );

				if ( wide == WAVES_SIDE && tall == WAVES_SIDE ) {

					if ( !press_block_join ( from, set, by.steps [ set ], last, to, plane.width ) )
						return false;

					continue;

				}

				uint8_t block [ WAVES_BLOCK ];

				if ( !press_block_join ( from, set, by.steps [ set ], last, block, WAVES_SIDE ) )
					return false;

				for ( int32_t row = 0; row < tall; row++ )
					stock::bytes_copy ( to + static_cast < int64_t > ( row ) * plane.width, block + row * WAVES_SIDE, wide );

			}

		}

	}

	return token_closed ( from );

}

bool films::press_pieces_join ( const press_scratch& by, const uint8_t* bytes, const stock::list < press_piece >& pieces, const frame_shape& shape, int32_t left, int32_t top, jobs::pool& on, frame& into ) {

	stock::atomic < int32_t > damaged;

	jobs::parallel_for ( on, pieces.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int32_t i = static_cast < int32_t > ( part.begin ); i < part.end; i++ )
			if ( !press_tile_join ( by, bytes, pieces [ i ], shape, left, top, into ) )
				damaged.store ( 1 );

	} );

	return damaged.load ( ) == 0;

}

bool films::press_head_read ( const uint8_t* bytes, int64_t size, int32_t tiles, press_scratch& by, bool& opaque, int64_t& head ) {

	const uint8_t* at = bytes + PRESSING_HEAD;
	const uint8_t* end = bytes + size;

	if ( size < PRESSING_HEAD || bytes [ 0 ] < 1 || bytes [ 0 ] > 100 || !token_shares_read ( at, end, by.tables ) )
		return false;

	opaque = ( bytes [ 1 ] & PRESSING_OPAQUE ) != 0;
	waves_steps ( 0, bytes [ 0 ], by.steps [ 0 ] );
	waves_steps ( 1, bytes [ 0 ], by.steps [ 1 ] );
	waves_steps ( 0, stock::min ( bytes [ 0 ] + 10, 100 ), by.steps [ 2 ] );
	by.places.clear ( );
	by.places.push ( 0 );

	for ( int32_t i = 0; i < tiles; i++ ) {

		uint32_t one = 0;

		if ( !stock::varint_take ( at, end, one ) )
			return false;

		by.places.push ( by.places.back ( ) + one );

	}

	head = at - bytes;

	return true;

}

bool films::unpress_frame ( const uint8_t* bytes, int64_t size, press_scratch& by, jobs::pool& on, frame& into, stock::text& why ) {

	int32_t across = press_across ( into.shape.width );
	int32_t count = press_count ( into.shape );
	int64_t head = 0;
	bool opaque = false;

	why = stock::text ( "a frame is damaged" );

	if ( !press_head_read ( bytes, size, count, by, opaque, head ) || by.places.back ( ) != size - head )
		return false;

	into.opaque = !into.shape.alpha || opaque;
	by.pieces.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		by.pieces.push ( press_piece { i % across, i / across, head + by.places [ i ], by.places [ i + 1 ] - by.places [ i ] } );

	if ( !press_pieces_join ( by, bytes, by.pieces, into.shape, 0, 0, on, into ) )
		return false;

	why = stock::text ( );

	return true;

}