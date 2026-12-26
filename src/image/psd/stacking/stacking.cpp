#include "image/psd/stacking/stacking.h"
#include "image/psd/pixels/pixels.h"
#include "image/blending/blending.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool image::psd_inside ( const psd_file& file, int32_t layer, int32_t group ) {

	if ( group < 0 )
		return true;

	for ( int32_t hops = 0; layer >= 0 && layer < file.layers.count ( ) && hops < PSD_LAYERS_MOST; hops++ ) {

		layer = file.layers [ layer ].parent;

		if ( layer == group )
			return true;

	}

	return false;

}

bool image::psd_bounds ( const psd_file& file, int32_t group, psd_box& out ) {

	out = { file.width, file.height, 0, 0 };

	for ( int32_t i = 0; i < file.layers.count ( ); i++ ) {

		const psd_layer& one = file.layers [ i ];

		if ( !psd_pixel_layer ( one ) || psd_empty ( one ) || !psd_inside ( file, i, group ) )
			continue;

		out.left = stock::min ( out.left, stock::max ( 0, one.left ) );
		out.top = stock::min ( out.top, stock::max ( 0, one.top ) );
		out.right = stock::max ( out.right, stock::min ( file.width, one.right ) );
		out.bottom = stock::max ( out.bottom, stock::min ( file.height, one.bottom ) );

	}

	return out.right > out.left && out.bottom > out.top;

}

void image::psd_cut ( picture& of, int32_t left, int32_t top, const picture& by, int32_t by_left, int32_t by_top ) {

	for ( int32_t y = 0; y < of.height; y++ ) {

		int64_t row = static_cast < int64_t > ( y ) + top - by_top;
		uint8_t* to = of.row ( y );

		for ( int32_t x = 0; x < of.width; x++ ) {

			int64_t column = static_cast < int64_t > ( x ) + left - by_left;
			uint32_t under = row >= 0 && row < by.height && column >= 0 && column < by.width ? by.row ( static_cast < int32_t > ( row ) ) [ column * 4 + 3 ] : 0;

			to [ x * 4 + 3 ] = static_cast < uint8_t > ( ( to [ x * 4 + 3 ] * under + 127 ) / 255 );

		}

	}

}

void image::psd_onto ( picture& base, int32_t base_left, int32_t base_top, const picture& from, int32_t left, int32_t top, blend_mode mode, float opacity ) {

	int64_t across = static_cast < int64_t > ( left ) - base_left;
	int64_t down = static_cast < int64_t > ( top ) - base_top;
	int64_t right = stock::min < int64_t > ( base.width, across + from.width );
	int64_t bottom = stock::min < int64_t > ( base.height, down + from.height );

	for ( int64_t y = stock::max < int64_t > ( 0, down ); y < bottom; y++ ) {

		uint8_t* to = base.row ( static_cast < int32_t > ( y ) );
		const uint8_t* given = from.row ( static_cast < int32_t > ( y - down ) );

		for ( int64_t x = stock::max < int64_t > ( 0, across ); x < right; x++ ) {

			uint8_t* back = to + x * 4;
			uint8_t alpha = back [ 3 ];

			if ( alpha == 0 )
				continue;

			back [ 3 ] = 255;
			blending_pixel ( mode, back, given + ( x - across ) * 4, opacity );
			back [ 3 ] = alpha;

		}

	}

}

void image::psd_between ( picture& after, const picture& before, const picture& share, float opacity ) {

	int64_t count = static_cast < int64_t > ( after.width ) * after.height;

	for ( int64_t i = 0; i < count; i++ ) {

		uint8_t* to = after.pixels + i * 4;
		const uint8_t* from = before.pixels + i * 4;
		float part = static_cast < float > ( share.pixels [ i * 4 + 3 ] ) / 255.0f * opacity;
		float new_alpha = static_cast < float > ( to [ 3 ] ) * part;
		float old_alpha = static_cast < float > ( from [ 3 ] ) * ( 1.0f - part );
		float alpha = new_alpha + old_alpha;

		for ( int32_t c = 0; c < 3; c++ )
			to [ c ] = alpha > 0.0f ? static_cast < uint8_t > ( ( static_cast < float > ( to [ c ] ) * new_alpha + static_cast < float > ( from [ c ] ) * old_alpha ) / alpha + 0.5f ) : to [ c ];

		to [ 3 ] = static_cast < uint8_t > ( alpha + 0.5f );

	}

}

