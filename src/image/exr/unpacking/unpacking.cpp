#include "image/exr/unpacking/unpacking.h"
#include "image/exr/cosines/cosines.h"
#include "image/exr/piz/piz.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"

bool image::exr_unpack ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, int32_t whole, stock::list < uint16_t >& curve, stock::list < uint8_t >& out ) {

	exr_packing packing = static_cast < exr_packing > ( part.packing );
	stock::list < uint8_t > planes;

	out.clear ( );

	switch ( packing ) {

		case exr_packing::NONE:
			return false;

		case exr_packing::RUNS:
			if ( !exr_unpack_runs ( from, size, whole, out ) )
				return false;

			exr_unpack_halves ( out );

			return true;

		case exr_packing::ZIP_LINE:
		case exr_packing::ZIP:
			if ( stock::inflate_zlib ( from, size, out, whole ) != stock::inflate_error::NONE || out.count ( ) != whole )
				return false;

			exr_unpack_halves ( out );

			return true;

		case exr_packing::PXR24:
			return stock::inflate_zlib ( from, size, planes, whole ) == stock::inflate_error::NONE && exr_unpack_differences ( part, box, planes, out );

		case exr_packing::PIZ:
			planes.resize ( whole );

			if ( !piz_unpack ( part, box, from, size, planes ) )
				return false;

			exr_unpack_lines ( part, box, planes, out );

			return true;

		case exr_packing::B44:
		case exr_packing::B44A:
			planes.resize ( whole );

			if ( !exr_unpack_blocks ( part, box, from, size, curve, planes ) )
				return false;

			exr_unpack_lines ( part, box, planes, out );

			return true;

		case exr_packing::DWAA:
		case exr_packing::DWAB:
			planes.resize ( whole );

			if ( !dwa_unpack ( part, box, from, size, curve, planes ) )
				return false;

			exr_unpack_lines ( part, box, planes, out );

			return true;

	}

	return false;

}

bool image::exr_unpack_runs ( const uint8_t* from, int32_t size, int32_t whole, stock::list < uint8_t >& out ) {

	int32_t at = 0;

	while ( at < size ) {

		int32_t count = static_cast < int8_t > ( from [ at++ ] );
		int32_t taken = count < 0 ? -count : 1;
		int32_t made = count < 0 ? -count : count + 1;

		if ( taken > size - at || made > whole - out.count ( ) )
			return false;

		if ( count < 0 )
			out.add ( from + at, made );
		else
			for ( int32_t i = 0; i < made; i++ )
				out.push ( from [ at ] );

		at += taken;

	}

	return out.count ( ) == whole;

}

void image::exr_unpack_halves ( stock::list < uint8_t >& bytes ) {

	int32_t count = bytes.count ( );
	int32_t second = ( count + 1 ) / 2;
	stock::list < uint8_t > mixed;

	for ( int32_t i = 1; i < count; i++ )
		bytes [ i ] = static_cast < uint8_t > ( bytes [ i - 1 ] + bytes [ i ] - 128 );

	mixed.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		mixed [ i ] = bytes [ i % 2 == 0 ? i / 2 : second + i / 2 ];

	bytes = stock::move ( mixed );

}

bool image::exr_unpack_differences ( const exr_part& part, const exr_box& box, const stock::list < uint8_t >& planes, stock::list < uint8_t >& out ) {

	int32_t at = 0;

	for ( int32_t y = box.y; y < box.y + box.height; y++ ) {

		for ( const exr_channel& one : part.channels ) {

			int32_t count = exr_samples ( y, 1, one.y_step ) * exr_samples ( box.x, box.width, one.x_step );
			int32_t stored = one.kind == exr_sample::HALF ? 2 : one.kind == exr_sample::FLOAT32 ? 3 : 4;
			int32_t bytes = exr_sample_bytes ( one.kind );
			uint32_t value = 0;

			if ( static_cast < int64_t > ( count ) * stored > planes.count ( ) - at )
				return false;

			for ( int32_t x = 0; x < count; x++ ) {

				uint32_t change = 0;

				for ( int32_t plane = 0; plane < stored; plane++ )
					change |= static_cast < uint32_t > ( planes [ at + plane * count + x ] ) << ( ( bytes - 1 - plane ) * 8 );

				value += change;

				for ( int32_t i = 0; i < bytes; i++ )
					out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

			}

			at += count * stored;

		}

	}

	return at == planes.count ( );

}

