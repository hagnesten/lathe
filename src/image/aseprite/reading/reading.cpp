#include "image/aseprite/reading/reading.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

uint8_t image::aseprite_reader::byte ( ) {

	if ( !has ( 1 ) ) {

		short_read = true;

		return 0;

	}

	return bytes [ at++ ];

}

uint16_t image::aseprite_reader::word ( ) {

	if ( !has ( 2 ) ) {

		short_read = true;
		at = end;

		return 0;

	}

	uint16_t value = stock::read_le16 ( bytes + at );

	at += 2;

	return value;

}

int16_t image::aseprite_reader::short_word ( ) {

	return static_cast < int16_t > ( word ( ) );

}

uint32_t image::aseprite_reader::dword ( ) {

	if ( !has ( 4 ) ) {

		short_read = true;
		at = end;

		return 0;

	}

	uint32_t value = stock::read_le32 ( bytes + at );

	at += 4;

	return value;

}

int32_t image::aseprite_reader::long_word ( ) {

	return static_cast < int32_t > ( dword ( ) );

}

stock::text image::aseprite_reader::string ( ) {

	uint16_t size = word ( );

	if ( !has ( size ) ) {

		short_read = true;
		at = end;

		return stock::text ( );

	}

	stock::text made ( reinterpret_cast < const char* > ( bytes + at ), size );

	at += size;

	return made;

}

void image::aseprite_reader::skip ( int64_t amount ) {

	if ( !has ( amount ) ) {

		short_read = true;
		at = end;

		return;

	}

	at += amount;

}

bool image::aseprite_reader::has ( int64_t amount ) const {

	return amount >= 0 && end - at >= amount;

}

bool image::aseprite_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= ASEPRITE_HEAD && stock::read_le16 ( bytes + 4 ) == ASEPRITE_MAGIC;

}

bool image::aseprite_fail ( int64_t at, const char* what, stock::text& why ) {

	why = stock::text ( stock::writer ( ).add ( "at byte " ).number ( at ).add ( ": " ).add ( what ).get ( ) );

	return false;

}

int32_t image::aseprite_pixel_bytes ( int32_t depth ) {

	return depth == 32 ? 4 : depth == 16 ? 2 : depth == 8 ? 1 : 0;

}

