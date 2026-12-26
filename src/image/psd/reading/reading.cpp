#include "image/psd/reading/reading.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

uint8_t image::psd_reader::byte ( ) {

	if ( !has ( 1 ) ) {

		short_read = true;

		return 0;

	}

	return bytes [ at++ ];

}

uint16_t image::psd_reader::word ( ) {

	if ( !has ( 2 ) ) {

		short_read = true;
		at = end;

		return 0;

	}

	uint16_t value = stock::read_be16 ( bytes + at );

	at += 2;

	return value;

}

uint32_t image::psd_reader::dword ( ) {

	if ( !has ( 4 ) ) {

		short_read = true;
		at = end;

		return 0;

	}

	uint32_t value = stock::read_be32 ( bytes + at );

	at += 4;

	return value;

}

uint64_t image::psd_reader::qword ( ) {

	if ( !has ( 8 ) ) {

		short_read = true;
		at = end;

		return 0;

	}

	uint64_t value = stock::read_be64 ( bytes + at );

	at += 8;

	return value;

}

uint64_t image::psd_reader::length ( ) {

	return wide ? qword ( ) : dword ( );

}

bool image::psd_reader::has ( int64_t amount ) const {

	return amount >= 0 && end - at >= amount;

}

void image::psd_reader::skip ( int64_t amount ) {

	if ( !has ( amount ) ) {

		short_read = true;
		at = end;

		return;

	}

	at += amount;

}

bool image::psd_reader::key ( const char* name ) const {

	return has ( 4 ) && stock::bytes_equal ( bytes + at, name, 4 );

}

bool image::psd_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 4 && stock::bytes_equal ( bytes, "8BPS", 4 );

}

bool image::psd_fail ( int64_t at, const char* what, stock::text& why ) {

	why = stock::writer ( ).add ( "at byte " ).number ( at ).add ( ": " ).add ( what ).take ( );

	return false;

}

image::blend_mode image::psd_blend ( const uint8_t* key ) {

	const char* keys [ BLENDING_MODES ] = { "norm", "mul ", "scrn", "over", "dark", "lite", "div ", "idiv", "hLit", "sLit", "diff", "smud", "hue ", "sat ", "colr", "lum ", "lddg", "fsub", "fdiv", "lbrn", "dkCl", "lgCl", "vLit", "lLit", "pLit", "hMix", "diss", "pass" };

	for ( int32_t i = 0; i < BLENDING_MODES; i++ )
		if ( stock::bytes_equal ( key, keys [ i ], 4 ) )
			return static_cast < blend_mode > ( i );

	return blend_mode::NORMAL;

}

