#include "tests/psd_tests/psd_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "image/psd/reading/reading.h"
#include "image/psd/pixels/pixels.h"
#include "image/decoding/decoding.h"
#include "graphics/pictures/pictures.h"
#include "content/kinds/kinds.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"
#include "workshop/project/project.h"
#include "workshop/views/content/content.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/entities/entities.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::psd_put ( stock::list < uint8_t >& out, uint64_t value, int32_t size ) {

	for ( int32_t i = size - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::psd_specs ( psd_spec* out ) {

	const uint8_t red [ 4 ] = { 200, 30, 30, 255 };
	const uint8_t blue [ 4 ] = { 20, 40, 220, 255 };
	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };
	const uint8_t dark [ 4 ] = { 10, 20, 30, 255 };

	for ( int32_t i = 0; i < PSD_TESTS_LAYERS; i++ )
		out [ i ] = psd_spec ( );

	out [ 0 ].name = "Back";
	out [ 0 ].bottom = 4;
	out [ 0 ].right = 4;
	out [ 0 ].compression = 1;
	out [ 1 ].name = "</Layer group>";
	out [ 1 ].section = 3;
	out [ 2 ].name = "Arm";
	out [ 2 ].top = 1;
	out [ 2 ].left = 1;
	out [ 2 ].bottom = 3;
	out [ 2 ].right = 3;
	out [ 2 ].compression = 0;
	out [ 3 ].name = "Body";
	out [ 3 ].section = 1;
	out [ 3 ].blend = "pass";
	out [ 4 ].name = "Hidden";
	out [ 4 ].bottom = 4;
	out [ 4 ].right = 4;
	out [ 4 ].flags = 2;
	out [ 4 ].compression = 2;
	out [ 5 ].name = "Hat";
	out [ 5 ].unicode = "H\xC3\xA4t";
	out [ 5 ].bottom = 1;
	out [ 5 ].right = 4;
	out [ 5 ].pattern = true;
	out [ 5 ].compression = 3;

	for ( int32_t c = 0; c < 4; c++ ) {

		out [ 0 ].color [ c ] = red [ c ];
		out [ 2 ].color [ c ] = blue [ c ];
		out [ 4 ].color [ c ] = green [ c ];
		out [ 5 ].color [ c ] = dark [ c ];

	}

}

uint8_t tests::psd_value ( const psd_spec& spec, int32_t slot, int32_t x, int32_t y ) {

	if ( slot == 3 || !spec.pattern )
		return spec.color [ slot ];

	return static_cast < uint8_t > ( spec.color [ slot ] + x * 3 + y * 5 );

}

void tests::psd_expected ( const psd_shape& shape, int32_t x, int32_t y, uint8_t* out ) {

	psd_spec specs [ PSD_TESTS_LAYERS ];

	psd_specs ( specs );

	const psd_spec* shown = &specs [ 0 ];

	if ( x >= 1 && x < 3 && y >= 1 && y < 3 )
		shown = &specs [ 2 ];

	if ( y == 0 )
		shown = &specs [ 5 ];

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = psd_value ( *shown, c, x - shown->left, y - shown->top );

	if ( shape.mode == 1 ) {

		out [ 1 ] = out [ 0 ];
		out [ 2 ] = out [ 0 ];

	}

}

void tests::psd_pack ( const uint8_t* row, int32_t size, stock::list < uint8_t >& out ) {

	int32_t at = 0;

	while ( at < size ) {

		int32_t run = 1;

		while ( at + run < size && run < 128 && row [ at + run ] == row [ at ] )
			run++;

		if ( run >= 2 ) {

			out.push ( static_cast < uint8_t > ( 1 - run ) );
			out.push ( row [ at ] );
			at += run;

			continue;

		}

		int32_t end = at;

		while ( end < size && end - at < 128 && !( end + 1 < size && row [ end ] == row [ end + 1 ] ) )
			end++;

		if ( end == at )
			end = at + 1;

		out.push ( static_cast < uint8_t > ( end - at - 1 ) );
		out.add ( row + at, end - at );
		at = end;

	}

}