bool image::aseprite_read ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why ) {

	out = aseprite_file ( );

	if ( !bytes || size < ASEPRITE_HEAD ) {

		why = stock::text ( "the file is shorter than an Aseprite header" );

		return false;

	}

	if ( !aseprite_is ( bytes, size ) ) {

		why = stock::text ( "the file is not an Aseprite file: its magic number is wrong" );

		return false;

	}

	int64_t declared = stock::read_le32 ( bytes );

	if ( declared > size ) {

		why = stock::text ( stock::writer ( ).add ( "the file is cut short: its header says " ).number ( declared ).add ( " bytes but it has " ).number ( size ).get ( ) );

		return false;

	}

	int64_t end = declared >= ASEPRITE_HEAD ? declared : size;
	int32_t frames = stock::read_le16 ( bytes + 6 );

	out.width = stock::read_le16 ( bytes + 8 );
	out.height = stock::read_le16 ( bytes + 10 );
	out.depth = stock::read_le16 ( bytes + 12 );
	out.flags = stock::read_le32 ( bytes + 14 );
	out.transparent = bytes [ 28 ];
	out.colors = stock::read_le16 ( bytes + 32 );
	out.pixel_width = bytes [ 34 ] ? bytes [ 34 ] : 1;
	out.pixel_height = bytes [ 35 ] ? bytes [ 35 ] : 1;

	if ( aseprite_pixel_bytes ( out.depth ) == 0 ) {

		why = stock::text ( stock::writer ( ).add ( "the color depth is " ).number ( out.depth ).add ( " bits; Aseprite files are 32 (RGBA), 16 (grayscale) or 8 (indexed)" ).get ( ) );

		return false;

	}

	if ( out.width <= 0 || out.height <= 0 || out.width > ASEPRITE_SIDE_MOST || out.height > ASEPRITE_SIDE_MOST || static_cast < int64_t > ( out.width ) * out.height > ASEPRITE_PIXELS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the canvas is " ).number ( out.width ).letter ( 'x' ).number ( out.height ).add ( "; Lathe reads canvases from 1x1 up to 16,777,216 pixels" ).get ( ) );

		return false;

	}

	if ( frames <= 0 || frames > ASEPRITE_FRAMES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the file has " ).number ( frames ).add ( " frames; Lathe reads 1 to 4096" ).get ( ) );

		return false;

	}

	aseprite_run run;
	int64_t at = ASEPRITE_HEAD;
	int64_t chunks_seen = 0;

	run.out = &out;

	for ( int32_t f = 0; f < frames; f++ ) {

		if ( end - at < ASEPRITE_FRAME_HEAD )
			return aseprite_fail ( at, stock::writer ( ).add ( "frame " ).number ( f ).add ( " is cut short" ).get ( ), why );

		int64_t frame_size = stock::read_le32 ( bytes + at );
		uint16_t magic = stock::read_le16 ( bytes + at + 4 );
		uint32_t old_chunks = stock::read_le16 ( bytes + at + 6 );
		uint32_t new_chunks = stock::read_le32 ( bytes + at + 12 );
		uint32_t chunks = new_chunks != 0 ? new_chunks : old_chunks;

		if ( magic != ASEPRITE_FRAME_MAGIC )
			return aseprite_fail ( at, stock::writer ( ).add ( "frame " ).number ( f ).add ( " does not start with the frame magic number" ).get ( ), why );

		if ( frame_size < ASEPRITE_FRAME_HEAD || frame_size > end - at )
			return aseprite_fail ( at, stock::writer ( ).add ( "frame " ).number ( f ).add ( " claims " ).number ( frame_size ).add ( " bytes, more than the file has left" ).get ( ), why );

		aseprite_frame made;

		made.duration = stock::read_le16 ( bytes + at + 8 );
		made.first_cel = out.cels.count ( );
		out.frames.push ( made );
		run.frame = f;

		int64_t frame_end = at + frame_size;
		int64_t chunk_at = at + ASEPRITE_FRAME_HEAD;

		for ( uint32_t c = 0; c < chunks; c++ ) {

			if ( ++chunks_seen > ASEPRITE_CHUNKS_MOST )
				return aseprite_fail ( chunk_at, "the file has more than 1,048,576 chunks", why );

			if ( frame_end - chunk_at < ASEPRITE_CHUNK_HEAD )
				return aseprite_fail ( chunk_at, stock::writer ( ).add ( "frame " ).number ( f ).add ( " ends before its chunk " ).number ( c ).get ( ), why );

			int64_t chunk_size = stock::read_le32 ( bytes + chunk_at );
			uint16_t kind = stock::read_le16 ( bytes + chunk_at + 4 );

			if ( chunk_size < ASEPRITE_CHUNK_HEAD || chunk_size > frame_end - chunk_at )
				return aseprite_fail ( chunk_at, stock::writer ( ).add ( "a chunk of type 0x" ).hex ( kind, 4 ).add ( " claims " ).number ( chunk_size ).add ( " bytes, more than its frame has left" ).get ( ), why );

			aseprite_reader in;

			in.bytes = bytes;
			in.at = chunk_at + ASEPRITE_CHUNK_HEAD;
			in.end = chunk_at + chunk_size;

			if ( !aseprite_chunk ( run, kind, in, why ) ) {

				if ( why.empty ( ) )
					return aseprite_fail ( chunk_at, stock::writer ( ).add ( "a chunk of type 0x" ).hex ( kind, 4 ).add ( " is damaged" ).get ( ), why );

				return aseprite_fail ( chunk_at, why.get ( ), why );

			}

			if ( in.short_read )
				return aseprite_fail ( chunk_at, stock::writer ( ).add ( "a chunk of type 0x" ).hex ( kind, 4 ).add ( " is cut short" ).get ( ), why );

			chunk_at += chunk_size;

		}

		out.frames.back ( ).cel_count = out.cels.count ( ) - out.frames.back ( ).first_cel;
		at = frame_end;

	}

	if ( !run.fresh_palette && run.old_count > 0 ) {

		for ( int32_t i = 0; i < 256; i++ )
			for ( int32_t c = 0; c < 4; c++ )
				out.palette [ i ] [ c ] = run.old_palette [ i ] [ c ];

		out.palette_count = run.old_count;

	}

	return aseprite_settle ( out, why );

}

