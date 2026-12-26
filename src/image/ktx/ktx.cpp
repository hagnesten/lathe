#include "image/ktx/ktx.h"
#include "image/convert/convert.h"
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

const uint8_t* image::ktx_pair ( const uint8_t* data, int64_t size, const char* name, int64_t& length ) {

	int64_t at = stock::read_le32 ( data + 56 );
	int64_t end = at + stock::read_le32 ( data + 60 );
	int64_t named = stock::length ( name ) + 1;

	if ( end > size )
		return nullptr;

	while ( end - at >= 4 ) {

		int64_t whole = stock::read_le32 ( data + at );

		at += 4;

		if ( whole > end - at )
			return nullptr;

		if ( whole >= named && stock::bytes_equal ( data + at, name, named ) ) {

			length = whole - named;

			return data + at + named;

		}

		at += ( whole + 3 ) & ~3ll;

	}

	return nullptr;

}

void image::ktx_turn_over ( picture& of ) {

	for ( int32_t top = 0, bottom = of.height - 1; top < bottom; top++, bottom-- )
		for ( int64_t i = 0; i < of.row_bytes ( ); i++ )
			stock::swap ( of.row ( top ) [ i ], of.row ( bottom ) [ i ] );

}

image::status image::ktx_open ( const uint8_t* data, int64_t size, ktx_opened& out ) {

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

	int64_t said = 0;
	int64_t most = static_cast < int64_t > ( unpacked );
	const uint8_t* direction = ktx_pair ( data, size, "KTXorientation", said );

	out.width = static_cast < int32_t > ( width );
	out.height = static_cast < int32_t > ( height );
	out.packing = packing;
	out.form = form;
	out.model = model;
	out.channel = channel;
	out.premultiplied = facts != 0 && facts + 16 <= whole && ( data [ facts + 15 ] & 1 ) != 0;
	out.bottom_first = direction && said >= 2 && direction [ 1 ] == 'u';
	out.level = data + start;
	out.given = static_cast < int64_t > ( length );

	if ( packing == ktx_packing::BASIS ) {

		out.shared = data + shared;

		return basis_open ( out.shared, static_cast < int64_t > ( shared_size ), ktx_images ( data ), out.books );

	}

	if ( packing == ktx_packing::NONE )
		return status::OK;

	bool fine = packing == ktx_packing::ZSTANDARD ? stock::zstd_unpack ( out.level, out.given, most, out.loose ) : stock::inflate_zlib ( out.level, out.given, out.loose, most ) == stock::inflate_error::NONE;

	if ( !fine )
		return status::BAD_DATA;

	out.level = out.loose.data ( );
	out.given = out.loose.count ( );

	return status::OK;

}

image::status image::ktx_layer ( ktx_opened& from, int32_t layer, int32_t layers, picture& into ) {

	int64_t each = from.given / layers;
	bool basis = from.packing == ktx_packing::BASIS;
	status read = basis ? basis_image ( from.shared + BASIS_HEADER + static_cast < int64_t > ( layer ) * BASIS_IMAGE, from.level, from.given, from.books, from.before, from.width, from.height, into ) : texels_read ( from.level + each * layer, each, from.form, from.width, from.height, into );

	if ( read != status::OK )
		return read;

	if ( into.form == layout::RGBA8 && ( from.model == KTX_MODEL_UASTC ? from.channel == KTX_UASTC_GRAY_ALPHA || from.channel == KTX_UASTC_TWO : from.model == KTX_MODEL_ETC1S && from.channel == 3 ) )
		ktx_two_channels ( into, 0, from.model == KTX_MODEL_UASTC && from.channel == KTX_UASTC_TWO ? 1 : 3 );

	into.premultiplied = from.premultiplied;

	if ( from.bottom_first )
		ktx_turn_over ( into );

	return status::OK;

}