bool image::psd_unit ( const psd_file& file, const uint8_t* bytes, int32_t layer, int32_t depth, picture& out, int32_t& left, int32_t& top, stock::text& why ) {

	const psd_layer& one = file.layers [ layer ];
	psd_box box;

	out.reset ( );
	left = one.left;
	top = one.top;

	if ( !psd_folder ( one ) )
		return psd_empty ( one ) || psd_layer_picture ( file, bytes, layer, out, why );

	if ( !psd_bounds ( file, layer, box ) )
		return true;

	left = box.left;
	top = box.top;

	if ( !out.create ( box.right - box.left, box.bottom - box.top, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for a group" );

		return false;

	}

	return psd_stack ( file, bytes, layer, depth + 1, out, left, top, why ) && psd_masked ( file, bytes, layer, left, top, out, why );

}

bool image::psd_through ( const psd_file& file, const uint8_t* bytes, int32_t group, int32_t depth, picture& canvas, int32_t left, int32_t top, stock::text& why ) {

	const psd_layer& one = file.layers [ group ];
	float opacity = static_cast < float > ( one.opacity ) * static_cast < float > ( one.fill ) / 65025.0f;
	bool whole = opacity >= 1.0f && ( !one.mask.given || one.mask.off );
	picture before;
	picture share;

	if ( whole )
		return psd_stack ( file, bytes, group, depth + 1, canvas, left, top, why );

	before = canvas;

	if ( before.empty ( ) || !share.create ( canvas.width, canvas.height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for a group" );

		return false;

	}

	stock::bytes_fill ( share.pixels, 255, share.bytes ( ) );

	if ( !psd_masked ( file, bytes, group, left, top, share, why ) || !psd_stack ( file, bytes, group, depth + 1, canvas, left, top, why ) )
		return false;

	psd_between ( canvas, before, share, opacity );

	return true;

}

bool image::psd_stack ( const psd_file& file, const uint8_t* bytes, int32_t group, int32_t depth, picture& canvas, int32_t left, int32_t top, stock::text& why ) {

	if ( depth > PSD_DEPTH_MOST ) {

		why = stock::text ( "its groups lie deeper in each other than Lathe reads" );

		return false;

	}

	for ( int32_t i = 0; i < file.layers.count ( ); i++ ) {

		const psd_layer& one = file.layers [ i ];

		if ( one.parent != group || one.section == PSD_SECTION_END || one.clipping != 0 || ( one.flags & PSD_FLAG_HIDDEN ) != 0 )
			continue;

		stock::list < int32_t > clipped;

		for ( int32_t c = i + 1; c < file.layers.count ( ) && !( file.layers [ c ].parent == group && file.layers [ c ].section != PSD_SECTION_END && file.layers [ c ].clipping == 0 ); c++ )
			if ( file.layers [ c ].parent == group && file.layers [ c ].section != PSD_SECTION_END && ( file.layers [ c ].flags & PSD_FLAG_HIDDEN ) == 0 )
				clipped.push ( c );

		if ( psd_folder ( one ) && one.blend == blend_mode::PASS_THROUGH && clipped.empty ( ) ) {

			if ( !psd_through ( file, bytes, i, depth, canvas, left, top, why ) )
				return false;

			continue;

		}

		picture base;
		int32_t base_left = 0;
		int32_t base_top = 0;

		if ( !psd_unit ( file, bytes, i, depth, base, base_left, base_top, why ) )
			return false;

		for ( int32_t c : clipped ) {

			const psd_layer& cut = file.layers [ c ];
			picture pixels;
			int32_t cut_left = 0;
			int32_t cut_top = 0;

			if ( !psd_unit ( file, bytes, c, depth, pixels, cut_left, cut_top, why ) )
				return false;

			psd_onto ( base, base_left, base_top, pixels, cut_left, cut_top, cut.blend, static_cast < float > ( cut.opacity ) * static_cast < float > ( cut.fill ) / 65025.0f );

		}

		blending_draw ( canvas, base, base_left - left, base_top - top, one.blend, static_cast < float > ( one.opacity ) * static_cast < float > ( one.fill ) / 65025.0f );

	}

	return true;

}

bool image::psd_compose ( const psd_file& file, const uint8_t* bytes, picture& out, stock::text& why ) {

	if ( !out.create ( file.width, file.height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the canvas" );

		return false;

	}

	return psd_stack ( file, bytes, -1, 0, out, 0, 0, why );

}

bool image::psd_part_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why ) {

	if ( layer < 0 || layer >= file.layers.count ( ) ) {

		why = stock::text ( "there is no such layer" );

		return false;

	}

	int32_t left = 0;
	int32_t top = 0;
	int32_t base = psd_base ( file, layer );
	bool folder = psd_folder ( file.layers [ layer ] );

	if ( !psd_unit ( file, bytes, layer, 0, out, left, top, why ) )
		return false;

	if ( out.empty ( ) ) {

		why = stock::writer ( ).add ( folder ? "group " : "layer " ).add ( file.layers [ layer ].name ).add ( folder ? " holds no pixels on the canvas" : " holds no pixels" ).take ( );

		return false;

	}

	if ( base >= 0 ) {

		picture under;
		int32_t under_left = 0;
		int32_t under_top = 0;

		if ( !psd_unit ( file, bytes, base, 0, under, under_left, under_top, why ) )
			return false;

		psd_cut ( out, left, top, under, under_left, under_top );

	}

	for ( int32_t up = file.layers [ layer ].parent, hops = 0; up >= 0 && hops < PSD_LAYERS_MOST; up = file.layers [ up ].parent, hops++ )
		if ( !psd_masked ( file, bytes, up, left, top, out, why ) )
			return false;

	float strength = folder ? psd_strength ( file, layer ) : 1.0f;
	int64_t count = static_cast < int64_t > ( out.width ) * out.height;

	for ( int64_t i = 0; strength < 1.0f && i < count; i++ )
		out.pixels [ i * 4 + 3 ] = static_cast < uint8_t > ( static_cast < float > ( out.pixels [ i * 4 + 3 ] ) * strength + 0.5f );

	return true;

}

bool image::psd_picture ( const uint8_t* bytes, int64_t size, const char* layer, picture& out, stock::text& why ) {

	psd_file file;

	if ( !psd_read ( bytes, size, file, why ) )
		return false;

	if ( !layer || !layer [ 0 ] )
		return psd_merged_picture ( file, bytes, out, why );

	int32_t found = psd_layer_named ( file, layer );

	if ( found < 0 ) {

		why = stock::writer ( ).add ( "the file has no layer named " ).add ( layer ).take ( );

		return false;

	}

	return psd_part_picture ( file, bytes, found, out, why );

}