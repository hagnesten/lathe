#include "image/basis/basis.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

uint32_t image::basis_bits::take ( int32_t count ) {

	uint32_t made = 0;

	for ( int32_t i = 0; i < count; i++, at++ )
		if ( at < size * 8 )
			made |= static_cast < uint32_t > ( ( data [ at >> 3 ] >> ( at & 7 ) ) & 1 ) << i;

	return made;

}

uint32_t image::basis_bits::take_long ( int32_t bits ) {

	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 32; shift += bits ) {

		uint32_t part = take ( bits + 1 );

		made |= ( part & ( ( 1u << bits ) - 1u ) ) << shift;

		if ( ( part >> bits ) == 0 )
			break;

	}

	return made;

}

bool image::basis_bits::spent ( ) const {

	return at > size * 8;

}

int32_t image::basis_codes::take ( basis_bits& from ) const {

	int32_t code = 0;
	int32_t first = 0;
	int32_t before = 0;

	for ( int32_t length = 1; length <= BASIS_CODE_MOST; length++ ) {

		code |= static_cast < int32_t > ( from.take ( 1 ) );

		if ( code - first < counts [ length ] )
			return symbols [ before + code - first ];

		before += counts [ length ];
		first = ( first + counts [ length ] ) << 1;
		code <<= 1;

	}

	return -1;

}

void image::basis_recent::add ( int32_t value ) {

	if ( held.empty ( ) )
		return;

	held [ next ] = value;
	next = next + 1 == held.count ( ) ? held.count ( ) / 2 : next + 1;

}

int32_t image::basis_recent::use ( int32_t at ) {

	int32_t value = held [ at ];

	if ( at > 0 )
		stock::swap ( held [ at / 2 ], held [ at ] );

	return value;

}

bool image::basis_codes_make ( const stock::list < uint8_t >& lengths, basis_codes& out ) {

	int32_t left = 1;

	out = basis_codes ( );

	for ( uint8_t one : lengths )
		out.counts [ one ]++;

	out.counts [ 0 ] = 0;

	for ( int32_t length = 1; length <= BASIS_CODE_MOST; length++ ) {

		left = left * 2 - out.counts [ length ];

		if ( left < 0 )
			return false;

		for ( int32_t i = 0; i < lengths.count ( ); i++ )
			if ( lengths [ i ] == length )
				out.symbols.push ( static_cast < uint16_t > ( i ) );

	}

	return !out.symbols.empty ( );

}

bool image::basis_codes_read ( basis_bits& from, basis_codes& out ) {

	constexpr uint8_t order [ BASIS_LENGTH_CODES ] = { 17, 18, 19, 20, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15, 16 };
	int32_t count = static_cast < int32_t > ( from.take ( 14 ) );
	stock::list < uint8_t > lengths;
	basis_codes small;

	out = basis_codes ( );

	if ( count == 0 )
		return !from.spent ( );

	int32_t given = static_cast < int32_t > ( from.take ( 5 ) );

	if ( given == 0 || given > BASIS_LENGTH_CODES )
		return false;

	lengths.fill ( BASIS_LENGTH_CODES, 0 );

	for ( int32_t i = 0; i < given; i++ )
		lengths [ order [ i ] ] = static_cast < uint8_t > ( from.take ( 3 ) );

	if ( !basis_codes_make ( lengths, small ) )
		return false;

	lengths.clear ( );

	while ( lengths.count ( ) < count ) {

		int32_t symbol = small.take ( from );
		int32_t times = 1;
		uint8_t length = static_cast < uint8_t > ( symbol );

		if ( symbol < 0 || from.spent ( ) )
			return false;

		if ( symbol > BASIS_CODE_MOST ) {

			bool wide = symbol == 18 || symbol == 20;
			bool same = symbol >= 19;

			if ( same && ( lengths.empty ( ) || lengths.back ( ) == 0 ) )
				return false;

			length = same ? lengths.back ( ) : static_cast < uint8_t > ( 0 );
			times = static_cast < int32_t > ( from.take ( wide ? 7 : same ? 2 : 3 ) ) + ( symbol == 18 ? 11 : symbol == 20 ? 7 : 3 );

		}

		if ( times > count - lengths.count ( ) )
			return false;

		for ( int32_t i = 0; i < times; i++ )
			lengths.push ( length );

	}

	return basis_codes_make ( lengths, out );

}

bool image::basis_ends_read ( const uint8_t* data, int64_t size, int32_t count, basis_books& out ) {

	basis_bits from = { data, size };
	basis_codes shifts [ 3 ];
	basis_codes tables;
	basis_end last = { { 16, 16, 16 }, 0 };

	for ( basis_codes& one : shifts )
		if ( !basis_codes_read ( from, one ) )
			return false;

	if ( !basis_codes_read ( from, tables ) )
		return false;

	bool gray = from.take ( 1 ) != 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t step = tables.take ( from );

		if ( step < 0 )
			return false;

		last.table = static_cast < uint8_t > ( ( last.table + step ) & 7 );

		for ( int32_t c = 0; c < ( gray ? 1 : 3 ); c++ ) {

			step = shifts [ last.color [ c ] < 10 ? 0 : last.color [ c ] < 22 ? 1 : 2 ].take ( from );

			if ( step < 0 )
				return false;

			last.color [ c ] = static_cast < uint8_t > ( ( last.color [ c ] + step ) & 31 );

		}

		if ( gray )
			last.color [ 1 ] = last.color [ 2 ] = last.color [ 0 ];

		if ( from.spent ( ) )
			return false;

		out.ends.push ( last );

	}

	return true;

}