bool image::psd_read ( const uint8_t* bytes, int64_t size, psd_file& out, stock::text& why ) {

	out = psd_file ( );

	if ( !bytes || size < PSD_HEAD ) {

		why = stock::text ( "the file is shorter than a Photoshop header" );

		return false;

	}

	if ( !psd_is ( bytes, size ) ) {

		why = stock::text ( "the file is not a Photoshop file: it does not start with 8BPS" );

		return false;

	}

	out.version = stock::read_be16 ( bytes + 4 );
	out.channels = stock::read_be16 ( bytes + 12 );
	out.height = static_cast < int32_t > ( stock::min < uint32_t > ( stock::read_be32 ( bytes + 14 ), 0x7FFFFFFFu ) );
	out.width = static_cast < int32_t > ( stock::min < uint32_t > ( stock::read_be32 ( bytes + 18 ), 0x7FFFFFFFu ) );
	out.depth = stock::read_be16 ( bytes + 22 );
	out.mode = stock::read_be16 ( bytes + 24 );
	out.end = size;

	const char* modes [ 10 ] = { "bitmap", "grayscale", "indexed", "RGB", "CMYK", "unknown", "unknown", "multichannel", "duotone", "Lab" };
	int32_t side = out.version == 2 ? PSB_SIDE_MOST : PSD_SIDE_MOST;

	if ( out.version != 1 && out.version != 2 ) {

		why = stock::writer ( ).add ( "the file is version " ).number ( out.version ).add ( "; Photoshop files are 1 (PSD) or 2 (PSB)" ).take ( );

		return false;

	}

	if ( psd_colors ( out ) == 0 ) {

		why = stock::writer ( ).add ( "the file is in " ).add ( out.mode >= 0 && out.mode < 10 ? modes [ out.mode ] : "an unknown" ).add ( " color; Lathe reads RGB, CMYK, Lab, grayscale, duotone, indexed and bitmap Photoshop files" ).take ( );

		return false;

	}

	bool light = out.depth == 32 && ( out.mode == PSD_MODE_RGB || out.mode == PSD_MODE_GRAY );
	bool deep = out.depth == 16 && out.mode != PSD_MODE_INDEXED;

	if ( out.mode == PSD_MODE_BITMAP ? out.depth != 1 : out.depth != 8 && !deep && !light ) {

		why = stock::writer ( ).add ( "the file has " ).number ( out.depth ).add ( "-bit channels, which Photoshop does not use for its color" ).take ( );

		return false;

	}

	if ( out.channels < 1 || out.channels > PSD_CHANNELS_MOST || out.channels < psd_colors ( out ) ) {

		why = stock::writer ( ).add ( "the file has " ).number ( out.channels ).add ( " channels, which its color mode cannot use" ).take ( );

		return false;

	}

	if ( out.width < 1 || out.height < 1 || out.width > side || out.height > side || static_cast < int64_t > ( out.width ) * out.height > PSD_PIXELS_MOST ) {

		why = stock::writer ( ).add ( "the canvas is " ).number ( out.width ).letter ( 'x' ).number ( out.height ).add ( "; Lathe reads canvases up to " ).number ( PSD_PIXELS_MOST ).add ( " pixels" ).take ( );

		return false;

	}

	if ( static_cast < int64_t > ( out.width ) * out.height > size * ( out.depth == 1 ? 1024 : 256 ) ) {

		why = stock::writer ( ).add ( "the file is too small to hold a " ).number ( out.width ).letter ( 'x' ).number ( out.height ).add ( " picture" ).take ( );

		return false;

	}

	psd_reader in;

	in.bytes = bytes;
	in.at = PSD_HEAD;
	in.end = size;
	in.wide = out.version == 2;

	int64_t colors = in.dword ( );

	if ( in.short_read || !in.has ( colors ) )
		return psd_fail ( PSD_HEAD, "the color mode data runs past the end of the file", why );

	if ( out.mode == PSD_MODE_INDEXED && colors >= 768 ) {

		for ( int32_t i = 0; i < 256; i++ )
			for ( int32_t c = 0; c < 3; c++ )
				out.palette [ i ] [ c ] = bytes [ in.at + c * 256 + i ];

	}

	in.skip ( colors );

	int64_t resources_at = in.at;
	int64_t resources = in.dword ( );

	if ( in.short_read || !in.has ( resources ) )
		return psd_fail ( resources_at, "the image resources run past the end of the file", why );

	if ( !psd_resources ( in, in.at + resources, out, why ) )
		return false;

	in.at = resources_at + 4 + resources;

	int64_t section_at = in.at;
	uint64_t section = in.length ( );

	if ( in.short_read || section > static_cast < uint64_t > ( in.end - in.at ) )
		return psd_fail ( section_at, "the layer and mask section runs past the end of the file", why );

	int64_t section_end = in.at + static_cast < int64_t > ( section );

	if ( section > 0 ) {

		int64_t info_at = in.at;
		uint64_t info = in.length ( );

		if ( in.short_read || info > static_cast < uint64_t > ( section_end - in.at ) )
			return psd_fail ( info_at, "the layer info runs past its section", why );

		int64_t info_end = in.at + static_cast < int64_t > ( info );

		if ( info > 0 && !psd_layer_info ( in, info_end, out, why ) )
			return false;

		in.at = info_end;

		if ( section_end - in.at >= 4 ) {

			int64_t mask = in.dword ( );

			if ( mask > section_end - in.at )
				return psd_fail ( in.at - 4, "the global layer mask runs past its section", why );

			in.skip ( mask );

			if ( !psd_blocks ( in, section_end, true, out, nullptr, why ) )
				return false;

		}

	}

	in.at = section_end;
	out.merged_at = in.at;

	if ( !in.has ( 2 ) )
		return psd_fail ( in.at, "the file ends before its merged image", why );

	psd_settle ( out );

	return true;

}

