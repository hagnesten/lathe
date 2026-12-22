#include "tests/texture_files_tests/texture_files_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "tests/zstd_tests/zstd_tests.h"
#include "image/dds/dds.h"
#include "image/decoding/decoding.h"
#include "image/ktx/ktx.h"
#include "image/output/output.h"
#include "stock/codecs/deflate/deflate.h"

void tests::dds_put_head ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t flags, uint32_t code, uint32_t bits, uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha ) {

	const uint32_t format [ 8 ] = { 32, flags, code, bits, red, green, blue, alpha };

	into.clear ( );
	image::put_bytes ( into, "DDS ", 4 );
	image::put_le32 ( into, 124 );
	image::put_le32 ( into, 0x1007 );
	image::put_le32 ( into, static_cast < uint32_t > ( height ) );
	image::put_le32 ( into, static_cast < uint32_t > ( width ) );
	image::put_zeros ( into, 56 );

	for ( uint32_t one : format )
		image::put_le32 ( into, one );

	image::put_zeros ( into, 20 );

}

void tests::dds_put_numbered ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t number ) {

	dds_put_head ( into, width, height, DDS_CODE, image::dds_code ( "DX10" ), 0, 0, 0, 0, 0 );
	image::put_le32 ( into, number );
	image::put_le32 ( into, 3 );
	image::put_zeros ( into, 12 );

}

void tests::ktx_put ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t number, uint32_t packing, const void* level, int32_t size, int32_t unpacked, const char* orientation ) {

	const uint8_t mark [ 12 ] = { 0xab, 'K', 'T', 'X', ' ', '2', '0', 0xbb, '\r', '\n', 0x1a, '\n' };
	const uint32_t facts [ 9 ] = { number, 1, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), 0, 0, 1, 1, packing };
	uint32_t pairs = orientation ? 24 : 0;

	into.clear ( );
	image::put_bytes ( into, mark, 12 );

	for ( uint32_t one : facts )
		image::put_le32 ( into, one );

	image::put_zeros ( into, 8 );
	image::put_le32 ( into, orientation ? 104 : 0 );
	image::put_le32 ( into, pairs );
	image::put_zeros ( into, 16 );
	image::put_le32 ( into, 104 + pairs );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, static_cast < uint32_t > ( size ) );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, static_cast < uint32_t > ( unpacked ) );
	image::put_zeros ( into, 4 );

	if ( orientation ) {

		image::put_le32 ( into, 18 );
		image::put_bytes ( into, "KTXorientation", 15 );
		image::put_bytes ( into, orientation, 3 );
		image::put_zeros ( into, 2 );

	}

	image::put_bytes ( into, level, size );

}

void tests::dds_reads_masks_and_letters ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;
	const uint8_t blue_first [ 6 ] = { 3, 2, 1, 6, 5, 4 };

	dds_put_head ( file, 2, 1, DDS_COLOR, 0, 24, 0xff0000, 0xff00, 0xff, 0 );
	image::put_bytes ( file, blue_first, 6 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 1, 2, 3, 255 ) && image_files_pixel ( made, 1, 0, 4, 5, 6, 255 ), "three bytes, blue first" );

	dds_put_head ( file, 2, 1, DDS_COLOR | DDS_ALPHA, 0, 16, 0x7c00, 0x3e0, 0x1f, 0x8000 );
	image::put_le16 ( file, 0x7c00 );
	image::put_le16 ( file, 0x8000 | 0x1f );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 255, 0, 0, 0 ) && image_files_pixel ( made, 1, 0, 0, 0, 255, 255 ), "five bits a color and one of alpha" );

	dds_put_head ( file, 1, 1, DDS_GRAY | DDS_ALPHA, 0, 16, 0xff, 0, 0, 0xff00 );
	image::put_le16 ( file, 0x4080 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 128, 128, 128, 64 ), "gray with alpha" );

	dds_put_head ( file, 1, 1, DDS_CODE, 113, 0, 0, 0, 0, 0 );
	image::put_le16 ( file, 0x4000 );
	image::put_le16 ( file, 0x3c00 );
	image::put_le16 ( file, 0 );
	image::put_le16 ( file, 0x3800 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA32F && !made.srgb && image::load_float ( made.pixels ) == 2.0f && image::load_float ( made.pixels + 12 ) == 0.5f, "a format known by its old number, as light" );

	dds_put_head ( file, 1, 1, DDS_CODE, image::dds_code ( "WHAT" ), 0, 0, 0, 0, 0 );
	image::put_zeros ( file, 16 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED && made.empty ( ), "letters no format has are refused" );

}

