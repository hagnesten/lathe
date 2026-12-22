#include "films/files/reel/reel.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

films::reel_reader::~reel_reader ( ) {

	stock::destroy ( scratch );

}

bool films::reel_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 4 && stock::read_le32 ( bytes ) == REEL_MARK;

}

void films::reel_head_write ( const reel_head& from, uint8_t* out ) {

	stock::bytes_zero ( out, REEL_HEAD );
	stock::write_le32 ( out, REEL_MARK );
	stock::write_le16 ( out + 4, from.levels > 0 ? REEL_VERSION_TILED : REEL_VERSION );
	out [ 6 ] = static_cast < uint8_t > ( from.shape.chroma );
	out [ 7 ] = static_cast < uint8_t > ( from.shape.matrix );
	out [ 8 ] = from.shape.wide ? 1 : 0;
	out [ 9 ] = from.shape.alpha ? 1 : 0;
	stock::write_le16 ( out + 10, PRESSING_TILE );
	stock::write_le32 ( out + 12, static_cast < uint32_t > ( from.shape.width ) );
	stock::write_le32 ( out + 16, static_cast < uint32_t > ( from.shape.height ) );
	stock::write_le32 ( out + 20, static_cast < uint32_t > ( from.frames ) );
	stock::write_le32 ( out + 24, from.rate );
	stock::write_le32 ( out + 28, from.per );
	stock::write_le64 ( out + 32, static_cast < uint64_t > ( from.index_at ) );
	stock::write_le64 ( out + 40, static_cast < uint64_t > ( from.sound_at ) );
	stock::write_le64 ( out + 48, static_cast < uint64_t > ( from.sound_size ) );
	out [ 56 ] = static_cast < uint8_t > ( from.levels );

}

bool films::reel_head_read ( const uint8_t* from, reel_head& out, stock::text& why ) {

	uint32_t frames = stock::read_le32 ( from + 20 );

	why = stock::text ( "its first bytes are damaged" );
	out = reel_head ( );

	if ( !reel_is ( from, REEL_HEAD ) ) {

		why = stock::text ( "it is no Lathe film" );
		return false;

	}

	bool tiled = stock::read_le16 ( from + 4 ) == REEL_VERSION_TILED;

	if ( ( !tiled && stock::read_le16 ( from + 4 ) != REEL_VERSION ) || stock::read_le16 ( from + 10 ) != PRESSING_TILE ) {

		why = stock::text ( "it was made by a newer Lathe" );
		return false;

	}

	if ( stock::read_le64 ( from + 32 ) == 0 ) {

		why = stock::text ( "it was never finished; convert it again" );
		return false;

	}

	if ( stock::read_le32 ( from + 12 ) > FRAME_SIDE_MOST || stock::read_le32 ( from + 16 ) > FRAME_SIDE_MOST || frames == 0 || frames > REEL_FRAMES_MOST || from [ 8 ] > 1 || from [ 9 ] > 1 )
		return false;

	out.shape.chroma = static_cast < frame_chroma > ( from [ 6 ] );
	out.shape.matrix = static_cast < frame_matrix > ( from [ 7 ] );
	out.shape.wide = from [ 8 ] == 1;
	out.shape.alpha = from [ 9 ] == 1;
	out.shape.width = static_cast < int32_t > ( stock::read_le32 ( from + 12 ) );
	out.shape.height = static_cast < int32_t > ( stock::read_le32 ( from + 16 ) );
	out.frames = static_cast < int32_t > ( frames );
	out.rate = stock::read_le32 ( from + 24 );
	out.per = stock::read_le32 ( from + 28 );
	out.index_at = static_cast < int64_t > ( stock::read_le64 ( from + 32 ) );
	out.sound_at = static_cast < int64_t > ( stock::read_le64 ( from + 40 ) );
	out.sound_size = static_cast < int64_t > ( stock::read_le64 ( from + 48 ) );
	out.levels = tiled ? from [ 56 ] : 0;

	if ( !frame_shape_fine ( out.shape ) || out.rate == 0 || out.rate > REEL_RATE_MOST || out.per == 0 || out.per > REEL_RATE_MOST || out.index_at < REEL_HEAD || out.sound_at < 0 || out.sound_size < 0 || out.levels != ( tiled ? reel_levels ( out.shape ) : 0 ) )
		return false;

	why = stock::text ( );

	return true;

}