void tests::psd_plane_bytes ( const psd_shape& shape, const uint8_t* values, int32_t width, int32_t height, int32_t compression, stock::list < uint8_t >& out ) {

	int32_t step = shape.depth / 8;
	int32_t row = width * step;
	stock::list < uint8_t > wide;

	for ( int32_t i = 0; i < width * height; i++ )
		psd_put ( wide, step == 2 ? values [ i ] * 257u : values [ i ], step );

	out.clear ( );
	psd_put ( out, static_cast < uint64_t > ( compression ), 2 );

	if ( width * height == 0 )
		return;

	if ( compression == 0 ) {

		out.add ( wide.data ( ), wide.count ( ) );

		return;

	}

	if ( compression == 1 ) {

		stock::list < uint8_t > rows;

		for ( int32_t y = 0; y < height; y++ ) {

			int32_t before = rows.count ( );

			psd_pack ( wide.data ( ) + y * row, row, rows );
			psd_put ( out, static_cast < uint64_t > ( rows.count ( ) - before ), shape.version == 2 ? 4 : 2 );

		}

		out.add ( rows.data ( ), rows.count ( ) );

		return;

	}

	if ( compression == 3 ) {

		for ( int32_t y = 0; y < height; y++ ) {

			uint8_t* line = wide.data ( ) + y * row;

			if ( step == 1 ) {

				for ( int32_t x = row - 1; x >= 1; x-- )
					line [ x ] = static_cast < uint8_t > ( line [ x ] - line [ x - 1 ] );

			} else {

				for ( int32_t x = row - 2; x >= 2; x -= 2 )
					stock::write_be16 ( line + x, static_cast < uint16_t > ( stock::read_be16 ( line + x ) - stock::read_be16 ( line + x - 2 ) ) );

			}

		}

	}

	stock::list < uint8_t > squeezed;

	stock::deflate_zlib ( wide.data ( ), wide.count ( ), squeezed );
	out.add ( squeezed.data ( ), squeezed.count ( ) );

}

void tests::psd_layer_bytes ( const psd_shape& shape, stock::list < uint8_t >& out ) {

	psd_spec specs [ PSD_TESTS_LAYERS ];
	stock::list < uint8_t > data;
	int32_t lengths = shape.version == 2 ? 8 : 4;

	psd_specs ( specs );
	out.clear ( );
	psd_put ( out, static_cast < uint64_t > ( static_cast < uint16_t > ( -PSD_TESTS_LAYERS ) ), 2 );

	for ( const psd_spec& spec : specs ) {

		int32_t width = spec.right - spec.left;
		int32_t height = spec.bottom - spec.top;
		const int32_t rgb [ 4 ] = { -1, 0, 1, 2 };
		const int32_t gray [ 2 ] = { -1, 0 };
		const int32_t* ids = shape.mode == 3 ? rgb : gray;
		int32_t channels = shape.mode == 3 ? 4 : 2;

		psd_put ( out, static_cast < uint64_t > ( static_cast < uint32_t > ( spec.top ) ), 4 );
		psd_put ( out, static_cast < uint64_t > ( static_cast < uint32_t > ( spec.left ) ), 4 );
		psd_put ( out, static_cast < uint64_t > ( static_cast < uint32_t > ( spec.bottom ) ), 4 );
		psd_put ( out, static_cast < uint64_t > ( static_cast < uint32_t > ( spec.right ) ), 4 );
		psd_put ( out, static_cast < uint64_t > ( channels ), 2 );

		for ( int32_t c = 0; c < channels; c++ ) {

			stock::list < uint8_t > values;
			stock::list < uint8_t > plane;
			int32_t slot = ids [ c ] < 0 ? 3 : ids [ c ];

			for ( int32_t y = 0; y < height; y++ )
				for ( int32_t x = 0; x < width; x++ )
					values.push ( psd_value ( spec, slot, x, y ) );

			psd_plane_bytes ( shape, values.data ( ), width, height, spec.compression, plane );
			psd_put ( out, static_cast < uint64_t > ( static_cast < uint16_t > ( ids [ c ] ) ), 2 );
			psd_put ( out, static_cast < uint64_t > ( plane.count ( ) ), lengths );
			data.add ( plane.data ( ), plane.count ( ) );

		}

		stock::list < uint8_t > extra;
		int32_t named = stock::length ( spec.name );

		out.add ( reinterpret_cast < const uint8_t* > ( "8BIM" ), 4 );
		out.add ( reinterpret_cast < const uint8_t* > ( spec.blend ), 4 );
		out.push ( spec.opacity );
		out.push ( 0 );
		out.push ( spec.flags );
		out.push ( 0 );
		psd_put ( extra, 0, 4 );
		psd_put ( extra, 0, 4 );
		extra.push ( static_cast < uint8_t > ( named ) );
		extra.add ( reinterpret_cast < const uint8_t* > ( spec.name ), named );

		while ( ( extra.count ( ) - 8 ) % 4 != 0 )
			extra.push ( 0 );

		if ( spec.unicode ) {

			stock::list < uint16_t > units;
			int32_t size = stock::length ( spec.unicode );

			for ( int32_t at = 0; at < size; ) {

				uint32_t code = 0;
				int32_t used = stock::utf8_read ( spec.unicode + at, size - at, code );

				units.push ( static_cast < uint16_t > ( code ) );
				at += used > 0 ? used : 1;

			}

			extra.add ( reinterpret_cast < const uint8_t* > ( "8BIMluni" ), 8 );
			psd_put ( extra, static_cast < uint64_t > ( 4 + units.count ( ) * 2 + ( units.count ( ) % 2 ) * 2 ), 4 );
			psd_put ( extra, static_cast < uint64_t > ( units.count ( ) ), 4 );

			for ( uint16_t unit : units )
				psd_put ( extra, unit, 2 );

			if ( units.count ( ) % 2 )
				psd_put ( extra, 0, 2 );

		}

		if ( spec.section != 0 ) {

			extra.add ( reinterpret_cast < const uint8_t* > ( "8BIMlsct" ), 8 );
			psd_put ( extra, 12, 4 );
			psd_put ( extra, static_cast < uint64_t > ( spec.section ), 4 );
			extra.add ( reinterpret_cast < const uint8_t* > ( "8BIM" ), 4 );
			extra.add ( reinterpret_cast < const uint8_t* > ( spec.blend ), 4 );

		}

		psd_put ( out, static_cast < uint64_t > ( extra.count ( ) ), 4 );
		out.add ( extra.data ( ), extra.count ( ) );

	}

	out.add ( data.data ( ), data.count ( ) );

	while ( out.count ( ) % 2 != 0 )
		out.push ( 0 );

}