void tests::dds_reads_numbered_formats ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;

	dds_put_numbered ( file, 1, 1, 24 );
	image::put_le32 ( file, 1023u | 512u << 20 | 1u << 30 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA16 && image::load16 ( made.pixels ) == 65535 && image::load16 ( made.pixels + 2 ) == 0 && image::load16 ( made.pixels + 4 ) == 32800 && image::load16 ( made.pixels + 6 ) == 21845, "ten bits a color keep their precision" );

	dds_put_numbered ( file, 1, 1, 67 );
	image::put_le32 ( file, 256u | 128u << 9 | 16u << 27 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image::load_float ( made.pixels ) == 1.0f && image::load_float ( made.pixels + 4 ) == 0.5f && image::load_float ( made.pixels + 8 ) == 0.0f, "three colors that share a scale" );

	dds_put_numbered ( file, 1, 1, 26 );
	image::put_le32 ( file, 0x3c0u | 0x400u << 11 | 0x1c0u << 22 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image::load_float ( made.pixels ) == 1.0f && image::load_float ( made.pixels + 4 ) == 2.0f && image::load_float ( made.pixels + 8 ) == 0.5f, "and three small floats" );

	const uint8_t filler [ 4 ] = { 30, 20, 10, 0 };

	dds_put_numbered ( file, 1, 1, 88 );
	image::put_bytes ( file, filler, 4 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8 && image_files_pixel ( made, 0, 0, 10, 20, 30, 255 ), "a byte that means nothing is not alpha" );

}

void tests::dds_cuts_blocks_at_the_edge ( check& report ) {

	const uint8_t red [ 8 ] = { 0x00, 0xf8, 0, 0, 0, 0, 0, 0 };
	const uint8_t blue [ 8 ] = { 0x1f, 0x00, 0, 0, 0, 0, 0, 0 };
	const uint8_t flat [ 16 ] = { 255, 0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0 };
	stock::list < uint8_t > file;
	image::picture made;

	dds_put_head ( file, 5, 3, DDS_CODE, image::dds_code ( "DXT1" ), 0, 0, 0, 0, 0 );
	image::put_bytes ( file, red, 8 );
	image::put_bytes ( file, blue, 8 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 5 && made.height == 3, "a picture of 5 by 3 is two blocks" );
	report.expect ( image_files_pixel ( made, 3, 2, 255, 0, 0, 255 ) && image_files_pixel ( made, 4, 2, 0, 0, 255, 255 ), "and shows one column of the second" );
	report.expect ( image::decoding_sniff ( file.data ( ), file.count ( ) ) == image::decoding_kind::DDS, "it is known by its first bytes" );

	dds_put_head ( file, 1, 1, DDS_CODE, image::dds_code ( "ATI2" ), 0, 0, 0, 0, 0 );
	image::put_bytes ( file, flat, 16 );
	report.expect ( image::dds_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8 && made.pixels [ 0 ] == 255 && made.pixels [ 1 ] == 128 && made.pixels [ 2 ] == 128, "a normal kept as two channels gets its third" );

}