bool films::reel_start ( reel_writer& to, const stock::text& path, const frame_shape& shape, uint32_t rate, uint32_t per, bool tiled, stock::text& why ) {

	uint8_t head [ REEL_HEAD ] = { };

	reel_drop ( to );
	to.head = reel_head ( );
	to.head.shape = shape;
	to.head.rate = rate;
	to.head.per = per;
	to.head.levels = tiled ? reel_levels ( shape ) : 0;
	to.path = path;
	to.unfinished = stock::writer ( ).add ( path ).add ( ".unfinished" ).take ( );
	to.places.clear ( );
	to.last.clear ( );
	to.smaller.clear ( );
	to.smaller.resize ( stock::max ( to.head.levels - 1, 0 ) );
	to.at = 0;

	if ( !frame_shape_fine ( shape ) || rate == 0 || rate > REEL_RATE_MOST || per == 0 || per > REEL_RATE_MOST ) {

		why = stock::text ( "a film cannot have that size or speed" );
		return false;

	}

	if ( to.file.open ( to.unfinished, os::file_mode::CREATE ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );
		return false;

	}

	return reel_put ( to, head, REEL_HEAD, why );

}

bool films::reel_put ( reel_writer& to, const void* bytes, int64_t size, stock::text& why ) {

	if ( to.file.write ( bytes, size ) == os::file_error::NONE ) {

		to.at += size;
		return true;

	}

	why = stock::writer ( ).add ( "cannot write " ).add ( to.path ).add ( "; is the disk full?" ).take ( );
	reel_drop ( to );

	return false;

}

bool films::reel_add ( reel_writer& to, const frame& one, int32_t quality, jobs::pool& on, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !frame_shape_same ( one.shape, to.head.shape ) || to.places.count ( ) >= REEL_FRAMES_MOST ) {

		why = stock::text ( to.places.count ( ) >= REEL_FRAMES_MOST ? "a film has at most 16777216 frames" : "all pictures of a film have to be the same size" );
		reel_drop ( to );
		return false;

	}

	stock::list < const frame* > levels;

	for ( int32_t i = 0; i < to.smaller.count ( ); i++ ) {

		if ( !frame_halve ( i == 0 ? one : to.smaller [ i - 1 ], to.smaller [ i ] ) ) {

			why = stock::text ( "there is not enough memory for its smaller sizes" );
			reel_drop ( to );
			return false;

		}

	}

	for ( int32_t i = to.smaller.count ( ) - 1; i >= 0; i-- )
		levels.push ( &to.smaller [ i ] );

	levels.push ( &one );

	int64_t head = press_frames ( levels, quality, on, bytes );

	if ( !to.places.empty ( ) && bytes.count ( ) == to.last.count ( ) && stock::bytes_equal ( bytes.data ( ), to.last.data ( ), bytes.count ( ) ) ) {

		to.places.push ( reel_place ( to.places.back ( ) ) );
		return true;

	}

	to.places.push ( reel_place { to.at, bytes.count ( ), head } );
	to.last = stock::move ( bytes );

	return reel_put ( to, to.last.data ( ), to.last.count ( ), why );

}

bool films::reel_finish ( reel_writer& to, const stock::list < uint8_t >& sound, stock::text& why ) {

	stock::list < uint8_t > index;
	uint8_t head [ REEL_HEAD ];

	if ( to.places.empty ( ) ) {

		why = stock::text ( "there are no pictures to make a film of" );
		reel_drop ( to );
		return false;

	}

	to.head.sound_at = sound.empty ( ) ? 0 : to.at;
	to.head.sound_size = sound.count ( );

	if ( !sound.empty ( ) && !reel_put ( to, sound.data ( ), sound.count ( ), why ) )
		return false;

	to.head.index_at = to.at;
	to.head.frames = to.places.count ( );
	int32_t each = to.head.levels > 0 ? REEL_PLACE_TILED : REEL_PLACE;

	index.resize ( to.places.count ( ) * each );

	for ( int32_t i = 0; i < to.places.count ( ); i++ ) {

		stock::write_le64 ( index.data ( ) + i * each, static_cast < uint64_t > ( to.places [ i ].at ) );
		stock::write_le32 ( index.data ( ) + i * each + 8, static_cast < uint32_t > ( to.places [ i ].size ) );

		if ( to.head.levels > 0 )
			stock::write_le32 ( index.data ( ) + i * each + 12, static_cast < uint32_t > ( to.places [ i ].head ) );

	}

	reel_head_write ( to.head, head );

	if ( !reel_put ( to, index.data ( ), index.count ( ), why ) )
		return false;

	bool fine = to.file.write_at ( 0, head, REEL_HEAD ) == os::file_error::NONE && to.file.flush ( ) == os::file_error::NONE;

	to.file.close ( );
	fine = fine && os::file_rename ( to.unfinished, to.path, true ) == os::file_error::NONE;

	if ( !fine )
		why = stock::writer ( ).add ( "cannot write " ).add ( to.path ).add ( "; another program may have it open" ).take ( );

	reel_drop ( to );

	return fine;

}