void tests::psd_build ( const psd_shape& shape, stock::list < uint8_t >& out ) {

	int32_t colors = shape.mode == 3 ? 3 : 1;
	int32_t lengths = shape.version == 2 ? 8 : 4;
	stock::list < uint8_t > layers;
	stock::list < uint8_t > section;
	stock::list < uint8_t > resource;

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( "8BPS" ), 4 );
	psd_put ( out, static_cast < uint64_t > ( shape.version ), 2 );
	psd_put ( out, 0, 6 );
	psd_put ( out, static_cast < uint64_t > ( colors + 1 ), 2 );
	psd_put ( out, PSD_TESTS_SIDE, 4 );
	psd_put ( out, PSD_TESTS_SIDE, 4 );
	psd_put ( out, static_cast < uint64_t > ( shape.depth ), 2 );
	psd_put ( out, static_cast < uint64_t > ( shape.mode ), 2 );
	psd_put ( out, 0, 4 );

	resource.add ( reinterpret_cast < const uint8_t* > ( "8BIM" ), 4 );
	psd_put ( resource, 1057, 2 );
	psd_put ( resource, 0, 2 );
	psd_put ( resource, 17, 4 );
	psd_put ( resource, 1, 4 );
	resource.push ( shape.real ? 1 : 0 );
	psd_put ( resource, 0, 12 );
	resource.push ( 0 );
	psd_put ( out, static_cast < uint64_t > ( resource.count ( ) ), 4 );
	out.add ( resource.data ( ), resource.count ( ) );

	psd_layer_bytes ( shape, layers );

	if ( shape.in_block ) {

		psd_put ( section, 0, lengths );
		psd_put ( section, 0, 4 );
		section.add ( reinterpret_cast < const uint8_t* > ( "8BIMLr16" ), 8 );
		psd_put ( section, static_cast < uint64_t > ( layers.count ( ) ), lengths );
		section.add ( layers.data ( ), layers.count ( ) );

	} else {

		psd_put ( section, static_cast < uint64_t > ( layers.count ( ) ), lengths );
		section.add ( layers.data ( ), layers.count ( ) );
		psd_put ( section, 0, 4 );

	}

	psd_put ( out, static_cast < uint64_t > ( section.count ( ) ), lengths );
	out.add ( section.data ( ), section.count ( ) );

	stock::list < uint8_t > planes [ 4 ];

	for ( int32_t c = 0; c <= colors; c++ ) {

		stock::list < uint8_t > values;
		stock::list < uint8_t > plane;
		int32_t slot = c == colors ? 3 : c;

		for ( int32_t y = 0; y < PSD_TESTS_SIDE; y++ ) {

			for ( int32_t x = 0; x < PSD_TESTS_SIDE; x++ ) {

				uint8_t pixel [ 4 ] = { };

				psd_expected ( shape, x, y, pixel );
				values.push ( pixel [ slot ] );

			}

		}

		psd_plane_bytes ( shape, values.data ( ), PSD_TESTS_SIDE, PSD_TESTS_SIDE, shape.merged, planes [ c ] );

	}

	psd_put ( out, static_cast < uint64_t > ( shape.merged ), 2 );

	if ( shape.merged == 1 ) {

		int32_t table = PSD_TESTS_SIDE * ( shape.version == 2 ? 4 : 2 );

		for ( int32_t c = 0; c <= colors; c++ )
			out.add ( planes [ c ].data ( ) + 2, table );

		for ( int32_t c = 0; c <= colors; c++ )
			out.add ( planes [ c ].data ( ) + 2 + table, planes [ c ].count ( ) - 2 - table );

		return;

	}

	for ( int32_t c = 0; c <= colors; c++ )
		out.add ( planes [ c ].data ( ) + 2, planes [ c ].count ( ) - 2 );

}