bool image::aseprite_chunk ( aseprite_run& run, uint16_t kind, aseprite_reader& in, stock::text& why ) {

	switch ( kind ) {

		case ASEPRITE_CHUNK_OLD_PALETTE:
			return aseprite_old_palette ( run, in, false, why );

		case ASEPRITE_CHUNK_OLD_PALETTE_SMALL:
			return aseprite_old_palette ( run, in, true, why );

		case ASEPRITE_CHUNK_LAYER:
			return aseprite_layer_chunk ( run, in, why );

		case ASEPRITE_CHUNK_CEL:
			return aseprite_cel_chunk ( run, in, why );

		case ASEPRITE_CHUNK_TAGS:
			return aseprite_tags_chunk ( run, in, why );

		case ASEPRITE_CHUNK_PALETTE:
			return aseprite_palette_chunk ( run, in, why );

		case ASEPRITE_CHUNK_USER:
			return aseprite_user_chunk ( run, in, why );

		case ASEPRITE_CHUNK_SLICE:
			return aseprite_slice_chunk ( run, in, why );

		case ASEPRITE_CHUNK_TILESET:
			return aseprite_tileset_chunk ( run, in, why );

		default:
			return true;

	}

}

bool image::aseprite_layer_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;

	if ( out.layers.count ( ) >= ASEPRITE_LAYERS_MOST ) {

		why = stock::writer ( ).add ( "the file has more than " ).number ( ASEPRITE_LAYERS_MOST ).add ( " layers" ).take ( );

		return false;

	}

	aseprite_layer made;

	made.flags = in.word ( );
	made.kind = in.word ( );
	made.level = in.word ( );
	in.word ( );
	in.word ( );
	made.blend = in.word ( );
	made.opacity = in.byte ( );
	in.skip ( 3 );
	made.name = in.string ( );

	if ( made.kind == ASEPRITE_KIND_TILEMAP )
		made.tileset = in.dword ( );

	if ( ( out.flags & ASEPRITE_LAYER_UUID ) != 0 && in.has ( 16 ) )
		in.skip ( 16 );

	if ( made.kind > ASEPRITE_KIND_TILEMAP ) {

		why = stock::text ( stock::writer ( ).add ( "layer " ).add ( made.name ).add ( " is of an unknown type " ).number ( made.kind ).get ( ) );

		return false;

	}

	if ( ( out.flags & ASEPRITE_OPACITY_VALID ) == 0 )
		made.opacity = 255;

	out.layers.push ( made );
	run.target = aseprite_target::LAYER;
	run.target_index = out.layers.count ( ) - 1;

	return true;

}

bool image::aseprite_cel_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;
	aseprite_cel made;
	int32_t bytes = aseprite_pixel_bytes ( out.depth );

	made.frame = run.frame;
	made.layer = in.word ( );
	made.x = in.short_word ( );
	made.y = in.short_word ( );
	made.opacity = in.byte ( );

	uint16_t kind = in.word ( );

	made.z = in.short_word ( );
	in.skip ( 5 );

	if ( made.layer >= out.layers.count ( ) ) {

		why = stock::text ( stock::writer ( ).add ( "a cel in frame " ).number ( run.frame ).add ( " names layer " ).number ( made.layer ).add ( " but the file has " ).number ( out.layers.count ( ) ).add ( " layers" ).get ( ) );

		return false;

	}

	if ( kind > 3 ) {

		why = stock::text ( stock::writer ( ).add ( "a cel in frame " ).number ( run.frame ).add ( " is of an unknown type " ).number ( kind ).get ( ) );

		return false;

	}

	made.kind = static_cast < aseprite_cel_kind > ( kind );

	if ( made.kind == aseprite_cel_kind::LINKED ) {

		made.linked = in.word ( );

		if ( made.linked >= run.frame ) {

			why = stock::text ( stock::writer ( ).add ( "a cel in frame " ).number ( run.frame ).add ( " links to frame " ).number ( made.linked ).add ( ", which is not an earlier one" ).get ( ) );

			return false;

		}

	} else {

		made.width = in.word ( );
		made.height = in.word ( );

		if ( static_cast < int64_t > ( made.width ) * made.height > ASEPRITE_PIXELS_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "a cel in frame " ).number ( run.frame ).add ( " is " ).number ( made.width ).letter ( 'x' ).number ( made.height ).add ( ", more than 16,777,216 pixels" ).get ( ) );

			return false;

		}

		if ( made.kind == aseprite_cel_kind::TILEMAP ) {

			made.tile_bits = in.word ( );
			made.tile_mask = in.dword ( );
			made.flip_x = in.dword ( );
			made.flip_y = in.dword ( );
			made.flip_diagonal = in.dword ( );
			in.skip ( 10 );

			if ( made.tile_bits != 8 && made.tile_bits != 16 && made.tile_bits != 32 ) {

				why = stock::text ( stock::writer ( ).add ( "a tilemap cel uses " ).number ( made.tile_bits ).add ( " bits a tile; Aseprite uses 8, 16 or 32" ).get ( ) );

				return false;

			}

			bytes = made.tile_bits / 8;

		}

		int64_t expected = static_cast < int64_t > ( made.width ) * made.height * bytes;

		if ( !aseprite_pixels ( run, in, expected, made.kind != aseprite_cel_kind::RAW, made.data, why ) )
			return false;

	}

	out.cels.push ( stock::move ( made ) );
	run.target = aseprite_target::CEL;
	run.target_index = out.cels.count ( ) - 1;

	return true;

}

