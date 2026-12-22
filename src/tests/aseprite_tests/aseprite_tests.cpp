#include "tests/aseprite_tests/aseprite_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "graphics/pictures/pictures.h"
#include "content/kinds/kinds.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"
#include "workshop/project/project.h"
#include "workshop/views/content/content.h"
#include "world/store/store.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::aseprite_put ( aseprite_writer& to, uint32_t value, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		to.bytes.push ( static_cast < uint8_t > ( i < 4 ? value >> ( i * 8 ) : 0 ) );

}

void tests::aseprite_put_text ( aseprite_writer& to, const char* value ) {

	int32_t size = value ? stock::length ( value ) : 0;

	aseprite_put ( to, static_cast < uint32_t > ( size ), 2 );
	to.bytes.add ( reinterpret_cast < const uint8_t* > ( value ), size );

}

void tests::aseprite_begin ( aseprite_writer& to, int32_t width, int32_t height, int32_t depth, int32_t frames, uint32_t flags, uint8_t transparent ) {

	to = aseprite_writer ( );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, ASEPRITE_MAGIC, 2 );
	aseprite_put ( to, static_cast < uint32_t > ( frames ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( width ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( height ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( depth ), 2 );
	aseprite_put ( to, flags, 4 );
	aseprite_put ( to, 100, 2 );
	aseprite_put ( to, 0, 8 );
	aseprite_put ( to, transparent, 1 );
	aseprite_put ( to, 0, 3 );
	aseprite_put ( to, 0, 2 );
	aseprite_put ( to, 1, 1 );
	aseprite_put ( to, 1, 1 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 16, 2 );
	aseprite_put ( to, 16, 2 );

	while ( to.bytes.count ( ) < ASEPRITE_HEAD )
		to.bytes.push ( 0 );

}

void tests::aseprite_close_chunk ( aseprite_writer& to ) {

	if ( to.chunk_at < 0 )
		return;

	stock::write_le32 ( to.bytes.data ( ) + to.chunk_at, static_cast < uint32_t > ( to.bytes.count ( ) - to.chunk_at ) );
	to.chunk_at = -1;

}

void tests::aseprite_close_frame ( aseprite_writer& to ) {

	aseprite_close_chunk ( to );

	if ( to.frame_at < 0 )
		return;

	stock::write_le32 ( to.bytes.data ( ) + to.frame_at, static_cast < uint32_t > ( to.bytes.count ( ) - to.frame_at ) );
	stock::write_le16 ( to.bytes.data ( ) + to.frame_at + 6, static_cast < uint16_t > ( stock::min ( to.chunks, 0xFFFF ) ) );
	stock::write_le32 ( to.bytes.data ( ) + to.frame_at + 12, static_cast < uint32_t > ( to.chunks ) );
	to.frame_at = -1;

}

void tests::aseprite_frame ( aseprite_writer& to, int32_t duration ) {

	aseprite_close_frame ( to );
	to.frame_at = to.bytes.count ( );
	to.chunks = 0;
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, ASEPRITE_FRAME_MAGIC, 2 );
	aseprite_put ( to, 0, 2 );
	aseprite_put ( to, static_cast < uint32_t > ( duration ), 2 );
	aseprite_put ( to, 0, 2 );
	aseprite_put ( to, 0, 4 );

}

void tests::aseprite_chunk ( aseprite_writer& to, uint16_t kind ) {

	aseprite_close_chunk ( to );
	to.chunk_at = to.bytes.count ( );
	to.chunks++;
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, kind, 2 );

}

void tests::aseprite_finish ( aseprite_writer& to ) {

	aseprite_close_frame ( to );
	stock::write_le32 ( to.bytes.data ( ), static_cast < uint32_t > ( to.bytes.count ( ) ) );

}

void tests::aseprite_layer ( aseprite_writer& to, const char* name, uint16_t flags, uint16_t kind, uint16_t level, uint16_t blend, uint8_t opacity ) {

	aseprite_chunk ( to, ASEPRITE_CHUNK_LAYER );
	aseprite_put ( to, flags, 2 );
	aseprite_put ( to, kind, 2 );
	aseprite_put ( to, level, 2 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, blend, 2 );
	aseprite_put ( to, opacity, 1 );
	aseprite_put ( to, 0, 3 );
	aseprite_put_text ( to, name );

}