void tests::ktx_reads_plain_and_packed_levels ( check& report ) {

	const uint8_t texels [ 8 ] = { 1, 2, 3, 4, 5, 6, 7, 8 };
	stock::list < uint8_t > body;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > file;
	image::picture made;

	image::put_bytes ( body, texels, 8 );
	ktx_put ( file, 2, 1, 37, 0, texels, 8, 8, nullptr );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 1, 2, 3, 4 ) && image_files_pixel ( made, 1, 0, 5, 6, 7, 8 ), "a level as it is" );
	report.expect ( image::decoding_sniff ( file.data ( ), file.count ( ) ) == image::decoding_kind::KTX, "it is known by its first bytes" );
	zstd_put_frame ( packed, 0, body, 8 );
	ktx_put ( file, 2, 1, 44, 2, packed.data ( ), packed.count ( ), 8, nullptr );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 1, 0, 7, 6, 5, 8 ), "one packed with Zstandard, blue first" );
	packed.clear ( );
	stock::deflate_zlib ( texels, 8, packed );
	ktx_put ( file, 2, 1, 37, 3, packed.data ( ), packed.count ( ), 8, nullptr );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 1, 0, 5, 6, 7, 8 ), "and one packed with zlib" );
	ktx_put ( file, 2, 1, 37, 3, packed.data ( ), packed.count ( ), 7, nullptr );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) != image::status::OK && made.empty ( ), "which may not unpack to more than it says" );
	ktx_put ( file, 2, 1, 0, 1, texels, 8, 8, nullptr );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED, "a format it does not name is refused" );

	const uint8_t whole [ 16 ] = { 0xfc, 0xfd, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0x40, 0, 0x80, 0, 0xc0, 0xff, 0xff };

	ktx_put ( file, 9, 7, 183, 0, whole, 16, 16, nullptr );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 9 && image_files_pixel ( made, 8, 6, 64, 128, 192, 255 ), "a block of 12 by 12" );

}

void tests::ktx_follows_its_direction ( check& report ) {

	const uint8_t texels [ 3 ] = { 10, 20, 30 };
	stock::list < uint8_t > file;
	image::picture made;

	ktx_put ( file, 1, 3, 9, 0, texels, 3, 3, "rd" );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.pixels [ 0 ] == 10 && made.pixels [ 2 ] == 30, "rows that go down stay" );
	ktx_put ( file, 1, 3, 9, 0, texels, 3, 3, "ru" );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.pixels [ 0 ] == 30 && made.pixels [ 1 ] == 20 && made.pixels [ 2 ] == 10, "rows that go up are turned over" );

}

void tests::texture_files_survive_damage ( check& report ) {

	const uint32_t blocks [ 4 ] = { 71, 83, 95, 98 };
	const uint32_t numbers [ 4 ] = { 151, 173, 1000066004, 97 };
	stock::list < uint8_t > file;
	stock::list < uint8_t > body;
	stock::list < uint8_t > packed;
	uint32_t state = 3;
	bool fine = true;

	for ( int32_t i = 0; i < 256; i++ )
		image::put8 ( body, image_files_noise ( state ) & 255 );

	for ( int32_t i = 0; i < 4; i++ ) {

		dds_put_numbered ( file, 14, 14, blocks [ i ] );
		image::put_bytes ( file, body.data ( ), 256 );
		fine = image_files_survive_damage ( file, image::dds_read, 40u + static_cast < uint32_t > ( i ) ) && fine;

	}

	report.expect ( fine, "a DDS file cut anywhere or scrambled never harms" );
	zstd_put_frame ( packed, 0, body, 256 );

	for ( int32_t i = 0; i < 4; i++ ) {

		ktx_put ( file, i == 3 ? 6 : 15, i == 3 ? 5 : 11, numbers [ i ], i & 1 ? 2 : 0, i & 1 ? packed.data ( ) : body.data ( ), i & 1 ? packed.count ( ) : 256, 256, "ru" );

		image::picture made;

		report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "the file is whole" );
		fine = image_files_survive_damage ( file, image::ktx_read, 50u + static_cast < uint32_t > ( i ) ) && fine;

	}

	report.expect ( fine, "nor does a KTX2 file" );

}

void tests::texture_files_tests ( suite& into ) {

	into.add ( "dds_reads_masks_and_letters", dds_reads_masks_and_letters );
	into.add ( "dds_reads_numbered_formats", dds_reads_numbered_formats );
	into.add ( "dds_cuts_blocks_at_the_edge", dds_cuts_blocks_at_the_edge );
	into.add ( "ktx_reads_plain_and_packed_levels", ktx_reads_plain_and_packed_levels );
	into.add ( "ktx_follows_its_direction", ktx_follows_its_direction );
	into.add ( "texture_files_survive_damage", texture_files_survive_damage );

}