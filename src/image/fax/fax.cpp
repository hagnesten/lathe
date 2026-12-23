#include "image/fax/fax.h"
#include "stock/essentials/basics/basics.h"

const image::fax_code image::fax_white [ FAX_RUNS ] = {

	{ 0x35, 8 }, { 0x7, 6 }, { 0x7, 4 }, { 0x8, 4 }, { 0xB, 4 }, { 0xC, 4 }, { 0xE, 4 }, { 0xF, 4 },
	{ 0x13, 5 }, { 0x14, 5 }, { 0x7, 5 }, { 0x8, 5 }, { 0x8, 6 }, { 0x3, 6 }, { 0x34, 6 }, { 0x35, 6 },
	{ 0x2A, 6 }, { 0x2B, 6 }, { 0x27, 7 }, { 0xC, 7 }, { 0x8, 7 }, { 0x17, 7 }, { 0x3, 7 }, { 0x4, 7 },
	{ 0x28, 7 }, { 0x2B, 7 }, { 0x13, 7 }, { 0x24, 7 }, { 0x18, 7 }, { 0x2, 8 }, { 0x3, 8 }, { 0x1A, 8 },
	{ 0x1B, 8 }, { 0x12, 8 }, { 0x13, 8 }, { 0x14, 8 }, { 0x15, 8 }, { 0x16, 8 }, { 0x17, 8 }, { 0x28, 8 },
	{ 0x29, 8 }, { 0x2A, 8 }, { 0x2B, 8 }, { 0x2C, 8 }, { 0x2D, 8 }, { 0x4, 8 }, { 0x5, 8 }, { 0xA, 8 },
	{ 0xB, 8 }, { 0x52, 8 }, { 0x53, 8 }, { 0x54, 8 }, { 0x55, 8 }, { 0x24, 8 }, { 0x25, 8 }, { 0x58, 8 },
	{ 0x59, 8 }, { 0x5A, 8 }, { 0x5B, 8 }, { 0x4A, 8 }, { 0x4B, 8 }, { 0x32, 8 }, { 0x33, 8 }, { 0x34, 8 },
	{ 0x1B, 5 }, { 0x12, 5 }, { 0x17, 6 }, { 0x37, 7 }, { 0x36, 8 }, { 0x37, 8 }, { 0x64, 8 }, { 0x65, 8 },
	{ 0x68, 8 }, { 0x67, 8 }, { 0xCC, 9 }, { 0xCD, 9 }, { 0xD2, 9 }, { 0xD3, 9 }, { 0xD4, 9 }, { 0xD5, 9 },
	{ 0xD6, 9 }, { 0xD7, 9 }, { 0xD8, 9 }, { 0xD9, 9 }, { 0xDA, 9 }, { 0xDB, 9 }, { 0x98, 9 }, { 0x99, 9 },
	{ 0x9A, 9 }, { 0x18, 6 }, { 0x9B, 9 }

};

const image::fax_code image::fax_black [ FAX_RUNS ] = {

	{ 0x37, 10 }, { 0x2, 3 }, { 0x3, 2 }, { 0x2, 2 }, { 0x3, 3 }, { 0x3, 4 }, { 0x2, 4 }, { 0x3, 5 },
	{ 0x5, 6 }, { 0x4, 6 }, { 0x4, 7 }, { 0x5, 7 }, { 0x7, 7 }, { 0x4, 8 }, { 0x7, 8 }, { 0x18, 9 },
	{ 0x17, 10 }, { 0x18, 10 }, { 0x8, 10 }, { 0x67, 11 }, { 0x68, 11 }, { 0x6C, 11 }, { 0x37, 11 }, { 0x28, 11 },
	{ 0x17, 11 }, { 0x18, 11 }, { 0xCA, 12 }, { 0xCB, 12 }, { 0xCC, 12 }, { 0xCD, 12 }, { 0x68, 12 }, { 0x69, 12 },
	{ 0x6A, 12 }, { 0x6B, 12 }, { 0xD2, 12 }, { 0xD3, 12 }, { 0xD4, 12 }, { 0xD5, 12 }, { 0xD6, 12 }, { 0xD7, 12 },
	{ 0x6C, 12 }, { 0x6D, 12 }, { 0xDA, 12 }, { 0xDB, 12 }, { 0x54, 12 }, { 0x55, 12 }, { 0x56, 12 }, { 0x57, 12 },
	{ 0x64, 12 }, { 0x65, 12 }, { 0x52, 12 }, { 0x53, 12 }, { 0x24, 12 }, { 0x37, 12 }, { 0x38, 12 }, { 0x27, 12 },
	{ 0x28, 12 }, { 0x58, 12 }, { 0x59, 12 }, { 0x2B, 12 }, { 0x2C, 12 }, { 0x5A, 12 }, { 0x66, 12 }, { 0x67, 12 },
	{ 0xF, 10 }, { 0xC8, 12 }, { 0xC9, 12 }, { 0x5B, 12 }, { 0x33, 12 }, { 0x34, 12 }, { 0x35, 12 }, { 0x6C, 13 },
	{ 0x6D, 13 }, { 0x4A, 13 }, { 0x4B, 13 }, { 0x4C, 13 }, { 0x4D, 13 }, { 0x72, 13 }, { 0x73, 13 }, { 0x74, 13 },
	{ 0x75, 13 }, { 0x76, 13 }, { 0x77, 13 }, { 0x52, 13 }, { 0x53, 13 }, { 0x54, 13 }, { 0x55, 13 }, { 0x5A, 13 },
	{ 0x5B, 13 }, { 0x64, 13 }, { 0x65, 13 }

};