bool image::psd_resources ( psd_reader& in, int64_t end, psd_file& out, stock::text& why ) {

	while ( end - in.at >= 12 ) {

		int64_t start = in.at;

		in.skip ( 4 );

		uint16_t id = in.word ( );
		int32_t named = in.byte ( );

		in.skip ( ( named + 1 ) % 2 == 0 ? named : named + 1 );

		int64_t size = in.dword ( );

		if ( in.short_read || size > end - in.at )
			return psd_fail ( start, stock::writer ( ).add ( "image resource " ).number ( id ).add ( " runs past its section" ).get ( ), why );

		if ( id == PSD_RESOURCE_VERSION && size >= 5 )
			out.merged_real = in.bytes [ in.at + 4 ] != 0;

		if ( id == PSD_RESOURCE_TRANSPARENT && size >= 2 )
			out.transparent = stock::read_be16 ( in.bytes + in.at );

		if ( id == PSD_RESOURCE_PROFILE && out.mode == PSD_MODE_CMYK )
			inks_open ( in.bytes + in.at, size, out.inks );

		if ( id == PSD_RESOURCE_CHANNELS && size >= 4 )
			psd_spots ( in.bytes + in.at + 4, size - 4, 13, out );
		else if ( id == PSD_RESOURCE_CHANNELS_OLD )
			psd_spots ( in.bytes + in.at, size, 14, out );

		in.at += size + ( size & 1 );

		if ( in.at > end )
			in.at = end;

	}

	return true;

}

void image::psd_spots ( const uint8_t* at, int64_t size, int32_t row, psd_file& out ) {

	for ( int64_t i = 0; i < PSD_CHANNELS_MOST && ( i + 1 ) * row <= size; i++ )
		if ( at [ i * row + 12 ] == PSD_CHANNEL_SPOT )
			out.spots |= 1ull << i;

}

bool image::psd_layer_info ( psd_reader& in, int64_t end, psd_file& out, stock::text& why ) {

	psd_reader inner = in;

	inner.end = end;

	int32_t count = static_cast < int16_t > ( inner.word ( ) );

	if ( count < 0 ) {

		count = -count;
		out.merged_alpha = true;

	}

	if ( count > PSD_LAYERS_MOST )
		return psd_fail ( in.at, stock::writer ( ).add ( "the file has " ).number ( count ).add ( " layers; Lathe reads up to " ).number ( PSD_LAYERS_MOST ).get ( ), why );

	out.layers.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		psd_layer made;
		int64_t start = inner.at;

		if ( !psd_layer_record ( inner, out, made, why ) ) {

			if ( why.empty ( ) )
				why = stock::text ( "it is cut short" );

			return psd_fail ( start, stock::writer ( ).add ( "layer record " ).number ( i ).add ( " is damaged: " ).add ( why ).get ( ), why );

		}

		out.layers.push ( stock::move ( made ) );

	}

	for ( psd_layer& layer : out.layers ) {

		for ( psd_channel& channel : layer.channels ) {

			if ( channel.length < 2 || channel.length > inner.end - inner.at )
				return psd_fail ( inner.at, stock::writer ( ).add ( "the pixels of layer " ).add ( layer.name ).add ( " run past the layer section" ).get ( ), why );

			channel.at = inner.at;
			inner.at += channel.length;

		}

	}

	return true;

}

