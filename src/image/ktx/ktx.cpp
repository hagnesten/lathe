#include "image/ktx/ktx.h"
#include "image/basis/basis.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/codecs/zstd/unpacking/unpacking.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool image::ktx_is ( const uint8_t* data, int64_t size ) {

	const uint8_t mark [ 12 ] = { 0xab, 'K', 'T', 'X', ' ', '2', '0', 0xbb, '\r', '\n', 0x1a, '\n' };

	return data && size >= 12 && stock::bytes_equal ( data, mark, 12 );

}

image::texel_form image::ktx_numbered ( uint32_t number ) {

	constexpr uint8_t shapes [ KTX_ASTC_SHAPES ] [ 2 ] = { { 4, 4 }, { 5, 4 }, { 5, 5 }, { 6, 5 }, { 6, 6 }, { 8, 5 }, { 8, 6 }, { 8, 8 }, { 10, 5 }, { 10, 6 }, { 10, 8 }, { 10, 10 }, { 12, 10 }, { 12, 12 } };

	if ( number >= KTX_ASTC_FIRST && number < KTX_ASTC_FIRST + KTX_ASTC_SHAPES * 2 ) {

		const uint8_t* shape = shapes [ ( number - KTX_ASTC_FIRST ) / 2 ];

		return texels_blocks ( ( number - KTX_ASTC_FIRST ) & 1 ? surface_kind::ASTC_SCREEN : surface_kind::ASTC, shape [ 0 ], shape [ 1 ] );

	}

	if ( number >= KTX_ASTC_HALVES_FIRST && number < KTX_ASTC_HALVES_FIRST + KTX_ASTC_SHAPES ) {

		const uint8_t* shape = shapes [ number - KTX_ASTC_HALVES_FIRST ];

		return texels_blocks ( surface_kind::ASTC_HALVES, shape [ 0 ], shape [ 1 ] );

	}

	switch ( number ) {

		case 9: case 15: return texels_plain ( 1, 1 );
		case 16: case 22: return texels_plain ( 2, 1 );
		case 23: case 29: return texels_plain ( 3, 1 );
		case 30: case 36: return texels_plain ( 3, 1, true );
		case 37: case 43: return texels_plain ( 4, 1 );
		case 44: case 50: return texels_plain ( 4, 1, true );
		case 64: return texels_masks ( 4, 0x3ffu, 0xffc00u, 0x3ff00000u, 0xc0000000u );
		case 70: return texels_plain ( 1, 2 );
		case 76: return texels_halves ( 1 );
		case 77: return texels_plain ( 2, 2 );
		case 83: return texels_halves ( 2 );
		case 84: return texels_plain ( 3, 2 );
		case 90: return texels_halves ( 3 );
		case 91: return texels_plain ( 4, 2 );
		case 97: return texels_halves ( 4 );
		case 100: return texels_plain ( 1, 4 );
		case 103: return texels_plain ( 2, 4 );
		case 106: return texels_plain ( 3, 4 );
		case 109: return texels_plain ( 4, 4 );
		case 131: case 132: case 133: case 134: return texels_blocks ( surface_kind::BC1 );
		case 135: case 136: return texels_blocks ( surface_kind::BC2 );
		case 137: case 138: return texels_blocks ( surface_kind::BC3 );
		case 139: return texels_blocks ( surface_kind::BC4 );
		case 140: return texels_blocks ( surface_kind::BC4_SIGNED );
		case 141: return texels_blocks ( surface_kind::BC5 );
		case 142: return texels_blocks ( surface_kind::BC5_SIGNED );
		case 143: return texels_blocks ( surface_kind::BC6 );
		case 144: return texels_blocks ( surface_kind::BC6_SIGNED );
		case 145: case 146: return texels_blocks ( surface_kind::BC7 );
		case 147: case 148: return texels_blocks ( surface_kind::ETC );
		case 149: case 150: return texels_blocks ( surface_kind::ETC_HOLES );
		case 151: case 152: return texels_blocks ( surface_kind::ETC_ALPHA );
		case 153: return texels_blocks ( surface_kind::ETC_ONE );
		case 154: return texels_blocks ( surface_kind::ETC_ONE_SIGNED );
		case 155: return texels_blocks ( surface_kind::ETC_TWO );
		case 156: return texels_blocks ( surface_kind::ETC_TWO_SIGNED );
		default: break;

	}

	texel_form made;

	if ( number == 122 )
		made.kind = texel_kind::SMALL_FLOATS;
	else if ( number == 123 )
		made.kind = texel_kind::SHARED_EXPONENT;

	return made;

}

int64_t image::ktx_images ( const uint8_t* data ) {

	int64_t depth = stock::read_le32 ( data + 28 );
	int64_t layers = stock::max ( stock::read_le32 ( data + 32 ), 1u );
	int64_t faces = stock::read_le32 ( data + 36 );
	int64_t levels = stock::clamp ( static_cast < int64_t > ( stock::read_le32 ( data + 40 ) ), 1ll, static_cast < int64_t > ( KTX_LEVELS_MOST ) );
	int64_t slices = 0;

	for ( int64_t i = 0; i < levels; i++ )
		slices += stock::max ( depth >> i, 1ll );

	return faces < 1 || faces > 6 || layers > PICTURE_MOST_PIXELS / slices ? 0 : layers * faces * slices;

}