void tests::aseprite_cel ( aseprite_writer& to, int32_t layer, int32_t x, int32_t y, uint8_t opacity, int32_t width, int32_t height, const uint8_t* pixels, int32_t pixel_bytes, bool packed, int32_t z ) {

	aseprite_chunk ( to, ASEPRITE_CHUNK_CEL );
	aseprite_put ( to, static_cast < uint32_t > ( layer ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( x ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( y ), 2 );
	aseprite_put ( to, opacity, 1 );
	aseprite_put ( to, packed ? 2 : 0, 2 );
	aseprite_put ( to, static_cast < uint32_t > ( z ), 2 );
	aseprite_put ( to, 0, 5 );
	aseprite_put ( to, static_cast < uint32_t > ( width ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( height ), 2 );

	int32_t size = width * height * pixel_bytes;

	if ( !packed ) {

		to.bytes.add ( pixels, size );

		return;

	}

	stock::list < uint8_t > squeezed;

	stock::deflate_zlib ( pixels, size, squeezed );
	to.bytes.add ( squeezed.data ( ), squeezed.count ( ) );

}

void tests::aseprite_link ( aseprite_writer& to, int32_t layer, int32_t frame ) {

	aseprite_chunk ( to, ASEPRITE_CHUNK_CEL );
	aseprite_put ( to, static_cast < uint32_t > ( layer ), 2 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 255, 1 );
	aseprite_put ( to, 1, 2 );
	aseprite_put ( to, 0, 7 );
	aseprite_put ( to, static_cast < uint32_t > ( frame ), 2 );

}

void tests::aseprite_tag ( aseprite_writer& to, int32_t from, int32_t last, uint8_t direction, uint16_t repeat, const char* name ) {

	aseprite_put ( to, static_cast < uint32_t > ( from ), 2 );
	aseprite_put ( to, static_cast < uint32_t > ( last ), 2 );
	aseprite_put ( to, direction, 1 );
	aseprite_put ( to, repeat, 2 );
	aseprite_put ( to, 0, 6 );
	aseprite_put ( to, 0x336699, 3 );
	aseprite_put ( to, 0, 1 );
	aseprite_put_text ( to, name );

}

void tests::aseprite_user ( aseprite_writer& to, const char* text ) {

	aseprite_chunk ( to, ASEPRITE_CHUNK_USER );
	aseprite_put ( to, text ? 1 : 0, 4 );

	if ( text )
		aseprite_put_text ( to, text );

}

void tests::aseprite_sample ( stock::list < uint8_t >& out ) {

	aseprite_writer to;
	const uint8_t first [ 16 ] = { 255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255 };
	const uint8_t yellow [ 16 ] = { 255, 255, 0, 255, 255, 255, 0, 255, 255, 255, 0, 255, 255, 255, 0, 255 };
	const uint8_t black [ 16 ] = { 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255 };

	aseprite_begin ( to, 2, 2, 32, 3, ASEPRITE_OPACITY_VALID, 0 );
	aseprite_frame ( to, 100 );
	aseprite_chunk ( to, ASEPRITE_CHUNK_PALETTE );
	aseprite_put ( to, 2, 4 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 1, 4 );
	aseprite_put ( to, 0, 8 );
	aseprite_put ( to, 0, 2 );
	aseprite_put ( to, 0xFF1E140A, 4 );
	aseprite_put ( to, 0, 2 );
	aseprite_put ( to, 0xFF3C3228, 4 );
	aseprite_user ( to, "sprite note" );
	aseprite_layer ( to, "Body", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_user ( to, "body note" );
	aseprite_layer ( to, "Ghost", 0, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_chunk ( to, ASEPRITE_CHUNK_TAGS );
	aseprite_put ( to, 3, 2 );
	aseprite_put ( to, 0, 8 );
	aseprite_tag ( to, 0, 1, ASEPRITE_FORWARD, 0, "walk" );
	aseprite_tag ( to, 0, 2, ASEPRITE_PING_PONG, 0, "bounce" );
	aseprite_tag ( to, 1, 2, ASEPRITE_FORWARD, 1, "once" );
	aseprite_user ( to, "walk note" );
	aseprite_user ( to, nullptr );
	aseprite_user ( to, "once note" );
	aseprite_chunk ( to, ASEPRITE_CHUNK_SLICE );
	aseprite_put ( to, 1, 4 );
	aseprite_put ( to, ASEPRITE_SLICE_PIVOT, 4 );
	aseprite_put ( to, 0, 4 );
	aseprite_put_text ( to, "hit" );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 1, 4 );
	aseprite_put ( to, 2, 4 );
	aseprite_put ( to, 0, 4 );
	aseprite_put ( to, 1, 4 );
	aseprite_user ( to, "hit note" );
	aseprite_cel ( to, 0, 0, 0, 255, 2, 2, first, 4, false, 0 );
	aseprite_cel ( to, 1, 0, 0, 255, 2, 2, black, 4, false, 0 );
	aseprite_frame ( to, 100 );
	aseprite_cel ( to, 0, 0, 0, 255, 2, 2, yellow, 4, true, 0 );
	aseprite_frame ( to, 200 );
	aseprite_link ( to, 0, 0 );
	aseprite_finish ( to );
	out = stock::move ( to.bytes );

}

void tests::aseprite_blended ( uint16_t blend, uint8_t opacity, const uint8_t* under, const uint8_t* over, uint8_t* got ) {

	aseprite_writer to;
	image::aseprite_file file;
	image::picture drawn;
	stock::text why;

	aseprite_begin ( to, 1, 1, 32, 1, ASEPRITE_OPACITY_VALID, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "Under", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_layer ( to, "Over", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, blend, opacity );
	aseprite_cel ( to, 0, 0, 0, 255, 1, 1, under, 4, false, 0 );
	aseprite_cel ( to, 1, 0, 0, 255, 1, 1, over, 4, true, 0 );
	aseprite_finish ( to );

	for ( int32_t c = 0; c < 4; c++ )
		got [ c ] = 0;

	if ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && image::aseprite_compose ( file, 0, -1, drawn ) )
		for ( int32_t c = 0; c < 4; c++ )
			got [ c ] = drawn.pixels [ c ];

}

bool tests::aseprite_near ( const uint8_t* pixel, int32_t r, int32_t g, int32_t b, int32_t a ) {

	const int32_t wanted [ 4 ] = { r, g, b, a };

	for ( int32_t c = 0; c < 4; c++ )
		if ( stock::abs ( static_cast < int32_t > ( pixel [ c ] ) - wanted [ c ] ) > 1 )
			return false;

	return true;

}

void tests::aseprite_reads_the_header_frames_layers_and_tags ( check& report ) {

	stock::list < uint8_t > bytes;
	image::aseprite_file file;
	stock::text why;

	aseprite_sample ( bytes );

	if ( !report.expect ( image::aseprite_read ( bytes.data ( ), bytes.count ( ), file, why ), why.get ( ) ) )
		return;

	report.expect ( file.width == 2 && file.height == 2 && file.depth == 32 && file.frames.count ( ) == 3, "the header gives a 2x2 RGBA canvas and three frames" );
	report.expect ( file.frames [ 0 ].duration == 100 && file.frames [ 1 ].duration == 100 && file.frames [ 2 ].duration == 200, "each frame keeps its own duration in milliseconds" );
	report.expect ( file.layers.count ( ) == 2 && file.layers [ 0 ].name == "Body" && file.layers [ 1 ].name == "Ghost" && ( file.layers [ 0 ].flags & ASEPRITE_LAYER_VISIBLE ) != 0 && ( file.layers [ 1 ].flags & ASEPRITE_LAYER_VISIBLE ) == 0, "layers come with their names and whether they show" );
	report.expect ( file.cels.count ( ) == 4 && file.cels [ 2 ].kind == image::aseprite_cel_kind::COMPRESSED && file.cels [ 3 ].kind == image::aseprite_cel_kind::LINKED && file.cels [ 3 ].linked == 0, "cels are raw, compressed or linked to an earlier frame" );
	report.expect ( file.palette_count == 2 && file.palette [ 0 ] [ 0 ] == 10 && file.palette [ 1 ] [ 2 ] == 60 && file.palette [ 1 ] [ 3 ] == 255, "the palette chunk gives its colors" );
	report.expect ( file.tags.count ( ) == 3 && file.tags [ 0 ].name == "walk" && file.tags [ 1 ].direction == ASEPRITE_PING_PONG && file.tags [ 1 ].to == 2 && file.tags [ 2 ].repeat == 1, "tags keep their frames, direction and repeats" );
	report.expect ( file.slices.count ( ) == 1 && file.slices [ 0 ].name == "hit" && file.slices [ 0 ].keys.count ( ) == 1 && file.slices [ 0 ].keys [ 0 ].height == 2 && file.slices [ 0 ].keys [ 0 ].pivot [ 1 ] == 1, "slices keep their keys and pivot" );
	report.expect ( file.user.text == "sprite note" && file.layers [ 0 ].user.text == "body note" && file.tags [ 0 ].user.text == "walk note" && file.tags [ 1 ].user.text.empty ( ) && file.tags [ 2 ].user.text == "once note" && file.slices [ 0 ].user.text == "hit note", "user data lands on the sprite, the layer, each tag in turn and the slice it follows" );

}

void tests::aseprite_cels_raw_packed_and_linked_draw ( check& report ) {

	stock::list < uint8_t > bytes;
	image::aseprite_file file;
	image::picture frames [ 3 ];
	stock::text why;

	aseprite_sample ( bytes );

	if ( !report.expect ( image::aseprite_read ( bytes.data ( ), bytes.count ( ), file, why ), why.get ( ) ) )
		return;

	bool drawn = true;

	for ( int32_t f = 0; f < 3; f++ )
		drawn = drawn && image::aseprite_compose ( file, f, -1, frames [ f ] ) && frames [ f ].width == 2 && frames [ f ].height == 2;

	if ( !report.expect ( drawn, "every frame draws at the canvas size" ) )
		return;

	report.expect ( aseprite_near ( frames [ 0 ].pixels, 255, 0, 0, 255 ) && aseprite_near ( frames [ 0 ].pixels + 4, 0, 255, 0, 255 ) && aseprite_near ( frames [ 0 ].pixels + 12, 255, 255, 255, 255 ), "a raw cel draws its pixels, and the hidden black layer over it does not" );
	report.expect ( aseprite_near ( frames [ 1 ].pixels, 255, 255, 0, 255 ) && aseprite_near ( frames [ 1 ].pixels + 12, 255, 255, 0, 255 ), "a compressed cel inflates through Lathe's own inflate" );
	report.expect ( stock::bytes_equal ( frames [ 2 ].pixels, frames [ 0 ].pixels, 16 ), "a linked cel draws the cel it links to" );

	image::picture ghost;

	report.expect ( image::aseprite_compose ( file, 0, 1, ghost ) && aseprite_near ( ghost.pixels, 0, 0, 0, 255 ), "and a hidden layer still draws when asked for by itself" );

}

void tests::aseprite_grayscale_and_indexed_become_rgba ( check& report ) {

	aseprite_writer to;
	image::aseprite_file file;
	image::picture drawn;
	stock::text why;
	const uint8_t gray [ 4 ] = { 90, 255, 200, 128 };

	aseprite_begin ( to, 2, 1, 16, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "Gray", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_cel ( to, 0, 0, 0, 255, 2, 1, gray, 2, true, 0 );
	aseprite_finish ( to );

	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && image::aseprite_compose ( file, 0, -1, drawn ) && aseprite_near ( drawn.pixels, 90, 90, 90, 255 ) && aseprite_near ( drawn.pixels + 4, 200, 200, 200, 128 ), why.empty ( ) ? "grayscale pixels become gray RGBA with their own alpha" : why.get ( ) );

	const uint8_t indexed [ 3 ] = { 0, 1, 2 };

	aseprite_begin ( to, 3, 1, 8, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_chunk ( to, ASEPRITE_CHUNK_OLD_PALETTE );
	aseprite_put ( to, 1, 2 );
	aseprite_put ( to, 0, 1 );
	aseprite_put ( to, 3, 1 );
	aseprite_put ( to, 0x000000, 3 );
	aseprite_put ( to, 0x0000FF, 3 );
	aseprite_put ( to, 0x00FF00, 3 );
	aseprite_layer ( to, "Ink", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_cel ( to, 0, 0, 0, 255, 3, 1, indexed, 1, false, 0 );
	aseprite_finish ( to );

	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && image::aseprite_compose ( file, 0, -1, drawn ) && drawn.pixels [ 3 ] == 0 && aseprite_near ( drawn.pixels + 4, 255, 0, 0, 255 ) && aseprite_near ( drawn.pixels + 8, 0, 255, 0, 255 ), why.empty ( ) ? "indexed pixels take the old palette's colors, and the transparent index is clear" : why.get ( ) );

	to.bytes [ 128 + 16 + 6 + 2 + 1 + 1 + 3 ] = 63;
	stock::write_le16 ( to.bytes.data ( ) + 128 + 16 + 4, ASEPRITE_CHUNK_OLD_PALETTE_SMALL );
	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && file.palette [ 1 ] [ 0 ] == 255, "the six-bit old palette chunk stretches 63 to 255" );

	aseprite_begin ( to, 1, 1, 8, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_chunk ( to, ASEPRITE_CHUNK_OLD_PALETTE );
	aseprite_put ( to, 1, 2 );
	aseprite_put ( to, 0, 1 );
	aseprite_put ( to, 1, 1 );
	aseprite_put ( to, 0x334455, 3 );
	aseprite_layer ( to, "Background", ASEPRITE_LAYER_VISIBLE | ASEPRITE_LAYER_BACKGROUND, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_cel ( to, 0, 0, 0, 255, 1, 1, indexed, 1, false, 0 );
	aseprite_finish ( to );

	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && image::aseprite_compose ( file, 0, -1, drawn ) && aseprite_near ( drawn.pixels, 0x55, 0x44, 0x33, 255 ), "a background layer keeps the transparent index's color" );

}

void tests::aseprite_layers_blend_with_opacity_and_modes ( check& report ) {

	const uint8_t warm [ 4 ] = { 200, 100, 50, 255 };
	const uint8_t gray [ 4 ] = { 128, 128, 128, 255 };
	const uint8_t red [ 4 ] = { 255, 0, 0, 255 };
	const uint8_t blue [ 4 ] = { 0, 0, 255, 255 };
	const uint8_t cool [ 4 ] = { 100, 200, 50, 255 };
	uint8_t got [ 4 ] = { };

	aseprite_blended ( 1, 255, warm, gray, got );
	report.expect ( aseprite_near ( got, 100, 50, 25, 255 ), "multiply darkens by the top layer" );
	aseprite_blended ( 2, 255, warm, gray, got );
	report.expect ( aseprite_near ( got, 228, 178, 153, 255 ), "screen lightens by it" );
	aseprite_blended ( 10, 255, warm, cool, got );
	report.expect ( aseprite_near ( got, 100, 100, 0, 255 ), "difference takes the distance between them" );
	aseprite_blended ( 0, 51, red, blue, got );
	report.expect ( aseprite_near ( got, 204, 0, 51, 255 ), "a layer at a fifth of full opacity lets four fifths of what is under it through" );

	aseprite_writer to;
	image::aseprite_file file;
	image::picture drawn;
	stock::text why;

	aseprite_begin ( to, 1, 1, 32, 1, ASEPRITE_OPACITY_VALID | ASEPRITE_GROUP_OPACITY_VALID, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "Base", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_layer ( to, "Group", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_GROUP, 0, 0, 51 );
	aseprite_layer ( to, "Inside", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 1, 0, 255 );
	aseprite_cel ( to, 0, 0, 0, 255, 1, 1, red, 4, false, 0 );
	aseprite_cel ( to, 2, 0, 0, 255, 1, 1, blue, 4, false, 0 );
	aseprite_finish ( to );

	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && file.layers [ 2 ].parent == 1 && image::aseprite_compose ( file, 0, -1, drawn ) && aseprite_near ( drawn.pixels, 204, 0, 51, 255 ), why.empty ( ) ? "a group's opacity applies to what is inside it" : why.get ( ) );

	stock::write_le16 ( to.bytes.data ( ) + 128 + 16 + 6 + stock::read_le32 ( to.bytes.data ( ) + 128 + 16 ), 0 );
	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && image::aseprite_compose ( file, 0, -1, drawn ) && aseprite_near ( drawn.pixels, 255, 0, 0, 255 ), "and a hidden group hides the layers inside it" );

	aseprite_begin ( to, 1, 1, 32, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "A", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_layer ( to, "B", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_cel ( to, 0, 0, 0, 255, 1, 1, red, 4, false, 0 );
	aseprite_cel ( to, 1, 0, 0, 255, 1, 1, blue, 4, false, -1 );
	aseprite_finish ( to );

	report.expect ( image::aseprite_read ( to.bytes.data ( ), to.bytes.count ( ), file, why ) && image::aseprite_compose ( file, 0, -1, drawn ) && aseprite_near ( drawn.pixels, 255, 0, 0, 255 ), "a cel with a z-index of -1 goes under the layer below it" );

}

void tests::aseprite_sheet_lays_out_frames_and_clips ( check& report ) {

	stock::list < uint8_t > bytes;
	image::aseprite_file file;
	image::aseprite_sheet sheet;
	stock::text why;

	aseprite_sample ( bytes );

	if ( !report.expect ( image::aseprite_read ( bytes.data ( ), bytes.count ( ), file, why ) && image::aseprite_sheet_make ( file, -1, sheet, why ), why.get ( ) ) )
		return;

	stock::writer said;

	said.add ( "the three frames and the timing cells make fifteen cells in a 4x4 grid: " ).number ( sheet.cells.count ( ) ).add ( " cells, " ).number ( sheet.columns ).letter ( 'x' ).number ( sheet.rows );
	report.expect ( sheet.cells.count ( ) == 15 && sheet.columns == 4 && sheet.rows == 4 && sheet.pixels.width == 8 && sheet.pixels.height == 8, said.get ( ) );
	report.expect ( sheet.clips.count ( ) == 4 && sheet.clips [ 0 ].name == "all" && sheet.clips [ 1 ].name == "walk", "the whole file is the clip all, then one clip for each tag" );

	const image::aseprite_clip& all = sheet.clips [ 0 ];
	const image::aseprite_clip& walk = sheet.clips [ 1 ];
	const image::aseprite_clip& bounce = sheet.clips [ 2 ];
	const image::aseprite_clip& once = sheet.clips [ 3 ];

	report.expect ( walk.first == 0 && walk.count == 2 && stock::abs ( walk.rate - 10.0f ) < 0.001f && walk.loop && walk.exact, "a forward tag with even frames plays its own cells at their rate" );
	report.expect ( all.first == 3 && all.count == 4 && stock::abs ( all.rate - 10.0f ) < 0.001f && sheet.cells [ 5 ].frame == 2 && sheet.cells [ 6 ].frame == 2 && all.exact, "uneven frames get timing cells, the 200 ms frame twice at ten a second" );
	report.expect ( bounce.first == 7 && bounce.count == 5 && sheet.cells [ 8 ].frame == 1 && sheet.cells [ 9 ].frame == 2 && sheet.cells [ 11 ].frame == 1 && bounce.loop, "ping-pong runs there and back, without the turning frames twice" );
	report.expect ( once.first == 12 && once.count == 3 && !once.loop, "a tag that repeats once does not loop" );
	report.expect ( aseprite_near ( sheet.pixels.row ( 0 ) + 2 * 4, 255, 255, 0, 255 ) && aseprite_near ( sheet.pixels.row ( 0 ) + 4 * 4, 255, 0, 0, 255 ) && aseprite_near ( sheet.pixels.row ( 2 ), 255, 255, 0, 255 ) && aseprite_near ( sheet.pixels.row ( 2 ) + 2 * 4, 255, 0, 0, 255 ), "cells hold their frames' pixels across the rows" );

}

void tests::aseprite_pictures_load_through_the_engine ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-aseprite", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > bytes;
	stock::list < uint8_t > rgba;
	int32_t width = 0;
	int32_t height = 0;
	stock::text path = stock::path_join ( root, stock::text ( "hero.aseprite" ) );

	aseprite_sample ( bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

	report.expect ( graphics::pictures_load ( path, PICTURES_FULL_SIDE, width, height, rgba ) && width == 8 && height == 8, "an Aseprite file loads as its whole sheet, composed in memory" );
	report.expect ( graphics::pictures_load ( stock::text ( stock::writer ( ).add ( path ).add ( "#slice=hit" ).get ( ) ), PICTURES_FULL_SIDE, width, height, rgba ) && width == 1 && height == 2 && rgba [ 0 ] == 255 && rgba [ 4 ] == 0, "#slice= cuts a slice from its frame" );
	report.expect ( graphics::pictures_load ( stock::text ( stock::writer ( ).add ( path ).add ( "#layer=Ghost" ).get ( ) ), PICTURES_FULL_SIDE, width, height, rgba ) && width == 8 && rgba [ 0 ] == 0 && rgba [ 3 ] == 255, "#layer= lays out one layer's sheet" );
	report.expect ( !graphics::pictures_load ( stock::text ( stock::writer ( ).add ( path ).add ( "#layer=Nope" ).get ( ) ), PICTURES_FULL_SIDE, width, height, rgba ), "and a layer that is not there loads nothing" );

	image::picture tiles;
	stock::list < uint8_t > png;

	tiles.create ( 5, 5, image::layout::RGBA8 );

	for ( int32_t y = 0; y < 5; y++ ) {

		for ( int32_t x = 0; x < 5; x++ ) {

			tiles.row ( y ) [ x * 4 ] = static_cast < uint8_t > ( x * 10 + y );
			tiles.row ( y ) [ x * 4 + 3 ] = 255;

		}

	}

	image::png_write ( tiles, png );

	stock::text sheet = stock::path_join ( root, stock::text ( "tiles.png" ) );

	os::file_replace ( sheet, png.data ( ), png.count ( ) );
	report.expect ( graphics::pictures_load ( stock::text ( stock::writer ( ).add ( sheet ).add ( "#grid=1,1,1,1" ).get ( ) ), PICTURES_FULL_SIDE, width, height, rgba ) && width == 2 && height == 2 && rgba [ 0 ] == 11 && rgba [ 4 ] == 31 && rgba [ 8 ] == 13, "#grid= packs tiles cut with a margin and spacing tightly" );
	report.expect ( content::kinds_of ( stock::text ( "art/hero.aseprite" ) ) == content::asset_kind::PICTURE && content::kinds_of ( stock::text ( "art/hero.ase#slice=hit" ) ) == content::asset_kind::PICTURE, "Aseprite files are pictures to the content database, parts and all" );
	report.expect ( workshop::listing_kind_of ( stock::text ( "hero.ase" ), false ) == workshop::listing_kind::PICTURE && workshop::views_content_open_line ( stock::text ( "art/hero.aseprite" ) ) == "entity_create_sheet path=\"art/hero.aseprite\"", "and to the Content view, where a double click makes an animated sprite" );
	os::folder_remove_tree ( root );

}

void tests::aseprite_refuses_damaged_files_with_reasons ( check& report ) {

	stock::list < uint8_t > good;
	stock::list < uint8_t > bytes;
	image::aseprite_file file;
	stock::text why;

	aseprite_sample ( good );

	auto refused = [ & ] ( const char* phrase ) {

		why = stock::text ( );

		bool fine = image::aseprite_read ( bytes.data ( ), bytes.count ( ), file, why );

		return !fine && why.find ( phrase ) >= 0;

	};

	bytes = good;
	bytes.cut ( 100 );
	report.expect ( refused ( "shorter than an Aseprite header" ), why.get ( ) );

	bytes = good;
	bytes [ 5 ] = 0;
	report.expect ( refused ( "magic number" ), why.get ( ) );

	bytes = good;
	bytes.cut ( bytes.count ( ) - 10 );
	report.expect ( refused ( "cut short" ), why.get ( ) );

	bytes = good;
	bytes [ 12 ] = 24;
	report.expect ( refused ( "color depth is 24" ), why.get ( ) );

	bytes = good;
	bytes [ 6 ] = 0;
	report.expect ( refused ( "0 frames" ), why.get ( ) );

	bytes = good;
	bytes [ 8 ] = 0;
	report.expect ( refused ( "canvas is 0x2" ), why.get ( ) );

	bytes = good;
	bytes [ 128 + 4 ] = 0;
	report.expect ( refused ( "frame magic" ), why.get ( ) );

	bytes = good;
	stock::write_le32 ( bytes.data ( ) + 128, 0x10000000 );
	report.expect ( refused ( "more than the file has left" ), why.get ( ) );

	bytes = good;
	stock::write_le32 ( bytes.data ( ) + 128 + 16, 0x10000000 );
	report.expect ( refused ( "more than its frame has left" ), why.get ( ) );

	aseprite_writer to;
	const uint8_t pixel [ 4 ] = { 1, 2, 3, 4 };

	aseprite_begin ( to, 1, 1, 32, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "Only", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_cel ( to, 7, 0, 0, 255, 1, 1, pixel, 4, false, 0 );
	aseprite_finish ( to );
	bytes = to.bytes;
	report.expect ( refused ( "names layer 7 but the file has 1 layers" ), why.get ( ) );

	aseprite_begin ( to, 1, 1, 32, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "Only", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_cel ( to, 0, 0, 0, 255, 1, 1, pixel, 4, false, 0 );
	stock::write_le16 ( to.bytes.data ( ) + to.chunk_at + 6 + 7, 2 );
	aseprite_finish ( to );
	bytes = to.bytes;
	report.expect ( refused ( "do not inflate" ), why.get ( ) );

	aseprite_begin ( to, 1, 1, 32, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_chunk ( to, ASEPRITE_CHUNK_TAGS );
	aseprite_put ( to, 1, 2 );
	aseprite_put ( to, 0, 8 );
	aseprite_tag ( to, 0, 9, ASEPRITE_FORWARD, 0, "far" );
	aseprite_finish ( to );
	bytes = to.bytes;
	report.expect ( refused ( "tag far runs to frame 9 but the file has 1 frames" ), why.get ( ) );

	aseprite_begin ( to, 1, 1, 32, 1, 0, 0 );
	aseprite_frame ( to, 100 );
	aseprite_layer ( to, "Only", ASEPRITE_LAYER_VISIBLE, ASEPRITE_KIND_IMAGE, 0, 0, 255 );
	aseprite_link ( to, 0, 0 );
	aseprite_finish ( to );
	bytes = to.bytes;
	report.expect ( refused ( "which is not an earlier one" ), why.get ( ) );

}

void tests::aseprite_survives_mutated_files ( check& report ) {

	stock::list < uint8_t > good;
	stock::random_state dice = stock::random_seeded ( 0xA5E0, 7 );
	int32_t read = 0;
	int32_t refused = 0;
	bool quiet = true;

	aseprite_sample ( good );

	for ( int32_t round = 0; round < ASEPRITE_TESTS_MUTATIONS; round++ ) {

		stock::list < uint8_t > bytes = good;
		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( dice, 4 ) );

		for ( int32_t c = 0; c < changes; c++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 7 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		image::aseprite_file file;
		image::aseprite_sheet sheet;
		stock::text why;

		if ( image::aseprite_read ( bytes.data ( ), bytes.count ( ), file, why ) ) {

			read++;
			image::aseprite_sheet_make ( file, -1, sheet, why );

		} else {

			refused++;
			quiet = quiet && !why.empty ( );

		}

	}

	stock::writer said;

	said.add ( "3000 damaged copies are read or refused with a reason, never crashing: " ).number ( read ).add ( " read, " ).number ( refused ).add ( " refused" );
	report.expect ( quiet && read + refused == ASEPRITE_TESTS_MUTATIONS && refused > 0, said.get ( ) );

}

void tests::aseprite_editor_makes_animated_sprites ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sheets", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > bytes;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	aseprite_sample ( bytes );
	os::folder_create ( stock::path_join ( root, stock::text ( "art" ) ) );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/hero.aseprite" ) ), bytes.data ( ), bytes.count ( ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/fake.aseprite" ) ), "not a sprite", 12 );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_sheet path=\"art/hero.aseprite\" clip=bounce pixels=2 x=1 y=2" );
	world::entity one = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );

	if ( !report.expect ( one.valid ( ) && world::world_has ( bench.game, one, bench.game.types.sprite_2d ) && world::world_has ( bench.game, one, bench.game.types.flipbook ) && bench.doc.at == steps + 1, made.message.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	const uint8_t* sprite = world::world_read ( bench.game, one, bench.game.types.sprite_2d );
	const uint8_t* book = world::world_read ( bench.game, one, bench.game.types.flipbook );
	world::store_handle handle;
	float size [ 2 ] = { };
	uint32_t grid [ 2 ] = { };
	uint32_t run [ 2 ] = { };
	float rate = 0.0f;
	double place [ 3 ] = { };

	stock::bytes_copy ( &handle, sprite, 8 );
	stock::bytes_copy ( size, sprite + 24, 8 );
	stock::bytes_copy ( grid, sprite + 44, 8 );
	stock::bytes_copy ( run, book, 8 );
	stock::bytes_copy ( &rate, book + 8, 4 );
	stock::bytes_copy ( place, world::world_read ( bench.game, one, bench.game.types.position ), 24 );

	report.expect ( stock::text ( world::store_text ( bench.game.data, handle ) ) == "art/hero.aseprite" && grid [ 0 ] == 4 && grid [ 1 ] == 4 && size [ 0 ] == 1.0f && size [ 1 ] == 1.0f, "entity_create_sheet shows the file's sheet, its cells a unit across at two pixels a unit" );
	report.expect ( run [ 0 ] == 7 && run [ 1 ] == 5 && stock::abs ( rate - 10.0f ) < 0.001f && book [ 16 ] == 1 && place [ 0 ] == 1.0 && place [ 1 ] == 2.0, "and plays the tag asked for from where asked" );

	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( !world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ).valid ( ), "undo takes the sprite away whole" );
	workshop::actions_command ( registry, at, "edit_redo" );
	one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

	workshop::action_result switched = workshop::actions_command ( registry, at, stock::writer ( ).add ( "flipbook_clip clip=once id=" ).add ( made.value ).get ( ) );

	if ( one.valid ( ) )
		stock::bytes_copy ( run, world::world_read ( bench.game, one, bench.game.types.flipbook ), 8 );

	report.expect ( switched.fine && one.valid ( ) && run [ 0 ] == 12 && run [ 1 ] == 3 && world::world_read ( bench.game, one, bench.game.types.flipbook ) [ 16 ] == 0, switched.message.get ( ) );

	workshop::action_result listed = workshop::actions_command ( registry, at, "sheet_clips path=\"art/hero.aseprite\"" );

	report.expect ( listed.fine && listed.message == "4 clips and 1 slice in a 4x4 sheet of 2x2 cells" && listed.value.starts ( "clip\tall\t3\t4\t" ) && listed.value.find ( "slice\thit\t0\t0\t1\t2\n" ) >= 0, listed.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_sheet path=\"art/hero.aseprite\" clip=fly" ).fine && !workshop::actions_command ( registry, at, "entity_create_sheet path=\"art/fake.aseprite\"" ).fine && !workshop::actions_command ( registry, at, "entity_create_sheet path=\"../outside.aseprite\"" ).fine, "a tag that is not there, a file that is not Aseprite and a file outside the game are refused" );
	os::folder_remove_tree ( root );

}

void tests::aseprite_tests ( suite& into ) {

	into.add ( "aseprite_reads_the_header_frames_layers_and_tags", aseprite_reads_the_header_frames_layers_and_tags );
	into.add ( "aseprite_cels_raw_packed_and_linked_draw", aseprite_cels_raw_packed_and_linked_draw );
	into.add ( "aseprite_grayscale_and_indexed_become_rgba", aseprite_grayscale_and_indexed_become_rgba );
	into.add ( "aseprite_layers_blend_with_opacity_and_modes", aseprite_layers_blend_with_opacity_and_modes );
	into.add ( "aseprite_sheet_lays_out_frames_and_clips", aseprite_sheet_lays_out_frames_and_clips );
	into.add ( "aseprite_pictures_load_through_the_engine", aseprite_pictures_load_through_the_engine );
	into.add ( "aseprite_refuses_damaged_files_with_reasons", aseprite_refuses_damaged_files_with_reasons );
	into.add ( "aseprite_survives_mutated_files", aseprite_survives_mutated_files );
	into.add ( "aseprite_editor_makes_animated_sprites", aseprite_editor_makes_animated_sprites );

}