bool image::basis_picks_read ( const uint8_t* data, int64_t size, int32_t count, basis_books& out ) {

	basis_bits from = { data, size };
	basis_codes steps;
	uint32_t last = 0;

	if ( from.take ( 2 ) != 0 )
		return false;

	bool plain = from.take ( 1 ) != 0;

	if ( !plain && !basis_codes_read ( from, steps ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t made = 0;

		for ( int32_t row = 0; row < 4; row++ ) {

			int32_t part = plain || i == 0 ? static_cast < int32_t > ( from.take ( 8 ) ) : steps.take ( from );

			if ( part < 0 || part > 255 )
				return false;

			made |= static_cast < uint32_t > ( part ) << ( row * 8 );

		}

		last = plain || i == 0 ? made : last ^ made;

		if ( from.spent ( ) )
			return false;

		out.picks.push ( last );

	}

	return true;

}

bool image::basis_tables_read ( const uint8_t* data, int64_t size, basis_books& out ) {

	basis_bits from = { data, size };

	if ( !basis_codes_read ( from, out.guesses ) || !basis_codes_read ( from, out.steps ) || !basis_codes_read ( from, out.chosen ) || !basis_codes_read ( from, out.runs ) )
		return false;

	out.recent = static_cast < int32_t > ( from.take ( 13 ) );

	return !from.spent ( );

}

void image::basis_block ( const basis_end& ends, uint32_t picks, uint8_t* rgb ) {

	constexpr uint8_t steps [ 8 ] [ 2 ] = { { 2, 8 }, { 5, 17 }, { 9, 29 }, { 13, 42 }, { 18, 60 }, { 24, 80 }, { 33, 106 }, { 47, 183 } };

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t pick = ( picks >> ( i * 2 ) ) & 3;
		int32_t step = steps [ ends.table ] [ pick == 0 || pick == 3 ? 1 : 0 ];

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t base = ends.color [ c ] << 3 | ends.color [ c ] >> 2;

			rgb [ i * 3 + c ] = static_cast < uint8_t > ( stock::clamp ( pick < 2 ? base - step : base + step, 0, 255 ) );

		}

	}

}