const image::fax_code image::fax_long [ FAX_LONG ] = {

	{ 0x8, 11 }, { 0xC, 11 }, { 0xD, 11 }, { 0x12, 12 }, { 0x13, 12 }, { 0x14, 12 }, { 0x15, 12 }, { 0x16, 12 },
	{ 0x17, 12 }, { 0x1C, 12 }, { 0x1D, 12 }, { 0x1E, 12 }, { 0x1F, 12 }

};

bool image::fax_unpack ( const uint8_t* from, int64_t size, int32_t across, int64_t rows, fax_form form, bool turned, stock::list < uint8_t >& out ) {

	fax_reader reader;

	out.clear ( );

	if ( !from || size < 0 || across < 1 )
		return false;

	reader.from = from;
	reader.bits = size * 8;
	reader.across = across;
	reader.turned = turned;
	fax_looks ( reader );

	for ( int64_t row = 0; row < rows; row++ ) {

		bool alone = form != fax_form::SHEET;

		if ( form == fax_form::LINES || form == fax_form::LINES_MIXED ) {

			bool started = fax_line_start ( reader );

			if ( started && form == fax_form::LINES_MIXED ) {

				alone = fax_peek ( reader, 1 ) == 1;
				reader.at++;

			}

		}

		reader.line.clear ( );

		if ( !( alone ? fax_line_alone ( reader ) : fax_line_from_above ( reader ) ) )
			return false;

		if ( form == fax_form::ROWS )
			reader.at = ( reader.at + 7 ) / 8 * 8;

		fax_paint ( reader, out );
		stock::swap ( reader.above, reader.line );

	}

	return true;

}

void image::fax_looks ( fax_reader& reader ) {

	for ( int32_t black = 0; black < 2; black++ ) {

		stock::list < fax_look >& looks = reader.looks [ black ];

		looks.fill ( 1 << FAX_BITS, fax_look ( ) );

		for ( int32_t i = 0; i < FAX_RUNS; i++ )
			fax_looks_add ( looks, black ? fax_black [ i ] : fax_white [ i ], i < 64 ? i : ( i - 63 ) * 64 );

		for ( int32_t i = 0; i < FAX_LONG; i++ )
			fax_looks_add ( looks, fax_long [ i ], 1792 + i * 64 );

	}

}

void image::fax_looks_add ( stock::list < fax_look >& looks, const fax_code& code, int32_t run ) {

	int32_t open = FAX_BITS - code.length;

	for ( int32_t i = 0; i < 1 << open; i++ )
		looks [ ( code.bits << open ) + i ] = fax_look { static_cast < uint16_t > ( run ), code.length };

}

uint32_t image::fax_peek ( const fax_reader& reader, int32_t count ) {

	uint32_t made = 0;

	for ( int64_t i = reader.at / 8; i < reader.at / 8 + 3; i++ ) {

		uint32_t one = i < reader.bits / 8 ? reader.from [ i ] : 0;

		if ( reader.turned )
			one = ( one * 0x0202020202ull & 0x010884422010ull ) % 1023;

		made = made << 8 | one;

	}

	return made >> ( 24 - reader.at % 8 - count ) & ( ( 1u << count ) - 1 );

}