bool image::aseprite_pixels ( aseprite_run& run, aseprite_reader& in, int64_t expected, bool packed, stock::list < uint8_t >& out, stock::text& why ) {

	if ( run.inflated + expected > ASEPRITE_BYTES_MOST ) {

		why = stock::text ( "the file's pixels come to more than 512 MB" );

		return false;

	}

	run.inflated += expected;
	out.clear ( );

	if ( expected == 0 )
		return true;

	if ( !packed ) {

		if ( !in.has ( expected ) ) {

			why = stock::text ( stock::writer ( ).add ( "a cel's raw pixels need " ).number ( expected ).add ( " bytes but its chunk has " ).number ( in.end - in.at ).get ( ) );

			return false;

		}

		out.add ( in.bytes + in.at, static_cast < int32_t > ( expected ) );
		in.at += expected;

		return true;

	}

	stock::inflate_error failed = stock::inflate_zlib ( in.bytes + in.at, in.end - in.at, out, expected );

	if ( failed != stock::inflate_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "compressed pixels do not inflate: " ).add ( stock::inflate_error_name ( failed ) ).get ( ) );

		return false;

	}

	if ( out.count ( ) != expected ) {

		why = stock::text ( stock::writer ( ).add ( "compressed pixels inflate to " ).number ( out.count ( ) ).add ( " bytes where " ).number ( expected ).add ( " were expected" ).get ( ) );

		return false;

	}

	in.at = in.end;

	return true;

}

bool image::aseprite_old_palette ( aseprite_run& run, aseprite_reader& in, bool small, stock::text& why ) {

	uint16_t packets = in.word ( );
	int32_t index = 0;

	for ( uint16_t p = 0; p < packets && !in.short_read; p++ ) {

		index += in.byte ( );

		int32_t count = in.byte ( );

		if ( count == 0 )
			count = 256;

		if ( index + count > 256 ) {

			why = stock::text ( "an old palette chunk names colors past 256" );

			return false;

		}

		for ( int32_t i = 0; i < count; i++ ) {

			for ( int32_t c = 0; c < 3; c++ ) {

				uint8_t value = in.byte ( );

				if ( small ) {

					value &= 63;
					value = static_cast < uint8_t > ( ( value << 2 ) | ( value >> 4 ) );

				}

				run.old_palette [ index + i ] [ c ] = value;

			}

			run.old_palette [ index + i ] [ 3 ] = 255;

		}

		index += count;
		run.old_count = stock::max ( run.old_count, index );

	}

	if ( run.frame == 0 )
		run.target = aseprite_target::SPRITE;

	return true;

}

bool image::aseprite_palette_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;
	uint32_t size = in.dword ( );
	uint32_t first = in.dword ( );
	uint32_t last = in.dword ( );

	in.skip ( 8 );

	if ( first > last || last >= 65536 || size > 65536 ) {

		why = stock::text ( stock::writer ( ).add ( "a palette chunk changes colors " ).natural ( first ).add ( " to " ).natural ( last ).add ( " of " ).natural ( size ).get ( ) );

		return false;

	}

	for ( uint32_t i = first; i <= last && !in.short_read; i++ ) {

		uint16_t flags = in.word ( );
		uint8_t color [ 4 ] = { in.byte ( ), in.byte ( ), in.byte ( ), in.byte ( ) };

		if ( ( flags & 1 ) != 0 )
			in.string ( );

		if ( i < 256 )
			for ( int32_t c = 0; c < 4; c++ )
				out.palette [ i ] [ c ] = color [ c ];

	}

	out.palette_count = static_cast < int32_t > ( stock::min < uint32_t > ( size, 256u ) );
	run.fresh_palette = true;

	if ( run.frame == 0 )
		run.target = aseprite_target::SPRITE;

	return true;

}