bool image::psd_layer_record ( psd_reader& in, psd_file& out, psd_layer& made, stock::text& why ) {

	int32_t side = out.version == 2 ? PSB_SIDE_MOST : PSD_SIDE_MOST;

	made.top = static_cast < int32_t > ( in.dword ( ) );
	made.left = static_cast < int32_t > ( in.dword ( ) );
	made.bottom = static_cast < int32_t > ( in.dword ( ) );
	made.right = static_cast < int32_t > ( in.dword ( ) );

	int32_t channels = in.word ( );

	if ( in.short_read )
		return false;

	if ( made.bottom < made.top || made.right < made.left || static_cast < int64_t > ( made.bottom ) - made.top > side || static_cast < int64_t > ( made.right ) - made.left > side ) {

		why = stock::text ( "its rectangle is upside down or too large" );

		return false;

	}

	if ( channels > PSD_CHANNELS_MOST ) {

		why = stock::writer ( ).add ( "it has " ).number ( channels ).add ( " channels" ).take ( );

		return false;

	}

	for ( int32_t c = 0; c < channels; c++ ) {

		psd_channel one;

		one.id = static_cast < int16_t > ( in.word ( ) );
		one.length = static_cast < int64_t > ( stock::min < uint64_t > ( in.length ( ), 0x7FFFFFFFFFFFull ) );
		made.channels.push ( one );

	}

	if ( !in.key ( "8BIM" ) && !in.key ( "8B64" ) ) {

		why = stock::text ( "its blend mode does not start with 8BIM" );

		return false;

	}

	in.skip ( 4 );

	if ( in.has ( 4 ) )
		made.blend = psd_blend ( in.bytes + in.at );

	in.skip ( 4 );
	made.opacity = in.byte ( );
	made.clipping = in.byte ( );
	made.flags = in.byte ( );
	in.byte ( );

	int64_t extra = in.dword ( );

	if ( in.short_read || extra > in.end - in.at ) {

		why = stock::text ( "its extra data runs past the layer section" );

		return false;

	}

	int64_t extra_end = in.at + extra;
	psd_reader inside = in;

	inside.end = extra_end;

	int64_t masked = inside.dword ( );

	if ( inside.has ( masked ) )
		psd_layer_mask ( inside, masked, made.mask );

	inside.skip ( masked );
	inside.skip ( inside.dword ( ) );

	int32_t named = inside.byte ( );

	if ( inside.has ( named ) )
		made.name = stock::text ( reinterpret_cast < const char* > ( inside.bytes + inside.at ), named );

	inside.skip ( ( ( named + 1 + 3 ) / 4 ) * 4 - 1 );

	if ( inside.short_read ) {

		why = stock::text ( "its mask, blending ranges or name run past its extra data" );

		return false;

	}

	if ( !psd_blocks ( inside, extra_end, false, out, &made, why ) )
		return false;

	in.at = extra_end;

	return true;

}

void image::psd_layer_mask ( psd_reader& in, int64_t size, psd_mask& out ) {

	psd_reader inner = in;

	inner.end = in.at + size;

	if ( size < 18 )
		return;

	out.top = static_cast < int32_t > ( inner.dword ( ) );
	out.left = static_cast < int32_t > ( inner.dword ( ) );
	out.bottom = static_cast < int32_t > ( inner.dword ( ) );
	out.right = static_cast < int32_t > ( inner.dword ( ) );
	out.outside = inner.byte ( );

	uint32_t flags = inner.byte ( );
	bool drawn = ( flags & PSD_MASK_DRAWN ) != 0;

	out.off = ( flags & PSD_MASK_OFF ) != 0;
	out.given = out.bottom >= out.top && out.right >= out.left && static_cast < int64_t > ( out.bottom ) - out.top <= PSB_SIDE_MOST && static_cast < int64_t > ( out.right ) - out.left <= PSB_SIDE_MOST;

	if ( size >= 36 )
		inner.skip ( 18 );

	if ( ( flags & PSD_MASK_TUNED ) == 0 )
		return;

	uint32_t held = inner.byte ( );
	uint8_t painted = ( held & 1u ) != 0 ? inner.byte ( ) : 255;

	if ( ( held & 2u ) != 0 )
		inner.skip ( 8 );

	uint8_t outlined = ( held & 4u ) != 0 ? inner.byte ( ) : 255;

	if ( !inner.short_read )
		out.density = drawn ? outlined : painted;

}