void films::reel_drop ( reel_writer& to ) {

	to.file.close ( );

	if ( !to.unfinished.empty ( ) && os::file_exists ( to.unfinished ) )
		os::file_remove ( to.unfinished );

	to.unfinished = stock::text ( );

}

bool films::reel_take ( const sound::supply& from, int64_t at, int64_t size, stock::list < uint8_t >& out ) {

	int64_t whole = 0;
	int64_t got = 0;

	if ( at < 0 || size < 0 || size > REEL_FRAME_MOST || from.size ( whole ) != os::file_error::NONE || at > whole || size > whole - at )
		return false;

	out.resize ( static_cast < int32_t > ( size ) );

	return size == 0 || ( from.read_at ( at, out.data ( ), size, got ) == os::file_error::NONE && got == size );

}

bool films::reel_open ( reel_reader& to, const sound::supply& from, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !reel_take ( from, 0, REEL_HEAD, bytes ) ) {

		why = stock::text ( "it is no Lathe film" );
		return false;

	}

	if ( !reel_head_read ( bytes.data ( ), to.head, why ) )
		return false;

	int32_t each = to.head.levels > 0 ? REEL_PLACE_TILED : REEL_PLACE;

	if ( !reel_take ( from, to.head.index_at, static_cast < int64_t > ( to.head.frames ) * each, bytes ) ) {

		why = stock::text ( "it is cut short" );
		return false;

	}

	to.opened = -1;
	to.places.clear ( );
	to.places.reserve ( to.head.frames );

	for ( int32_t i = 0; i < to.head.frames; i++ )
		to.places.push ( reel_place { static_cast < int64_t > ( stock::read_le64 ( bytes.data ( ) + i * each ) ), stock::read_le32 ( bytes.data ( ) + i * each + 8 ), to.head.levels > 0 ? stock::read_le32 ( bytes.data ( ) + i * each + 12 ) : 0 } );

	if ( !to.scratch )
		to.scratch = stock::create < press_scratch > ( stock::memory_tag::ASSETS );

	return true;

}

bool films::reel_read ( reel_reader& of, const sound::supply& from, int32_t which, jobs::pool& on, frame& out, stock::text& why ) {

	const reel_place& place = of.places [ stock::clamp ( which, 0, of.head.frames - 1 ) ];

	if ( of.head.levels > 0 )
		return reel_read_part ( of, from, which, reel_whole ( of.head.shape, 0 ), on, out, why );

	if ( !frame_shape_same ( out.shape, of.head.shape ) && !frame_make ( out, of.head.shape ) )
		return false;

	if ( !reel_take ( from, place.at, place.size, of.bytes ) ) {

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " cannot be read" ).take ( );
		return false;

	}

	if ( !unpress_frame ( of.bytes.data ( ), of.bytes.count ( ), *of.scratch, on, out, why ) ) {

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " is damaged" ).take ( );
		return false;

	}

	out.time = reel_time ( of.head, which );

	return true;

}

int32_t films::reel_levels ( const frame_shape& shape ) {

	int32_t levels = 1;

	for ( int32_t side = stock::max ( shape.width, shape.height ); side > PRESSING_TILE; side >>= 1 )
		levels++;

	return levels;

}

int32_t films::reel_first ( const reel_head& head, int32_t level ) {

	int32_t before = 0;

	for ( int32_t i = head.levels - 1; i > level; i-- )
		before += press_count ( frame_level ( head.shape, i ) );

	return before;

}