bool image::aseprite_tags_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;
	uint16_t count = in.word ( );

	in.skip ( 8 );

	for ( uint16_t t = 0; t < count && !in.short_read; t++ ) {

		aseprite_tag made;

		made.from = in.word ( );
		made.to = in.word ( );
		made.direction = in.byte ( );
		made.repeat = in.word ( );
		in.skip ( 6 );
		made.color [ 0 ] = in.byte ( );
		made.color [ 1 ] = in.byte ( );
		made.color [ 2 ] = in.byte ( );
		in.byte ( );
		made.name = in.string ( );

		if ( in.short_read )
			break;

		if ( made.from > made.to || made.to >= ASEPRITE_FRAMES_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "tag " ).add ( made.name ).add ( " runs from frame " ).number ( made.from ).add ( " to " ).number ( made.to ).get ( ) );

			return false;

		}

		if ( made.direction > ASEPRITE_PING_PONG_REVERSE ) {

			why = stock::text ( stock::writer ( ).add ( "tag " ).add ( made.name ).add ( " plays in an unknown direction " ).number ( made.direction ).get ( ) );

			return false;

		}

		out.tags.push ( made );

	}

	run.target = aseprite_target::TAG;
	run.target_index = out.tags.count ( ) - count;

	return true;

}

bool image::aseprite_user_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;
	aseprite_user made;
	uint32_t flags = in.dword ( );

	if ( ( flags & 1 ) != 0 )
		made.text = in.string ( );

	if ( ( flags & 2 ) != 0 ) {

		made.colored = true;

		for ( int32_t c = 0; c < 4; c++ )
			made.color [ c ] = in.byte ( );

	}

	if ( ( flags & 4 ) != 0 ) {

		uint32_t size = in.dword ( );

		if ( size < 4 ) {

			why = stock::text ( "a user data chunk's properties claim fewer than 4 bytes" );

			return false;

		}

		in.skip ( static_cast < int64_t > ( size ) - 4 );

	}

	switch ( run.target ) {

		case aseprite_target::SPRITE:
			out.user = made;
			break;

		case aseprite_target::LAYER:
			if ( run.target_index >= 0 && run.target_index < out.layers.count ( ) )
				out.layers [ run.target_index ].user = made;
			break;

		case aseprite_target::CEL:
			if ( run.target_index >= 0 && run.target_index < out.cels.count ( ) )
				out.cels [ run.target_index ].user = made;
			break;

		case aseprite_target::TAG:
			if ( run.target_index >= 0 && run.target_index < out.tags.count ( ) )
				out.tags [ run.target_index ].user = made;
			run.target_index++;
			break;

		case aseprite_target::SLICE:
			if ( run.target_index >= 0 && run.target_index < out.slices.count ( ) )
				out.slices [ run.target_index ].user = made;
			break;

		case aseprite_target::TILESET:
			if ( run.target_index >= 0 && run.target_index < out.tilesets.count ( ) )
				out.tilesets [ run.target_index ].user = made;
			break;

		default:
			break;

	}

	return true;

}

bool image::aseprite_slice_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;
	aseprite_slice made;
	uint32_t keys = in.dword ( );

	made.flags = in.dword ( );
	in.dword ( );
	made.name = in.string ( );

	if ( keys > ASEPRITE_FRAMES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "slice " ).add ( made.name ).add ( " has " ).natural ( keys ).add ( " keys, more than the frames it could have" ).get ( ) );

		return false;

	}

	for ( uint32_t k = 0; k < keys && !in.short_read; k++ ) {

		aseprite_slice_key key;

		key.frame = static_cast < int32_t > ( in.dword ( ) );
		key.x = in.long_word ( );
		key.y = in.long_word ( );
		key.width = static_cast < int32_t > ( stock::min < uint32_t > ( in.dword ( ), 0x7FFFFFFFu ) );
		key.height = static_cast < int32_t > ( stock::min < uint32_t > ( in.dword ( ), 0x7FFFFFFFu ) );

		if ( ( made.flags & ASEPRITE_SLICE_NINE ) != 0 ) {

			key.center [ 0 ] = in.long_word ( );
			key.center [ 1 ] = in.long_word ( );
			key.center [ 2 ] = static_cast < int32_t > ( stock::min < uint32_t > ( in.dword ( ), 0x7FFFFFFFu ) );
			key.center [ 3 ] = static_cast < int32_t > ( stock::min < uint32_t > ( in.dword ( ), 0x7FFFFFFFu ) );

		}

		if ( ( made.flags & ASEPRITE_SLICE_PIVOT ) != 0 ) {

			key.pivot [ 0 ] = in.long_word ( );
			key.pivot [ 1 ] = in.long_word ( );

		}

		made.keys.push ( key );

	}

	out.slices.push ( stock::move ( made ) );
	run.target = aseprite_target::SLICE;
	run.target_index = out.slices.count ( ) - 1;

	return true;

}