bool tests::psd_matches ( const psd_shape& shape, const uint8_t* rgba, int32_t width, int32_t height ) {

	if ( width != PSD_TESTS_SIDE || height != PSD_TESTS_SIDE || !rgba )
		return false;

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t wanted [ 4 ] = { };

			psd_expected ( shape, x, y, wanted );

			if ( !stock::bytes_equal ( rgba + ( y * width + x ) * 4, wanted, 4 ) )
				return false;

		}

	}

	return true;

}

void tests::psd_reads_layers_groups_and_names ( check& report ) {

	psd_shape shape;
	stock::list < uint8_t > bytes;
	image::psd_file file;
	stock::text why;

	psd_build ( shape, bytes );

	if ( !report.expect ( image::psd_read ( bytes.data ( ), bytes.count ( ), file, why ), why.get ( ) ) )
		return;

	report.expect ( file.width == 4 && file.height == 4 && file.channels == 4 && file.depth == 8 && file.mode == PSD_MODE_RGB && file.merged_alpha && file.merged_real, "the header gives a 4x4 RGB canvas with transparency in its merged image" );
	report.expect ( file.layers.count ( ) == PSD_TESTS_LAYERS && file.layers [ 0 ].name == "Back" && file.layers [ 2 ].name == "Arm" && file.layers [ 5 ].name == "H\xC3\xA4t", "layer records come bottom first, the Unicode name over the Pascal one" );
	report.expect ( file.layers [ 2 ].top == 1 && file.layers [ 2 ].left == 1 && file.layers [ 2 ].bottom == 3 && file.layers [ 2 ].right == 3 && file.layers [ 2 ].channels.count ( ) == 4, "each keeps its rectangle and channels" );
	report.expect ( file.layers [ 1 ].section == PSD_SECTION_END && file.layers [ 3 ].section == PSD_SECTION_OPEN && file.layers [ 3 ].blend == image::blend_mode::PASS_THROUGH && file.layers [ 2 ].parent == 3 && file.layers [ 0 ].parent == -1 && file.layers [ 5 ].parent == -1, "a group's end marker and its folder record hold the layers between them" );
	report.expect ( !image::psd_shown ( file, 4 ) && image::psd_shown ( file, 2 ) && image::psd_layer_named ( file, "Arm" ) == 2 && image::psd_layer_named ( file, "@4" ) == 4 && image::psd_layer_named ( file, "Nope" ) < 0, "hidden layers are known, and layers are found by name or by @index" );

}