bool image::fax_run ( fax_reader& reader, bool black, int32_t& out ) {

	out = 0;

	while ( reader.at < reader.bits ) {

		const fax_look& look = reader.looks [ black ? 1 : 0 ] [ static_cast < int32_t > ( fax_peek ( reader, FAX_BITS ) ) ];

		if ( look.run == FAX_NONE )
			return false;

		reader.at += look.length;
		out += look.run;

		if ( look.run < 64 )
			return out <= reader.across;

		if ( out > reader.across )
			return false;

	}

	return false;

}

bool image::fax_line_start ( fax_reader& reader ) {

	if ( fax_peek ( reader, FAX_QUIET ) != 0 )
		return false;

	while ( reader.at < reader.bits && fax_peek ( reader, 1 ) == 0 )
		reader.at++;

	reader.at++;

	return true;

}

bool image::fax_put ( fax_reader& reader, int32_t place ) {

	if ( place > reader.across || place < ( reader.line.empty ( ) ? 0 : reader.line.back ( ) ) )
		return false;

	reader.line.push ( place );

	return true;

}

bool image::fax_line_alone ( fax_reader& reader ) {

	int32_t at = 0;
	bool black = false;

	while ( at < reader.across ) {

		int32_t run = 0;

		if ( !fax_run ( reader, black, run ) || !fax_put ( reader, at + run ) )
			return false;

		at += run;
		black = !black;

	}

	return true;

}

bool image::fax_line_from_above ( fax_reader& reader ) {

	int32_t at = -1;
	int32_t next = 0;

	while ( at < reader.across ) {

		int32_t black = reader.line.count ( ) & 1;

		next = stock::max ( next - 2, 0 );

		if ( ( next & 1 ) != black )
			next++;

		while ( next < reader.above.count ( ) && reader.above [ next ] <= at )
			next += 2;

		int32_t first = next < reader.above.count ( ) ? reader.above [ next ] : reader.across;
		int32_t second = next + 1 < reader.above.count ( ) ? reader.above [ next + 1 ] : reader.across;
		uint32_t seen = fax_peek ( reader, 7 );
		int32_t moved = 0;

		if ( reader.at >= reader.bits )
			return false;

		if ( seen >> 3 == 1 ) {

			reader.at += 4;
			at = second;

			continue;

		}

		if ( seen >> 4 == 1 ) {

			int32_t runs [ 2 ] = { };
			int32_t from = stock::max ( at, 0 );

			reader.at += 3;

			if ( !fax_run ( reader, black != 0, runs [ 0 ] ) || !fax_run ( reader, black == 0, runs [ 1 ] ) || !fax_put ( reader, from + runs [ 0 ] ) || !fax_put ( reader, from + runs [ 0 ] + runs [ 1 ] ) )
				return false;

			at = from + runs [ 0 ] + runs [ 1 ];

			continue;

		}

		if ( seen >> 6 == 1 ) {

			reader.at += 1;

		} else if ( seen >> 5 == 1 ) {

			moved = seen >> 4 == 3 ? 1 : -1;
			reader.at += 3;

		} else if ( seen >> 2 == 1 ) {

			moved = seen >> 1 == 3 ? 2 : -2;
			reader.at += 6;

		} else if ( seen >> 1 == 1 ) {

			moved = seen == 3 ? 3 : -3;
			reader.at += 7;

		} else {

			return false;

		}

		if ( first + moved < at || !fax_put ( reader, first + moved ) )
			return false;

		at = first + moved;

	}

	return true;

}

void image::fax_paint ( const fax_reader& reader, stock::list < uint8_t >& out ) {

	int32_t row = out.count ( );

	for ( int32_t i = 0; i < ( reader.across + 7 ) / 8; i++ )
		out.push ( 0 );

	for ( int32_t i = 0; i < reader.line.count ( ); i += 2 ) {

		int32_t until = i + 1 < reader.line.count ( ) ? reader.line [ i + 1 ] : reader.across;

		for ( int32_t x = reader.line [ i ]; x < until; x++ ) {

			if ( x % 8 == 0 && until - x >= 8 ) {

				out [ row + x / 8 ] = 0xFF;
				x += 7;

				continue;

			}

			out [ row + x / 8 ] |= static_cast < uint8_t > ( 0x80 >> x % 8 );

		}

	}

}