void image::ktx_two_channels ( picture& of, int32_t first, int32_t second ) {

	picture made;

	if ( !made.create ( of.width, of.height, layout::RGB8 ) )
		return;

	for ( int32_t y = 0; y < of.height; y++ )
		for ( int32_t x = 0; x < of.width; x += 16 ) {

			uint16_t rgba [ 64 ] = { };
			int32_t count = stock::min ( 16, of.width - x );

			for ( int32_t i = 0; i < count; i++ ) {

				const uint8_t* from = of.row ( y ) + static_cast < int64_t > ( x + i ) * 4;

				rgba [ i * 4 ] = from [ first ];
				rgba [ i * 4 + 1 ] = from [ second ];

			}

			surface_blue ( rgba, 255 );

			for ( int32_t i = 0; i < count * 3; i++ )
				made.row ( y ) [ x * 3 + i ] = static_cast < uint8_t > ( rgba [ i / 3 * 4 + i % 3 ] );

		}

	of = stock::move ( made );

}

bool image::ktx_bottom_first ( const uint8_t* pairs, int64_t size ) {

	const char* wanted = "KTXorientation";

	for ( int64_t at = 0; size - at >= 4; ) {

		int64_t length = stock::read_le32 ( pairs + at );

		at += 4;

		if ( length > size - at )
			return false;

		if ( length >= 17 && stock::bytes_equal ( pairs + at, wanted, 15 ) )
			return pairs [ at + 16 ] == 'u';

		at += ( length + 3 ) & ~3ll;

	}

	return false;

}

void image::ktx_turn_over ( picture& of ) {

	for ( int32_t top = 0, bottom = of.height - 1; top < bottom; top++, bottom-- )
		for ( int64_t i = 0; i < of.row_bytes ( ); i++ )
			stock::swap ( of.row ( top ) [ i ], of.row ( bottom ) [ i ] );

}

image::status image::ktx_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	if ( !ktx_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	if ( size < KTX_HEADER + KTX_LEVEL )
		return status::TRUNCATED;

	uint32_t width = stock::read_le32 ( data + 20 );
	uint32_t height = stock::max ( stock::read_le32 ( data + 24 ), 1u );
	ktx_packing packing = static_cast < ktx_packing > ( stock::read_le32 ( data + 44 ) );
	texel_form form = ktx_numbered ( stock::read_le32 ( data + 12 ) );
	uint64_t whole = static_cast < uint64_t > ( size );
	uint64_t start = stock::read_le64 ( data + 80 );
	uint64_t length = stock::read_le64 ( data + 88 );
	uint64_t unpacked = stock::read_le64 ( data + 96 );
	uint64_t facts = stock::read_le32 ( data + 48 );
	uint64_t facts_size = stock::read_le32 ( data + 52 );
	uint64_t shared = stock::read_le64 ( data + 64 );
	uint64_t shared_size = stock::read_le64 ( data + 72 );
	bool told = facts != 0 && facts_size >= KTX_FACTS_SAMPLES + KTX_FACTS_SAMPLE && facts + facts_size <= whole;
	int32_t model = told ? data [ facts + 12 ] : 0;
	int32_t channel = told ? data [ facts + KTX_FACTS_SAMPLES + 3 ] & 15 : 0;

	if ( width == 0 )
		return status::BAD_HEADER;

	if ( stock::read_le32 ( data + 12 ) == 0 && model == KTX_MODEL_UASTC && packing != ktx_packing::BASIS )
		form = texels_blocks ( surface_kind::UASTC );

	if ( packing == ktx_packing::BASIS ? model != KTX_MODEL_ETC1S : form.kind == texel_kind::NONE || packing > ktx_packing::ZLIB )
		return status::UNSUPPORTED;

	if ( width > PICTURE_MOST_SIDE || height > PICTURE_MOST_SIDE || unpacked > INFLATE_OUT_MOST )
		return status::TOO_LARGE;

	if ( start > whole || length > whole - start || ( packing == ktx_packing::BASIS && ( shared > whole || shared_size > whole - shared ) ) )
		return status::TRUNCATED;

	const uint8_t* level = data + start;
	int64_t given = static_cast < int64_t > ( length );
	int64_t most = static_cast < int64_t > ( unpacked );
	stock::list < uint8_t > loose;

	if ( packing == ktx_packing::ZSTANDARD || packing == ktx_packing::ZLIB ) {

		bool fine = packing == ktx_packing::ZSTANDARD ? stock::zstd_unpack ( level, given, most, loose ) : stock::inflate_zlib ( level, given, loose, most ) == stock::inflate_error::NONE;

		if ( !fine )
			return status::BAD_DATA;

		level = loose.data ( );
		given = loose.count ( );

	}

	status read = packing == ktx_packing::BASIS ? basis_read ( data + shared, static_cast < int64_t > ( shared_size ), ktx_images ( data ), level, given, static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), into ) : texels_read ( level, given, form, static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), into );

	if ( read != status::OK )
		return read;

	if ( into.form == layout::RGBA8 && ( model == KTX_MODEL_UASTC ? channel == KTX_UASTC_GRAY_ALPHA || channel == KTX_UASTC_TWO : model == KTX_MODEL_ETC1S && channel == 3 ) )
		ktx_two_channels ( into, 0, model == KTX_MODEL_UASTC && channel == KTX_UASTC_TWO ? 1 : 3 );

	uint64_t pairs = stock::read_le32 ( data + 56 );
	uint64_t pairs_size = stock::read_le32 ( data + 60 );

	into.premultiplied = facts != 0 && facts + 16 <= whole && ( data [ facts + 15 ] & 1 ) != 0;

	if ( pairs + pairs_size <= whole && ktx_bottom_first ( data + pairs, static_cast < int64_t > ( pairs_size ) ) )
		ktx_turn_over ( into );

	return status::OK;

}