void tests::psd_layer_pixels_decode_from_every_packing ( check& report ) {

	const int32_t depths [ 2 ] = { 8, 16 };

	for ( int32_t depth : depths ) {

		psd_shape shape;
		stock::list < uint8_t > bytes;
		image::psd_file file;
		stock::text why;
		psd_spec specs [ PSD_TESTS_LAYERS ];

		shape.depth = depth;
		psd_specs ( specs );
		psd_build ( shape, bytes );

		if ( !report.expect ( image::psd_read ( bytes.data ( ), bytes.count ( ), file, why ), why.get ( ) ) )
			return;

		const int32_t layers [ 4 ] = { 0, 2, 4, 5 };
		const char* packings [ 4 ] = { "run-length", "raw", "zipped", "zipped with prediction" };

		for ( int32_t k = 0; k < 4; k++ ) {

			image::picture got;
			const psd_spec& spec = specs [ layers [ k ] ];
			bool same = image::psd_layer_picture ( file, bytes.data ( ), layers [ k ], got, why ) && got.width == spec.right - spec.left && got.height == spec.bottom - spec.top;

			for ( int32_t y = 0; same && y < got.height; y++ )
				for ( int32_t x = 0; same && x < got.width; x++ )
					for ( int32_t c = 0; c < 4; c++ )
						same = same && got.row ( y ) [ x * 4 + c ] == psd_value ( spec, c, x, y );

			stock::writer said;

			said.add ( packings [ k ] ).add ( " pixels at " ).number ( depth ).add ( " bits decode to the layer's colors" );

			if ( !why.empty ( ) )
				said.add ( ": " ).add ( why );

			report.expect ( same, said.get ( ) );

		}

	}

}

void tests::psd_merged_image_is_the_default ( check& report ) {

	psd_shape shape;
	stock::list < uint8_t > bytes;
	image::picture got;
	stock::text why;

	psd_build ( shape, bytes );
	report.expect ( image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, got, why ) && psd_matches ( shape, got.pixels, got.width, got.height ), why.empty ( ) ? "a Photoshop file with no part named reads as its merged image" : why.get ( ) );

	shape.merged = 0;
	psd_build ( shape, bytes );
	report.expect ( image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, got, why ) && psd_matches ( shape, got.pixels, got.width, got.height ), "raw merged pixels read the same" );

	shape.merged = 1;
	shape.real = false;
	psd_build ( shape, bytes );

	stock::list < uint8_t > blank = bytes;
	image::psd_file file;

	image::psd_read ( blank.data ( ), blank.count ( ), file, why );

	for ( int64_t i = file.merged_at + 2; i < blank.count ( ); i++ )
		blank [ static_cast < int32_t > ( i ) ] = 0;

	report.expect ( image::decoding_read ( blank.data ( ), blank.count ( ), nullptr, got, why ) && psd_matches ( shape, got.pixels, got.width, got.height ), why.empty ( ) ? "when the file says its merged image is not real, the layers are drawn together instead, groups, hidden layers and all" : why.get ( ) );

}

void tests::psd_sixteen_bit_grayscale_psb_and_indexed_read ( check& report ) {

	psd_shape shape;
	stock::list < uint8_t > bytes;
	image::picture got;
	stock::text why;

	shape.version = 2;
	shape.depth = 16;
	shape.mode = 1;
	shape.in_block = true;
	psd_build ( shape, bytes );

	image::psd_file file;

	report.expect ( image::psd_read ( bytes.data ( ), bytes.count ( ), file, why ) && file.version == 2 && file.layers.count ( ) == PSD_TESTS_LAYERS && file.layers [ 5 ].name == "H\xC3\xA4t", why.empty ( ) ? "a 16-bit grayscale PSB keeps its layers in an Lr16 block with eight-byte lengths" : why.get ( ) );
	report.expect ( image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, got, why ) && psd_matches ( shape, got.pixels, got.width, got.height ), why.empty ( ) ? "and its merged image reads as gray, narrowed from 16 bits" : why.get ( ) );
	report.expect ( image::decoding_read ( bytes.data ( ), bytes.count ( ), "layer=Arm", got, why ) && got.width == 2 && got.pixels [ 0 ] == 20 && got.pixels [ 1 ] == 20 && got.pixels [ 3 ] == 255, "and so do its layers" );

	stock::list < uint8_t > indexed;

	indexed.add ( reinterpret_cast < const uint8_t* > ( "8BPS" ), 4 );
	psd_put ( indexed, 1, 2 );
	psd_put ( indexed, 0, 6 );
	psd_put ( indexed, 1, 2 );
	psd_put ( indexed, 1, 4 );
	psd_put ( indexed, 2, 4 );
	psd_put ( indexed, 8, 2 );
	psd_put ( indexed, 2, 2 );
	psd_put ( indexed, 768, 4 );

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t i = 0; i < 256; i++ )
			indexed.push ( static_cast < uint8_t > ( i == 1 ? 60 + c * 50 : 0 ) );

	psd_put ( indexed, 14, 4 );
	indexed.add ( reinterpret_cast < const uint8_t* > ( "8BIM" ), 4 );
	psd_put ( indexed, 1047, 2 );
	psd_put ( indexed, 0, 2 );
	psd_put ( indexed, 2, 4 );
	psd_put ( indexed, 0, 2 );
	psd_put ( indexed, 0, 4 );
	psd_put ( indexed, 0, 2 );
	indexed.push ( 0 );
	indexed.push ( 1 );

	report.expect ( image::decoding_read ( indexed.data ( ), indexed.count ( ), nullptr, got, why ) && got.width == 2 && got.pixels [ 3 ] == 0 && got.pixels [ 4 ] == 60 && got.pixels [ 5 ] == 110 && got.pixels [ 6 ] == 160 && got.pixels [ 7 ] == 255, why.empty ( ) ? "an indexed file takes its palette, with its transparent index clear" : why.get ( ) );

}

