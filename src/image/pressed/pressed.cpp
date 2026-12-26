#include "image/pressed/pressed.h"
#include "stock/codecs/pressing/pressing.h"
#include "stock/essentials/endian/endian.h"

bool image::pressed_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 8 && stock::read_le64 ( bytes ) == PRESSED_PICTURE_MARK;

}

bool image::pressed_facts ( const uint8_t* bytes, int64_t size, picture& into ) {

	if ( !pressed_is ( bytes, size ) || size < PRESSED_PICTURE_HEAD )
		return false;

	uint32_t facts = stock::read_le32 ( bytes + 16 );
	uint32_t mips = facts >> 10 & 3;
	uint32_t group = facts >> 13 & 7;

	if ( facts >> 16 != 0 || mips >= static_cast < uint32_t > ( mip_way::COUNT ) || group >= static_cast < uint32_t > ( picture_group::COUNT ) )
		return false;

	into.srgb = ( facts & 0x100 ) != 0;
	into.premultiplied = ( facts & 0x200 ) != 0;
	into.mips = static_cast < mip_way > ( mips );
	into.whole = ( facts & 0x1000 ) != 0;
	into.group = static_cast < picture_group > ( group );

	return true;

}

void image::pressed_write (const picture& from, stock::list < uint8_t >& out ) {

	out.clear ( );
	out.resize ( PRESSED_PICTURE_HEAD );
	stock::write_le64 ( out.data ( ), PRESSED_PICTURE_MARK );
	stock::write_le32 ( out.data ( ) + 8, static_cast < uint32_t > ( from.width ) );
	stock::write_le32 ( out.data ( ) + 12, static_cast < uint32_t > ( from.height ) );
	stock::write_le32 ( out.data ( ) + 16, static_cast < uint32_t > ( from.form ) | ( from.srgb ? 0x100u : 0u ) | ( from.premultiplied ? 0x200u : 0u ) | static_cast < uint32_t > ( from.mips ) << 10 | ( from.whole ? 0x1000u : 0u ) | static_cast < uint32_t > ( from.group ) << 13 );
	stock::press_all ( from.pixels, from.bytes ( ), out );

}

image::status image::pressed_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	into.reset ( );

	if ( !pressed_is ( bytes, size ) )
		return status::NOT_THIS_FORMAT;

	if ( size < PRESSED_PICTURE_HEAD )
		return status::TRUNCATED;

	uint32_t width = stock::read_le32 ( bytes + 8 );
	uint32_t height = stock::read_le32 ( bytes + 12 );
	uint32_t form = stock::read_le32 ( bytes + 16 ) & 0xff;
	stock::list < uint8_t > pixels;

	if ( width == 0 || height == 0 || form >= static_cast < uint32_t > ( layout::COUNT ) || !pressed_facts ( bytes, size, into ) )
		return status::BAD_HEADER;

	if ( width > PICTURE_MOST_SIDE || height > PICTURE_MOST_SIDE )
		return status::TOO_LARGE;

	int64_t wanted = static_cast < int64_t > ( width ) * height * layout_pixel_bytes ( static_cast < layout > ( form ) );

	if ( !stock::unpress_all ( bytes + PRESSED_PICTURE_HEAD, size - PRESSED_PICTURE_HEAD, wanted, pixels ) )
		return status::BAD_DATA;

	if ( !into.create ( static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), static_cast < layout > ( form ) ) )
		return status::NO_MEMORY;

	stock::bytes_copy ( into.pixels, pixels.data ( ), wanted );

	return status::OK;

}