bool image::basis_slice ( const uint8_t* data, int64_t size, const basis_books& books, bool alpha, bool moving, basis_before& before, picture& into ) {

	basis_bits from = { data, size };
	int32_t across = ( into.width + 3 ) / 4;
	int32_t down = ( into.height + 3 ) / 4;
	int32_t channels = into.channels ( );
	stock::list < int32_t > above;
	stock::list < uint8_t > guessed;
	basis_recent recent;
	int32_t last_guess = 0;
	int32_t guess_again = 0;
	int32_t pick_again = 0;
	int32_t last_end = 0;

	if ( moving && before.ends.count ( ) != across * down )
		return false;

	if ( !moving ) {

		before.ends.fill ( across * down, 0 );
		before.picks.fill ( across * down, 0 );

	}

	above.fill ( across, 0 );
	guessed.fill ( across + 1, 0 );
	recent.held.fill ( books.recent, 0 );
	recent.next = books.recent / 2;

	for ( int32_t y = 0; y < down; y++ ) {

		int32_t corner = 0;
		int32_t left = 0;

		for ( int32_t x = 0; x < across; x++ ) {

			if ( ( ( x | y ) & 1 ) == 0 ) {

				int32_t symbol = guess_again > 0 ? last_guess : books.guesses.take ( from );

				guess_again -= guess_again > 0 ? 1 : 0;

				if ( symbol == BASIS_AGAIN ) {

					uint32_t times = from.take_long ( 4 );

					if ( times > PICTURE_MOST_PIXELS )
						return false;

					guess_again = static_cast < int32_t > ( times ) + BASIS_RUN_LEAST - 1;
					symbol = last_guess;

				}

				if ( symbol < 0 || symbol > BASIS_AGAIN )
					return false;

				last_guess = symbol;
				guessed [ x ] = static_cast < uint8_t > ( symbol );
				guessed [ x + 1 ] = static_cast < uint8_t > ( symbol >> 2 );

			}

			int32_t guess = ( guessed [ x ] >> ( ( y & 1 ) * 4 ) ) & 3;
			int32_t block = y * across + x;
			int32_t end = left;
			bool stays = moving && guess == 2;

			if ( ( guess == 0 && x == 0 ) || ( guess == 1 && y == 0 ) || ( guess == 2 && !moving && ( x == 0 || y == 0 ) ) )
				return false;

			if ( guess == 1 )
				end = above [ x ];

			if ( guess == 2 )
				end = stays ? before.ends [ block ] : corner;

			if ( guess == 3 ) {

				int32_t step = books.steps.take ( from );

				if ( step < 0 )
					return false;

				end = last_end + step;
				end -= end >= books.ends.count ( ) ? books.ends.count ( ) : 0;

			}

			int32_t pick = books.picks.count ( );

			if ( stays ) {

				pick = before.picks [ block ];

			} else if ( pick_again > 0 ) {

				pick_again--;

			} else {

				pick = books.chosen.take ( from );

				if ( pick == books.picks.count ( ) + books.recent ) {

					int32_t times = books.runs.take ( from );

					if ( times < 0 || times > BASIS_RUN_LONG )
						return false;

					if ( times == BASIS_RUN_LONG ) {

						uint32_t more = from.take_long ( 7 );

						if ( more > PICTURE_MOST_PIXELS )
							return false;

						times = static_cast < int32_t > ( more );

					}

					pick_again = times + BASIS_RUN_LEAST - 1;
					pick = books.picks.count ( );

				}

			}

			if ( pick < 0 || pick >= books.picks.count ( ) + books.recent || end >= books.ends.count ( ) || from.spent ( ) )
				return false;

			if ( pick >= books.picks.count ( ) )
				pick = recent.use ( pick - books.picks.count ( ) );
			else if ( !stays )
				recent.add ( pick );

			uint8_t rgb [ 48 ];

			before.ends [ block ] = end;
			before.picks [ block ] = pick;
			basis_block ( books.ends [ end ], books.picks [ pick ], rgb );
			corner = above [ x ];
			above [ x ] = end;
			left = end;
			last_end = end;

			for ( int32_t i = 0; i < 16; i++ ) {

				int32_t column = x * 4 + ( i & 3 );
				int32_t row = y * 4 + ( i >> 2 );

				if ( column >= into.width || row >= into.height )
					continue;

				uint8_t* out = into.row ( row ) + static_cast < int64_t > ( column ) * channels;

				if ( alpha )
					out [ 3 ] = rgb [ i * 3 + 1 ];
				else
					for ( int32_t c = 0; c < 3; c++ )
						out [ c ] = rgb [ i * 3 + c ];

			}

		}

	}

	return true;

}

image::status image::basis_open ( const uint8_t* shared, int64_t shared_size, int64_t images, basis_books& books ) {

	if ( shared_size < BASIS_HEADER + BASIS_IMAGE )
		return status::TRUNCATED;

	int32_t ends = stock::read_le16 ( shared );
	int32_t picks = stock::read_le16 ( shared + 2 );
	int64_t lengths [ 3 ];
	int64_t total = stock::read_le32 ( shared + 16 );

	for ( int32_t i = 0; i < 3; i++ ) {

		lengths [ i ] = stock::read_le32 ( shared + 4 + i * 4 );
		total += lengths [ i ];

	}

	if ( images < 1 || images > shared_size / BASIS_IMAGE || total > shared_size - BASIS_HEADER - images * BASIS_IMAGE )
		return status::TRUNCATED;

	const uint8_t* at = shared + BASIS_HEADER + images * BASIS_IMAGE;

	books = basis_books ( );

	if ( ends == 0 || picks == 0 || !basis_ends_read ( at, lengths [ 0 ], ends, books ) || !basis_picks_read ( at + lengths [ 0 ], lengths [ 1 ], picks, books ) || !basis_tables_read ( at + lengths [ 0 ] + lengths [ 1 ], lengths [ 2 ], books ) )
		return status::BAD_DATA;

	return status::OK;

}

image::status image::basis_image ( const uint8_t* told, const uint8_t* level, int64_t level_size, const basis_books& books, basis_before before [ 2 ], int32_t width, int32_t height, picture& into ) {

	int64_t starts [ 2 ] = { stock::read_le32 ( told + 4 ), stock::read_le32 ( told + 12 ) };
	int64_t sizes [ 2 ] = { stock::read_le32 ( told + 8 ), stock::read_le32 ( told + 16 ) };
	bool moving = ( stock::read_le32 ( told ) & BASIS_MOVING ) != 0;

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	for ( int32_t i = 0; i < 2; i++ )
		if ( starts [ i ] > level_size || sizes [ i ] > level_size - starts [ i ] )
			return status::TRUNCATED;

	if ( sizes [ 0 ] == 0 )
		return status::BAD_DATA;

	if ( !into.create ( width, height, sizes [ 1 ] > 0 ? layout::RGBA8 : layout::RGB8 ) )
		return status::NO_MEMORY;

	if ( basis_slice ( level + starts [ 0 ], sizes [ 0 ], books, false, moving, before [ 0 ], into ) && ( sizes [ 1 ] == 0 || basis_slice ( level + starts [ 1 ], sizes [ 1 ], books, true, moving, before [ 1 ], into ) ) )
		return status::OK;

	into.reset ( );

	return status::BAD_DATA;

}