void tests::psd_pictures_load_layers_by_name ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-psd", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	psd_shape shape;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > rgba;
	int32_t width = 0;
	int32_t height = 0;
	stock::text path = stock::path_join ( root, stock::text ( "hero.psd" ) );

	psd_build ( shape, bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

	auto load = [ & ] ( const char* part ) {

		return graphics::pictures_load ( stock::text ( stock::writer ( ).add ( path ).add ( part ).get ( ) ), PICTURES_FULL_SIDE, width, height, rgba );

	};

	report.expect ( load ( "" ) && psd_matches ( shape, rgba.data ( ), width, height ), "a Photoshop file loads as its merged image" );
	report.expect ( load ( "#layer=Arm" ) && width == 2 && height == 2 && rgba [ 0 ] == 20 && rgba [ 2 ] == 220, "#layer= loads one layer at its own size" );
	report.expect ( load ( "#layer=Body" ) && width == 2 && height == 2 && rgba [ 2 ] == 220, "a group loads as its layers drawn together, cut to where they lie" );
	report.expect ( load ( "#layer=@4" ) && width == 4 && rgba [ 1 ] == 255, "@index picks a layer by its place, hidden or not" );
	report.expect ( load ( "#layer=H\xC3\xA4t" ) && width == 4 && height == 1 && rgba [ 4 ] == 13, "a layer's Unicode name finds it" );
	report.expect ( !load ( "#layer=Nope" ) && !load ( "#slice=hit" ), "a layer that is not there, or a slice, loads nothing" );
	report.expect ( content::kinds_of ( stock::text ( "art/hero.psd" ) ) == content::asset_kind::PICTURE && content::kinds_of ( stock::text ( "art/hero.psb#layer=Arm" ) ) == content::asset_kind::PICTURE && workshop::listing_kind_of ( stock::text ( "hero.psb" ), false ) == workshop::listing_kind::PICTURE, "Photoshop files are pictures to the content database and the Content view" );
	report.expect ( workshop::views_content_open_line ( stock::text ( "art/hero.psd" ) ) == "entity_create_layers path=\"art/hero.psd\"", "where a double click makes a character from the layers" );
	os::folder_remove_tree ( root );

}