films::reel_part films::reel_whole ( const frame_shape& shape, int32_t level ) {

	frame_shape here = frame_level ( shape, level );

	return reel_part { level, 0, 0, press_across ( here.width ), press_across ( here.height ) };

}

films::frame_shape films::reel_part_shape ( const frame_shape& shape, const reel_part& part ) {

	frame_shape here = frame_level ( shape, part.level );

	here.width = stock::min ( here.width - part.left * PRESSING_TILE, part.across * PRESSING_TILE );
	here.height = stock::min ( here.height - part.top * PRESSING_TILE, part.down * PRESSING_TILE );

	return here;

}

bool films::reel_open_frame ( reel_reader& of, const sound::supply& from, int32_t which, stock::text& why ) {

	int32_t at = stock::clamp ( which, 0, of.head.frames - 1 );
	const reel_place& place = of.places [ at ];
	int64_t head = 0;

	if ( of.opened == at )
		return true;

	of.opened = -1;

	if ( place.head > place.size || !reel_take ( from, place.at, place.head, of.block ) ) {

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " cannot be read" ).take ( );
		return false;

	}

	if ( !press_head_read ( of.block.data ( ), of.block.count ( ), reel_first ( of.head, -1 ), *of.scratch, of.opened_opaque, head ) || head != place.head || of.scratch->places.back ( ) != place.size - head ) {

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " is damaged" ).take ( );
		return false;

	}

	of.opened = at;

	return true;

}

bool films::reel_gather ( reel_reader& of, const sound::supply& from, const reel_place& place, const reel_part& part ) {

	const stock::list < int64_t >& places = of.scratch->places;
	stock::list < press_piece >& pieces = of.scratch->pieces;
	int32_t wide = press_across ( frame_level ( of.head.shape, part.level ).width );
	int32_t first = reel_first ( of.head, part.level ) + part.top * wide + part.left;
	int64_t begin = places [ first ];
	int64_t end = begin;

	of.bytes.clear ( );
	pieces.clear ( );

	for ( int32_t row = 0; row <= part.down; row++ ) {

		int64_t next = row < part.down ? places [ first + row * wide ] : end + REEL_GAP + 1;

		if ( next - end > REEL_GAP ) {

			if ( !reel_take ( from, place.at + place.head + begin, end - begin, of.block ) )
				return false;

			of.bytes.add ( of.block.data ( ), of.block.count ( ) );
			begin = next;

		}

		if ( row == part.down )
			break;

		int64_t base = of.bytes.count ( ) - begin;

		for ( int32_t i = 0; i < part.across; i++ ) {

			int64_t at = places [ first + row * wide + i ];

			pieces.push ( press_piece { part.left + i, part.top + row, base + at, places [ first + row * wide + i + 1 ] - at } );

		}

		end = places [ first + row * wide + part.across ];

	}

	return true;

}

bool films::reel_read_part ( reel_reader& of, const sound::supply& from, int32_t which, const reel_part& part, jobs::pool& on, frame& out, stock::text& why ) {

	frame_shape shape = reel_part_shape ( of.head.shape, part );

	if ( !reel_open_frame ( of, from, which, why ) || ( !frame_shape_same ( out.shape, shape ) && !frame_make ( out, shape ) ) )
		return false;

	if ( !reel_gather ( of, from, of.places [ of.opened ], part ) ) {

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " cannot be read" ).take ( );
		return false;

	}

	out.opaque = !shape.alpha || of.opened_opaque;

	if ( !press_pieces_join ( *of.scratch, of.bytes.data ( ), of.scratch->pieces, frame_level ( of.head.shape, part.level ), part.left, part.top, on, out ) ) {

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " is damaged" ).take ( );
		return false;

	}

	out.time = reel_time ( of.head, which );

	return true;

}

int32_t films::reel_at ( const reel_head& head, double time ) {

	double at = stock::floor ( time * head.rate / head.per + 0.0001 );

	return at <= 0.0 ? 0 : at >= head.frames - 1 ? head.frames - 1 : stock::to_int32 ( at );

}

double films::reel_time ( const reel_head& head, int32_t which ) {

	return static_cast < double > ( which ) * head.per / head.rate;

}