bool image::aseprite_tileset_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why ) {

	aseprite_file& out = *run.out;
	aseprite_tileset made;

	made.id = in.dword ( );
	made.flags = in.dword ( );
	made.count = static_cast < int32_t > ( stock::min < uint32_t > ( in.dword ( ), 0x7FFFFFFFu ) );
	made.width = in.word ( );
	made.height = in.word ( );
	made.base = in.short_word ( );
	in.skip ( 14 );
	made.name = in.string ( );

	if ( made.count > ASEPRITE_TILES_MOST || static_cast < int64_t > ( made.width ) * made.height * made.count > ASEPRITE_PIXELS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "tileset " ).add ( made.name ).add ( " holds " ).number ( made.count ).add ( " tiles of " ).number ( made.width ).letter ( 'x' ).number ( made.height ).add ( ", more than Lathe takes" ).get ( ) );

		return false;

	}

	if ( ( made.flags & 1 ) != 0 )
		in.skip ( 8 );

	if ( ( made.flags & 2 ) != 0 ) {

		uint32_t packed = in.dword ( );

		if ( !in.has ( packed ) ) {

			why = stock::text ( "a tileset's compressed pixels run past its chunk" );

			return false;

		}

		aseprite_reader inner = in;

		inner.end = in.at + packed;

		if ( !aseprite_pixels ( run, inner, static_cast < int64_t > ( made.width ) * made.height * made.count * aseprite_pixel_bytes ( out.depth ), true, made.data, why ) )
			return false;

		in.at += packed;

	}

	out.tilesets.push ( stock::move ( made ) );
	run.target = aseprite_target::TILESET;
	run.target_index = out.tilesets.count ( ) - 1;

	return true;

}

bool image::aseprite_settle ( aseprite_file& file, stock::text& why ) {

	int32_t groups [ 64 ] = { };
	int32_t deepest = -1;

	for ( int32_t i = 0; i < file.layers.count ( ); i++ ) {

		aseprite_layer& one = file.layers [ i ];
		int32_t level = stock::min < int32_t > ( one.level, 63 );

		if ( level > deepest + 1 )
			level = deepest + 1;

		one.parent = level > 0 ? groups [ level - 1 ] : -1;

		if ( one.kind == ASEPRITE_KIND_GROUP ) {

			groups [ level ] = i;
			deepest = level;

		} else {

			deepest = level - 1;

		}

	}

	for ( const aseprite_tag& tag : file.tags ) {

		if ( tag.to >= file.frames.count ( ) ) {

			why = stock::text ( stock::writer ( ).add ( "tag " ).add ( tag.name ).add ( " runs to frame " ).number ( tag.to ).add ( " but the file has " ).number ( file.frames.count ( ) ).add ( " frames" ).get ( ) );

			return false;

		}

	}

	return true;

}

const image::aseprite_cel* image::aseprite_cel_at ( const aseprite_file& file, int32_t layer, int32_t frame ) {

	for ( int32_t hops = 0; hops < 8; hops++ ) {

		const aseprite_cel* found = nullptr;

		if ( frame < 0 || frame >= file.frames.count ( ) )
			return nullptr;

		const aseprite_frame& holder = file.frames [ frame ];

		for ( int32_t i = holder.first_cel; i < holder.first_cel + holder.cel_count && i < file.cels.count ( ); i++ ) {

			if ( file.cels [ i ].layer == layer ) {

				found = &file.cels [ i ];

				break;

			}

		}

		if ( !found || found->kind != aseprite_cel_kind::LINKED )
			return found;

		frame = found->linked;

	}

	return nullptr;

}