bool image::psd_block_eight ( const uint8_t* key ) {

	const char* keys [ 13 ] = { "LMsk", "Lr16", "Lr32", "Layr", "Mt16", "Mt32", "Mtrn", "Alph", "FMsk", "lnk2", "FEid", "FXid", "PxSD" };

	for ( const char* one : keys )
		if ( stock::bytes_equal ( key, one, 4 ) )
			return true;

	return false;

}

bool image::psd_blocks ( psd_reader& in, int64_t end, bool top, psd_file& out, psd_layer* layer, stock::text& why ) {

	int64_t first = in.at;

	while ( end - in.at >= 12 ) {

		if ( !in.key ( "8BIM" ) && !in.key ( "8B64" ) ) {

			int64_t even = first + ( ( in.at - first + 1 ) / 2 ) * 2;
			int64_t fourth = first + ( ( in.at - first + 3 ) / 4 ) * 4;
			psd_reader probe = in;

			probe.at = even;

			if ( even != in.at && ( probe.key ( "8BIM" ) || probe.key ( "8B64" ) ) ) {

				in.at = even;

				continue;

			}

			probe.at = fourth;

			if ( fourth != in.at && ( probe.key ( "8BIM" ) || probe.key ( "8B64" ) ) ) {

				in.at = fourth;

				continue;

			}

			break;

		}

		int64_t start = in.at;

		in.skip ( 4 );

		const uint8_t* key = in.bytes + in.at;

		in.skip ( 4 );

		uint64_t length = in.wide && psd_block_eight ( key ) ? in.qword ( ) : in.dword ( );

		if ( in.short_read || length > static_cast < uint64_t > ( end - in.at ) )
			return psd_fail ( start, stock::writer ( ).add ( "a block " ).add ( reinterpret_cast < const char* > ( key ), 4 ).add ( " claims more bytes than its section has" ).get ( ), why );

		int64_t body = in.at;
		int64_t body_end = in.at + static_cast < int64_t > ( length );

		if ( layer && stock::bytes_equal ( key, "luni", 4 ) ) {

			psd_reader name = in;

			name.end = body_end;
			psd_unicode_name ( name, body_end, layer->name );

		} else if ( layer && ( stock::bytes_equal ( key, "lsct", 4 ) || stock::bytes_equal ( key, "lsdk", 4 ) ) && length >= 4 ) {

			uint32_t kind = stock::read_be32 ( in.bytes + body );

			layer->section = kind <= PSD_SECTION_END ? static_cast < int32_t > ( kind ) : PSD_SECTION_NONE;

			if ( length >= 12 && stock::bytes_equal ( in.bytes + body + 4, "8BIM", 4 ) )
				layer->blend = psd_blend ( in.bytes + body + 8 );

		} else if ( layer && stock::bytes_equal ( key, "lyid", 4 ) && length >= 4 ) {

			layer->id = static_cast < int32_t > ( stock::read_be32 ( in.bytes + body ) );

		} else if ( layer && stock::bytes_equal ( key, "iOpa", 4 ) && length >= 1 ) {

			layer->fill = in.bytes [ body ];

		} else if ( top && ( stock::bytes_equal ( key, "Lr16", 4 ) || stock::bytes_equal ( key, "Lr32", 4 ) || stock::bytes_equal ( key, "Layr", 4 ) ) && length >= 2 ) {

			psd_reader inner = in;

			inner.at = body;
			inner.end = body_end;

			if ( !psd_layer_info ( inner, body_end, out, why ) )
				return false;

		}

		in.at = body_end;

	}

	return true;

}

void image::psd_unicode_name ( psd_reader& in, int64_t end, stock::text& out ) {

	uint32_t count = in.dword ( );
	stock::writer made;

	for ( uint32_t i = 0; i < count && in.has ( 2 ); i++ ) {

		uint32_t point = in.word ( );

		if ( point >= 0xD800 && point < 0xDC00 && in.has ( 2 ) ) {

			uint32_t low = stock::read_be16 ( in.bytes + in.at );

			if ( low >= 0xDC00 && low < 0xE000 ) {

				in.at += 2;
				i++;
				point = 0x10000 + ( ( point - 0xD800 ) << 10 ) + ( low - 0xDC00 );

			}

		}

		if ( point == 0 )
			break;

		made.code ( point );

	}

	out = stock::text ( made.get ( ), made.size ( ) );

}