bool image::exr_unpack_blocks ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, stock::list < uint16_t >& curve, stock::list < uint8_t >& planes ) {

	int32_t at = 0;
	uint8_t* target = planes.data ( );

	for ( const exr_channel& one : part.channels ) {

		int32_t wide = exr_samples ( box.x, box.width, one.x_step );
		int32_t high = exr_samples ( box.y, box.height, one.y_step );
		int32_t bytes = wide * high * exr_sample_bytes ( one.kind );

		if ( one.logarithmic )
			exr_unpack_logs ( curve );

		if ( one.kind != exr_sample::HALF ) {

			if ( bytes > size - at )
				return false;

			stock::bytes_copy ( target, from + at, bytes );
			at += bytes;
			target += bytes;

			continue;

		}

		for ( int32_t y = 0; y < high; y += 4 ) {

			for ( int32_t x = 0; x < wide; x += 4 ) {

				uint16_t block [ 16 ];
				bool flat = size - at >= EXR_B44_FLAT && from [ at + 2 ] >= EXR_B44_FLAT_MARK;
				int32_t taken = flat ? EXR_B44_FLAT : EXR_B44_BLOCK;

				if ( taken > size - at )
					return false;

				exr_unpack_block ( from + at, flat, block );
				at += taken;

				for ( int32_t i = 0; i < 16; i++ )
					if ( x + i % 4 < wide && y + i / 4 < high )
						store16 ( target + ( static_cast < int64_t > ( y + i / 4 ) * wide + x + i % 4 ) * 2, one.logarithmic ? curve [ block [ i ] ] : block [ i ] );

			}

		}

		target += bytes;

	}

	return at == size;

}

void image::exr_unpack_logs ( stock::list < uint16_t >& curve ) {

	if ( !curve.empty ( ) )
		return;

	curve.fill ( 65536, 0 );

	for ( int32_t i = 1; i < 0x7C00; i++ )
		curve [ i ] = stock::half_from_float ( EXR_B44_LOG * stock::log ( stock::half_to_float ( static_cast < uint16_t > ( i ) ) ) );

}

void image::exr_unpack_block ( const uint8_t* from, bool flat, uint16_t* out ) {

	const uint8_t order [ 15 ] = { 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15 };
	uint32_t shift = from [ 2 ] >> 2;
	uint32_t held = from [ 2 ] & 3;
	int32_t bits = 2;
	int32_t next = 3;

	out [ 0 ] = stock::read_be16 ( from );

	for ( uint8_t which : order ) {

		if ( flat ) {

			out [ which ] = out [ 0 ];

			continue;

		}

		if ( bits < 6 ) {

			held = ( held << 8 ) | from [ next++ ];
			bits += 8;

		}

		bits -= 6;

		uint32_t change = ( held >> bits ) & 63;

		out [ which ] = static_cast < uint16_t > ( out [ which % 4 == 0 ? which - 4 : which - 1 ] + ( change << shift ) - ( 32u << shift ) );

	}

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = static_cast < uint16_t > ( ( out [ i ] & 0x8000 ) != 0 ? out [ i ] & 0x7FFF : ~out [ i ] );

}

void image::exr_unpack_lines ( const exr_part& part, const exr_box& box, const stock::list < uint8_t >& planes, stock::list < uint8_t >& out ) {

	stock::list < int32_t > starts;
	int32_t at = 0;

	for ( const exr_channel& one : part.channels ) {

		starts.push ( at );
		at += exr_samples ( box.x, box.width, one.x_step ) * exr_samples ( box.y, box.height, one.y_step ) * exr_sample_bytes ( one.kind );

	}

	out.reserve ( at );

	for ( int32_t y = box.y; y < box.y + box.height; y++ ) {

		for ( int32_t c = 0; c < part.channels.count ( ); c++ ) {

			const exr_channel& one = part.channels [ c ];
			int32_t bytes = exr_samples ( y, 1, one.y_step ) * exr_samples ( box.x, box.width, one.x_step ) * exr_sample_bytes ( one.kind );

			out.add ( planes.data ( ) + starts [ c ], bytes );
			starts [ c ] += bytes;

		}

	}

}