void tests::psd_refuses_damaged_files_with_reasons ( check& report ) {

	psd_shape shape;
	stock::list < uint8_t > good;
	stock::list < uint8_t > bytes;
	image::psd_file file;
	stock::text why;

	psd_build ( shape, good );

	int64_t resources = 30;
	int64_t section = 34 + stock::read_be32 ( good.data ( ) + resources );
	int64_t record = section + 4 + 4 + 2;

	auto refused = [ & ] ( const char* phrase ) {

		why = stock::text ( );

		bool fine = image::psd_read ( bytes.data ( ), bytes.count ( ), file, why );

		return !fine && why.find ( phrase ) >= 0;

	};

	bytes = good;
	bytes.cut ( 20 );
	report.expect ( refused ( "shorter than a Photoshop header" ), why.get ( ) );

	bytes = good;
	bytes [ 0 ] = 'X';
	report.expect ( refused ( "does not start with 8BPS" ), why.get ( ) );

	bytes = good;
	bytes [ 5 ] = 3;
	report.expect ( refused ( "version 3" ), why.get ( ) );

	bytes = good;
	bytes [ 25 ] = 4;
	report.expect ( refused ( "CMYK color" ), why.get ( ) );

	bytes = good;
	bytes [ 23 ] = 32;
	report.expect ( refused ( "32-bit channels" ), why.get ( ) );

	bytes = good;
	bytes [ 21 ] = 0;
	report.expect ( refused ( "canvas is 0x4" ), why.get ( ) );

	bytes = good;
	stock::write_be32 ( bytes.data ( ) + 18, 4000 );
	stock::write_be32 ( bytes.data ( ) + 14, 4000 );
	report.expect ( refused ( "too small to hold a 4000x4000 picture" ), why.get ( ) );

	bytes = good;
	stock::write_be32 ( bytes.data ( ) + 26, 0x7FFFFFF0 );
	report.expect ( refused ( "color mode data runs past" ), why.get ( ) );

	bytes = good;
	stock::write_be32 ( bytes.data ( ) + resources, 0x7FFFFFF0 );
	report.expect ( refused ( "image resources run past" ), why.get ( ) );

	bytes = good;
	stock::write_be32 ( bytes.data ( ) + section, 0x7FFFFFF0 );
	report.expect ( refused ( "layer and mask section runs past" ), why.get ( ) );

	bytes = good;
	stock::write_be32 ( bytes.data ( ) + record + 8, 0xFFFFFFFF );
	report.expect ( refused ( "layer record 0 is damaged: its rectangle is upside down" ), why.get ( ) );

	bytes = good;
	bytes [ static_cast < int32_t > ( record + 16 + 2 + 4 * 6 ) ] = 'X';
	report.expect ( refused ( "does not start with 8BIM" ), why.get ( ) );

	bytes = good;
	stock::write_be32 ( bytes.data ( ) + record + 16 + 2 + 2, 0x7FFFFFF0 );
	report.expect ( refused ( "the pixels of layer Back run past the layer section" ), why.get ( ) );

	bytes = good;
	image::psd_read ( bytes.data ( ), bytes.count ( ), file, why );
	bytes [ static_cast < int32_t > ( file.merged_at + 2 ) ] = 0x7F;

	image::picture merged;

	report.expect ( !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, merged, why ) && why.find ( "merged image is damaged" ) >= 0, why.get ( ) );

}

void tests::psd_survives_mutated_files ( check& report ) {

	psd_shape shape;
	stock::list < uint8_t > good;
	stock::random_state dice = stock::random_seeded ( 0x8B05, 3 );
	int32_t read = 0;
	int32_t refused = 0;
	bool quiet = true;

	psd_build ( shape, good );

	for ( int32_t round = 0; round < PSD_TESTS_MUTATIONS; round++ ) {

		stock::list < uint8_t > bytes = good;
		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( dice, 4 ) );

		for ( int32_t c = 0; c < changes; c++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 5 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		image::psd_file file;
		image::picture picture;
		stock::text why;

		if ( !image::psd_read ( bytes.data ( ), bytes.count ( ), file, why ) ) {

			refused++;
			quiet = quiet && !why.empty ( );

			continue;

		}

		read++;

		if ( !image::psd_merged_picture ( file, bytes.data ( ), picture, why ) )
			quiet = quiet && !why.empty ( );

		for ( int32_t i = 0; i < file.layers.count ( ); i++ )
			image::psd_part_picture ( file, bytes.data ( ), i, picture, why );

	}

	stock::writer said;

	said.add ( "2000 damaged copies are read or refused with a reason, never crashing: " ).number ( read ).add ( " read, " ).number ( refused ).add ( " refused" );
	report.expect ( quiet && read + refused == PSD_TESTS_MUTATIONS && refused > 0, said.get ( ) );

}