int32_t image::psd_colors ( const psd_file& file ) {

	switch ( file.mode ) {

		case PSD_MODE_RGB: case PSD_MODE_LAB: return 3;
		case PSD_MODE_CMYK: return 4;
		case PSD_MODE_BITMAP: case PSD_MODE_GRAY: case PSD_MODE_INDEXED: case PSD_MODE_DUOTONE: return 1;
		default: return 0;

	}

}

bool image::psd_empty ( const psd_layer& layer ) {

	return layer.right <= layer.left || layer.bottom <= layer.top;

}

bool image::psd_folder ( const psd_layer& layer ) {

	return layer.section == PSD_SECTION_OPEN || layer.section == PSD_SECTION_CLOSED;

}

int32_t image::psd_base ( const psd_file& file, int32_t layer ) {

	if ( file.layers [ layer ].clipping == 0 )
		return -1;

	for ( int32_t i = layer - 1; i >= 0; i-- )
		if ( file.layers [ i ].parent == file.layers [ layer ].parent && file.layers [ i ].section != PSD_SECTION_END && file.layers [ i ].clipping == 0 )
			return i;

	return -1;

}

float image::psd_strength ( const psd_file& file, int32_t layer ) {

	int32_t base = psd_base ( file, layer );
	float made = base >= 0 ? static_cast < float > ( file.layers [ base ].opacity ) * static_cast < float > ( file.layers [ base ].fill ) / 65025.0f : 1.0f;

	for ( int32_t hops = 0; layer >= 0 && layer < file.layers.count ( ) && hops < PSD_LAYERS_MOST; hops++ ) {

		made *= static_cast < float > ( file.layers [ layer ].opacity ) * static_cast < float > ( file.layers [ layer ].fill ) / 65025.0f;
		layer = file.layers [ layer ].parent;

	}

	return made;

}

void image::psd_settle ( psd_file& out ) {

	stock::list < int32_t > waiting;

	for ( int32_t i = 0; i < out.layers.count ( ); i++ ) {

		int32_t section = out.layers [ i ].section;

		if ( section == PSD_SECTION_END ) {

			waiting.push ( -1 );

			continue;

		}

		if ( section == PSD_SECTION_OPEN || section == PSD_SECTION_CLOSED ) {

			while ( !waiting.empty ( ) && waiting.back ( ) >= 0 ) {

				out.layers [ waiting.back ( ) ].parent = i;
				waiting.pop ( );

			}

			if ( !waiting.empty ( ) )
				waiting.pop ( );

		}

		waiting.push ( i );

	}

}

bool image::psd_shown ( const psd_file& file, int32_t layer ) {

	for ( int32_t hops = 0; layer >= 0 && layer < file.layers.count ( ) && hops < PSD_LAYERS_MOST; hops++ ) {

		if ( ( file.layers [ layer ].flags & PSD_FLAG_HIDDEN ) != 0 )
			return false;

		layer = file.layers [ layer ].parent;

	}

	return true;

}

bool image::psd_pixel_layer ( const psd_layer& layer ) {

	return layer.section == PSD_SECTION_NONE;

}

int32_t image::psd_layer_named ( const psd_file& file, const char* name ) {

	if ( !name )
		return -1;

	stock::text asked ( name );

	if ( asked.starts ( "@" ) ) {

		int32_t index = -1;
		stock::scanned got = stock::scan_number ( asked.get ( ) + 1, asked.size ( ) - 1, index );

		if ( got.fine && got.used == asked.size ( ) - 1 && index >= 0 && index < file.layers.count ( ) && file.layers [ index ].section != PSD_SECTION_END )
			return index;

	}

	for ( int32_t i = 0; i < file.layers.count ( ); i++ )
		if ( file.layers [ i ].section != PSD_SECTION_END && file.layers [ i ].name == asked )
			return i;

	return -1;

}