image::status image::ktx_read ( const uint8_t* data, int64_t size, picture& into ) {

	ktx_opened opened;

	into.reset ( );

	status read = ktx_open ( data, size, opened );

	return read == status::OK ? ktx_layer ( opened, 0, 1, into ) : read;

}

bool image::ktx_moves ( const uint8_t* data, int64_t size ) {

	int64_t length = 0;

	if ( !ktx_is ( data, size ) || size < KTX_HEADER + KTX_LEVEL )
		return false;

	return stock::read_le32 ( data + 28 ) == 0 && stock::read_le32 ( data + 32 ) > 1 && stock::read_le32 ( data + 36 ) == 1 && ktx_pair ( data, size, KTX_MOVING, length ) && length >= KTX_MOVING_SIZE;

}

bool image::ktx_frames_start ( int32_t width, int32_t height, int64_t frames, aseprite_file& out, stock::text& why ) {

	aseprite_layer layer;

	if ( width > ASEPRITE_SIDE_MOST || height > ASEPRITE_SIDE_MOST || static_cast < int64_t > ( width ) * height > ASEPRITE_PIXELS_MOST )
		return aseprite_fail ( 0, "the pictures are larger than Lathe reads", why );

	if ( frames > ASEPRITE_FRAMES_MOST || frames * width * height * 4 > ASEPRITE_BYTES_MOST )
		return aseprite_fail ( 0, "the animation is longer than Lathe reads", why );

	out.width = width;
	out.height = height;
	layer.name = stock::text ( "Frames" );
	layer.flags = ASEPRITE_LAYER_VISIBLE;
	out.layers.push ( layer );

	return true;

}

bool image::ktx_frames_add ( const picture& made, int64_t lasts, aseprite_file& out, stock::text& why ) {

	aseprite_cel cel;
	aseprite_frame shown;
	picture plain;

	if ( !convert_for_file ( made, layout::RGBA8, plain ) )
		return aseprite_fail ( 0, status_name ( status::NO_MEMORY ), why );

	shown.duration = static_cast < int32_t > ( stock::clamp ( lasts, 1ll, static_cast < int64_t > ( KTX_FRAME_MOST ) ) );
	shown.first_cel = out.cels.count ( );
	shown.cel_count = 1;
	cel.frame = out.frames.count ( );
	cel.width = out.width;
	cel.height = out.height;
	cel.data.add ( plain.pixels, out.width * out.height * 4 );
	out.cels.push ( stock::move ( cel ) );
	out.frames.push ( shown );

	return true;

}

bool image::ktx_frames ( const uint8_t* data, int64_t size, aseprite_file& out, stock::text& why ) {

	ktx_opened opened;
	int64_t length = 0;
	int64_t gone = 0;

	out = aseprite_file ( );

	if ( !ktx_moves ( data, size ) )
		return aseprite_fail ( 0, "this KTX2 file is not an animation", why );

	const uint8_t* moving = ktx_pair ( data, size, KTX_MOVING, length );
	int64_t every = stock::read_le32 ( moving );
	int64_t second = stock::read_le32 ( moving + 4 );
	int64_t frames = stock::read_le32 ( data + 32 );
	status read = ktx_open ( data, size, opened );

	if ( read != status::OK )
		return aseprite_fail ( 0, status_name ( read ), why );

	if ( !ktx_frames_start ( opened.width, opened.height, frames, out, why ) )
		return false;

	for ( int32_t i = 0; i < frames; i++ ) {

		int64_t until = second == 0 || every == 0 ? static_cast < int64_t > ( i + 1 ) * KTX_FRAME_USUAL : ( ( i + 1 ) * every * 1000 + second / 2 ) / second;
		picture made;

		read = ktx_layer ( opened, i, static_cast < int32_t > ( frames ), made );

		if ( read != status::OK )
			return aseprite_fail ( 0, status_name ( read ), why );

		if ( !ktx_frames_add ( made, until - gone, out, why ) )
			return false;

		gone = until;

	}

	return true;

}