void tests::psd_editor_makes_characters_from_layers ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-layers", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	psd_shape shape;
	stock::list < uint8_t > bytes;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	psd_build ( shape, bytes );
	os::folder_create ( stock::path_join ( root, stock::text ( "art" ) ) );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/hero.psd" ) ), bytes.data ( ), bytes.count ( ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_layers path=\"art/hero.psd\" pixels=1" );
	world::entity top = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );
	const world::entity* children = nullptr;
	int32_t count = top.valid ( ) ? world::hierarchy_children ( bench.game, top, children ) : 0;

	if ( !report.expect ( top.valid ( ) && count == 3 && bench.doc.at == steps + 1, made.message.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( made.message.starts ( "made hero from 3 layers in 1 group, 4x4 at 1" ), made.message.get ( ) );

	world::entity hat = children [ 0 ];
	world::entity body = children [ 1 ];
	world::entity back = children [ 2 ];
	const world::entity* inside = nullptr;
	int32_t held = world::hierarchy_children ( bench.game, body, inside );
	world::entity arm = held == 1 ? inside [ 0 ] : world::entity ( );

	auto picture_of = [ & ] ( world::entity one ) {

		world::store_handle handle;

		if ( !one.valid ( ) || !world::world_has ( bench.game, one, bench.game.types.sprite_2d ) )
			return stock::text ( );

		stock::bytes_copy ( &handle, world::world_read ( bench.game, one, bench.game.types.sprite_2d ), 8 );

		return stock::text ( world::store_text ( bench.game.data, handle ) );

	};

	report.expect ( picture_of ( hat ) == "art/hero.psd#layer=H\xC3\xA4t" && picture_of ( back ) == "art/hero.psd#layer=Back" && picture_of ( arm ) == "art/hero.psd#layer=Arm" && !world::world_has ( bench.game, body, bench.game.types.sprite_2d ), "each visible layer is a sprite of its own part of the file, the group an entity holding its layer, top first; the hidden layer is left out" );

	double place [ 3 ] = { };
	float size [ 2 ] = { };

	stock::bytes_copy ( place, world::world_read ( bench.game, hat, bench.game.types.position ), 24 );
	stock::bytes_copy ( size, world::world_read ( bench.game, hat, bench.game.types.sprite_2d ) + 24, 8 );
	report.expect ( place [ 0 ] == 0.0 && place [ 1 ] == 1.5 && stock::abs ( place [ 2 ] - 0.005 ) < 1e-9 && size [ 0 ] == 4.0f && size [ 1 ] == 1.0f, "a layer sits where it lies on the canvas, measured from the middle, as large as its pixels, deeper layers behind" );

	stock::list < uint8_t > rgba;
	int32_t width = 0;
	int32_t height = 0;

	report.expect ( graphics::pictures_load ( stock::path_join ( root, picture_of ( arm ) ), PICTURES_FULL_SIDE, width, height, rgba ) && width == 2 && rgba [ 2 ] == 220, "and each sprite's picture loads" );

	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( !world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ).valid ( ) && !world::entities_alive ( bench.game.entities, hat ) && !world::entities_alive ( bench.game.entities, arm ), "undo takes the whole character away in one step" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_layers path=\"art/missing.psd\"" ).fine && !workshop::actions_command ( registry, at, "entity_create_layers path=\"../hero.psd\"" ).fine, "a missing file and a file outside the game are refused" );

	os::file large;

	report.expect ( large.open ( stock::path_join ( root, "art/long.psb" ), os::file_mode::WRITE ) == os::file_error::NONE && large.truncate ( PSD_TESTS_LONG ) == os::file_error::NONE, "a file of 3 GB with nothing in it is made" );
	large.close ( );
	report.same ( workshop::actions_command ( registry, at, "entity_create_layers path=\"art/long.psb\"" ).message, "art/long.psb is 3.0 GB; layered art is at most 2.0 GB", "a file past the limit is refused with its size and the limit" );
	os::folder_remove_tree ( root );

}

void tests::psd_tests ( suite& into ) {

	into.add ( "psd_reads_layers_groups_and_names", psd_reads_layers_groups_and_names );
	into.add ( "psd_layer_pixels_decode_from_every_packing", psd_layer_pixels_decode_from_every_packing );
	into.add ( "psd_merged_image_is_the_default", psd_merged_image_is_the_default );
	into.add ( "psd_sixteen_bit_grayscale_psb_and_indexed_read", psd_sixteen_bit_grayscale_psb_and_indexed_read );
	into.add ( "psd_pictures_load_layers_by_name", psd_pictures_load_layers_by_name );
	into.add ( "psd_refuses_damaged_files_with_reasons", psd_refuses_damaged_files_with_reasons );
	into.add ( "psd_survives_mutated_files", psd_survives_mutated_files );
	into.add ( "psd_editor_makes_characters_from_layers", psd_editor_makes_characters_from_layers );

}