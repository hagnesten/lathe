#include "tools/profiler/saving/saving.h"
#include "stock/codecs/crc/crc.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "os/files/files/files.h"

uint8_t tools::saving_reader::u8 ( ) {

	if ( left < 1 ) {

		short_read = true;
		left = 0;

		return 0;

	}

	uint8_t value = at [ 0 ];

	at += 1;
	left -= 1;

	return value;

}

uint16_t tools::saving_reader::u16 ( ) {

	if ( left < 2 ) {

		short_read = true;
		left = 0;

		return 0;

	}

	uint16_t value = stock::read_le16 ( at );

	at += 2;
	left -= 2;

	return value;

}

uint32_t tools::saving_reader::u32 ( ) {

	if ( left < 4 ) {

		short_read = true;
		left = 0;

		return 0;

	}

	uint32_t value = stock::read_le32 ( at );

	at += 4;
	left -= 4;

	return value;

}

uint64_t tools::saving_reader::u64 ( ) {

	if ( left < 8 ) {

		short_read = true;
		left = 0;

		return 0;

	}

	uint64_t value = stock::read_le64 ( at );

	at += 8;
	left -= 8;

	return value;

}

int64_t tools::saving_reader::i64 ( ) {

	return static_cast < int64_t > ( u64 ( ) );

}

bool tools::saving_reader::text ( stock::text& out, stock::text& why, const char* what ) {

	uint16_t length = u16 ( );

	if ( short_read || length > left ) {

		short_read = true;
		why = stock::text ( stock::writer ( ).add ( "the file is cut short in " ).add ( what ).get ( ) );

		return false;

	}

	if ( length > SAVING_NAME_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a name in " ).add ( what ).add ( " is " ).number ( length ).add ( " bytes long, more than " ).number ( SAVING_NAME_MOST ).get ( ) );

		return false;

	}

	if ( !stock::utf8_valid ( reinterpret_cast < const char* > ( at ), length ) ) {

		why = stock::text ( stock::writer ( ).add ( "a name in " ).add ( what ).add ( " is not UTF-8" ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; i < length; i++ ) {

		if ( at [ i ] == 0 ) {

			why = stock::text ( stock::writer ( ).add ( "a name in " ).add ( what ).add ( " holds a zero byte" ).get ( ) );

			return false;

		}

	}

	out = stock::text ( reinterpret_cast < const char* > ( at ), length );
	at += length;
	left -= length;

	return true;

}

void tools::saving_u16 ( stock::list < uint8_t >& out, uint16_t value ) {

	uint8_t bytes [ 2 ] = { };

	stock::write_le16 ( bytes, value );
	out.add ( bytes, 2 );

}

void tools::saving_u32 ( stock::list < uint8_t >& out, uint32_t value ) {

	uint8_t bytes [ 4 ] = { };

	stock::write_le32 ( bytes, value );
	out.add ( bytes, 4 );

}

void tools::saving_u64 ( stock::list < uint8_t >& out, uint64_t value ) {

	uint8_t bytes [ 8 ] = { };

	stock::write_le64 ( bytes, value );
	out.add ( bytes, 8 );

}

void tools::saving_text ( stock::list < uint8_t >& out, const stock::text& value ) {

	int32_t length = stock::min ( value.size ( ), SAVING_NAME_MOST );

	saving_u16 ( out, static_cast < uint16_t > ( length ) );
	out.add ( reinterpret_cast < const uint8_t* > ( value.get ( ) ), length );

}

void tools::saving_seal ( stock::list < uint8_t >& bytes ) {

	saving_u32 ( bytes, stock::crc32 ( bytes.data ( ), bytes.count ( ) ) );

}

void tools::saving_write ( const profile_capture& from, stock::list < uint8_t >& out ) {

	int32_t frames = capture_count ( from );
	int32_t tags = stock::min ( from.tags, FRAMES_TAGS );

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( PROFILE_MAGIC ), 8 );
	saving_u32 ( out, PROFILE_VERSION );
	saving_u32 ( out, static_cast < uint32_t > ( frames ) );
	saving_u32 ( out, static_cast < uint32_t > ( from.names.count ( ) ) );
	saving_u32 ( out, static_cast < uint32_t > ( from.lanes.count ( ) ) );
	saving_u32 ( out, static_cast < uint32_t > ( tags ) );
	saving_u32 ( out, 0 );

	for ( const stock::text& name : from.names )
		saving_text ( out, name );

	for ( const capture_lane& lane : from.lanes ) {

		saving_text ( out, lane.name );
		saving_u32 ( out, lane.thread );

	}

	for ( int32_t t = 0; t < tags; t++ )
		saving_text ( out, t < from.tag_names.count ( ) ? from.tag_names [ t ] : stock::text ( ) );

	saving_text ( out, from.gpu_note );
	saving_text ( out, from.network_note );

	for ( int32_t i = 0; i < frames; i++ )
		saving_write_frame ( *capture_at ( from, i ), tags, out );

	saving_seal ( out );

}

void tools::saving_write_frame ( const profile_frame& one, int32_t tags, stock::list < uint8_t >& out ) {

	saving_u64 ( out, one.number );
	saving_u64 ( out, static_cast < uint64_t > ( one.start ) );
	saving_u64 ( out, static_cast < uint64_t > ( one.length ) );
	saving_u64 ( out, static_cast < uint64_t > ( one.counts.draws ) );
	saving_u64 ( out, static_cast < uint64_t > ( one.counts.triangles ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.entities ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.ticks ) );
	saving_u64 ( out, static_cast < uint64_t > ( one.counts.sent ) );
	saving_u64 ( out, static_cast < uint64_t > ( one.counts.received ) );
	saving_u64 ( out, one.counts.gpu_frame );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.links ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.rtt ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.loss ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.snapshot ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.corrections ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.voices ) );
	saving_u32 ( out, static_cast < uint32_t > ( one.counts.silent_voices ) );

	for ( int32_t stage : one.counts.press )
		saving_u32 ( out, static_cast < uint32_t > ( stage ) );

	for ( int64_t left : one.counts.left )
		saving_u64 ( out, static_cast < uint64_t > ( left ) );

	saving_u32 ( out, one.gpu_done ? 1u : 0u );
	saving_u32 ( out, 0 );
	saving_u64 ( out, static_cast < uint64_t > ( one.gpu_length ) );

	for ( int32_t t = 0; t < tags; t++ ) {

		saving_u64 ( out, static_cast < uint64_t > ( one.memory [ t ] ) );
		saving_u64 ( out, static_cast < uint64_t > ( one.blocks [ t ] ) );

	}

	saving_u32 ( out, static_cast < uint32_t > ( one.marks.count ( ) ) );

	for ( const profile_mark& mark : one.marks ) {

		uint8_t packed [ 4 ] = { };

		saving_u64 ( out, static_cast < uint64_t > ( mark.start ) );
		saving_u64 ( out, static_cast < uint64_t > ( mark.length ) );
		saving_u64 ( out, static_cast < uint64_t > ( mark.self ) );
		saving_u32 ( out, static_cast < uint32_t > ( mark.name ) );
		stock::write_le16 ( packed, static_cast < uint16_t > ( mark.lane ) );
		packed [ 2 ] = mark.depth;
		packed [ 3 ] = mark.group;
		out.add ( packed, 4 );
		saving_u32 ( out, mark.value );
		saving_u32 ( out, mark.flags );

	}

	saving_u32 ( out, static_cast < uint32_t > ( one.passes.count ( ) ) );

	for ( const profile_pass& pass : one.passes ) {

		saving_u64 ( out, static_cast < uint64_t > ( pass.start ) );
		saving_u64 ( out, static_cast < uint64_t > ( pass.length ) );
		saving_u32 ( out, static_cast < uint32_t > ( pass.name ) );
		saving_u32 ( out, static_cast < uint32_t > ( pass.depth ) );

	}

	saving_u32 ( out, static_cast < uint32_t > ( one.counts.levels.count ( ) ) );

	for ( const profile_level& level : one.counts.levels ) {

		saving_u32 ( out, static_cast < uint32_t > ( level.name ) );
		saving_u32 ( out, stock::float_bits ( level.decibels ) );

	}

}

bool tools::saving_whole ( const uint8_t* bytes, int64_t size, stock::text& why ) {

	if ( !bytes || size < SAVING_HEADER + 4 ) {

		why = stock::text ( "the file is shorter than a Lathe profile header" );

		return false;

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( bytes [ i ] != static_cast < uint8_t > ( PROFILE_MAGIC [ i ] ) ) {

			why = stock::text ( "this is not a Lathe profile: the magic number is wrong" );

			return false;

		}

	}

	uint32_t version = stock::read_le32 ( bytes + 8 );

	if ( version != PROFILE_VERSION ) {

		why = stock::text ( stock::writer ( ).add ( "the profile is version " ).natural ( version ).add ( "; this Lathe reads version " ).natural ( PROFILE_VERSION ).get ( ) );

		return false;

	}

	uint32_t sealed = stock::read_le32 ( bytes + size - 4 );

	if ( sealed != stock::crc32 ( bytes, size - 4 ) ) {

		why = stock::text ( "the checksum does not match, so the file is damaged" );

		return false;

	}

	return true;

}

bool tools::saving_read ( const uint8_t* bytes, int64_t size, profile_capture& into, stock::text& why ) {

	if ( !saving_whole ( bytes, size, why ) )
		return false;

	saving_reader in;

	in.at = bytes + 12;
	in.left = size - 16;

	uint32_t frames = in.u32 ( );
	uint32_t names = in.u32 ( );
	uint32_t lanes = in.u32 ( );
	uint32_t tags = in.u32 ( );
	uint32_t flags = in.u32 ( );

	if ( frames > FRAMES_RING_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the profile has " ).natural ( frames ).add ( " frames, more than " ).number ( FRAMES_RING_MOST ).get ( ) );

		return false;

	}

	if ( names > SAVING_NAMES_MOST || lanes > SAVING_LANES_MOST || tags > FRAMES_TAGS ) {

		why = stock::text ( stock::writer ( ).add ( "the profile has " ).natural ( names ).add ( " names, " ).natural ( lanes ).add ( " lanes and " ).natural ( tags ).add ( " memory tags, more than Lathe reads" ).get ( ) );

		return false;

	}

	if ( flags != 0 ) {

		why = stock::text ( "the profile sets flags this Lathe does not know" );

		return false;

	}

	capture_reset ( into, stock::max ( 2, static_cast < int32_t > ( frames ) ) );
	into.opened_file = true;
	into.tags = static_cast < int32_t > ( tags );
	into.tag_names.clear ( );

	if ( !saving_read_names ( in, into, names, lanes, why ) )
		return false;

	uint64_t last = 0;

	for ( uint32_t f = 0; f < frames; f++ )
		if ( !saving_read_frame ( in, into, static_cast < int32_t > ( f ), static_cast < int32_t > ( names ), static_cast < int32_t > ( lanes ), last, why ) )
			return false;

	if ( in.short_read ) {

		why = stock::text ( "the file is cut short in the frames" );

		return false;

	}

	if ( in.left != 0 ) {

		why = stock::text ( stock::writer ( ).number ( in.left ).add ( " bytes are left over after the last frame" ).get ( ) );

		return false;

	}

	into.numbered = last;

	return true;

}

bool tools::saving_read_names ( saving_reader& in, profile_capture& into, uint32_t names, uint32_t lanes, stock::text& why ) {

	for ( uint32_t i = 0; i < names; i++ ) {

		stock::text name;

		if ( !in.text ( name, why, "the names" ) )
			return false;

		into.names.push ( name );

		if ( !into.named.has ( name ) )
			into.named.add_new ( name, static_cast < int32_t > ( i ) );

	}

	for ( uint32_t i = 0; i < lanes; i++ ) {

		capture_lane lane;

		if ( !in.text ( lane.name, why, "the lanes" ) )
			return false;

		lane.thread = in.u32 ( );
		lane.source = -1;
		into.lanes.push ( lane );

	}

	for ( int32_t t = 0; t < into.tags; t++ ) {

		stock::text name;

		if ( !in.text ( name, why, "the memory tags" ) )
			return false;

		into.tag_names.push ( name );

	}

	return in.text ( into.gpu_note, why, "the notes" ) && in.text ( into.network_note, why, "the notes" );

}

bool tools::saving_read_frame ( saving_reader& in, profile_capture& into, int32_t index, int32_t names, int32_t lanes, uint64_t& last, stock::text& why ) {

	if ( in.left < SAVING_FRAME_BYTES + into.tags * 16 + 4 ) {

		why = stock::text ( stock::writer ( ).add ( "the file is cut short in frame " ).number ( index ).get ( ) );

		return false;

	}

	profile_frame& frame = capture_push ( into );

	if ( !saving_read_counts ( in, frame, index, last, why ) )
		return false;

	last = frame.number;

	for ( int32_t t = 0; t < into.tags; t++ ) {

		frame.memory [ t ] = in.i64 ( );
		frame.blocks [ t ] = in.i64 ( );

	}

	if ( !saving_read_marks ( in, frame, index, names, lanes, why ) || !saving_read_passes ( in, frame, index, names, why ) || !saving_read_levels ( in, frame, index, names, why ) )
		return false;

	if ( in.short_read ) {

		why = stock::text ( stock::writer ( ).add ( "the file is cut short in frame " ).number ( index ).get ( ) );

		return false;

	}

	return true;

}

bool tools::saving_read_counts ( saving_reader& in, profile_frame& frame, int32_t index, uint64_t last, stock::text& why ) {

	frame.number = in.u64 ( );
	frame.start = in.i64 ( );
	frame.length = in.i64 ( );
	frame.counts.draws = in.i64 ( );
	frame.counts.triangles = in.i64 ( );
	frame.counts.entities = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.ticks = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.sent = in.i64 ( );
	frame.counts.received = in.i64 ( );
	frame.counts.gpu_frame = in.u64 ( );
	frame.counts.links = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.rtt = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.loss = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.snapshot = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.corrections = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.voices = static_cast < int32_t > ( in.u32 ( ) );
	frame.counts.silent_voices = static_cast < int32_t > ( in.u32 ( ) );

	bool pressed = true;

	for ( int32_t& stage : frame.counts.press ) {

		stage = static_cast < int32_t > ( in.u32 ( ) );
		pressed = pressed && stage >= 0;

	}

	for ( int64_t& left : frame.counts.left ) {

		left = in.i64 ( );
		pressed = pressed && left >= 0;

	}

	uint32_t flags = in.u32 ( );
	uint32_t spare = in.u32 ( );

	frame.gpu_length = in.i64 ( );
	frame.gpu_done = ( flags & 1u ) != 0;

	if ( frame.number <= last ) {

		why = stock::text ( stock::writer ( ).add ( "frame " ).number ( index ).add ( " is numbered " ).natural ( frame.number ).add ( ", not after the frame before it" ).get ( ) );

		return false;

	}

	if ( frame.length < 0 || frame.counts.draws < 0 || frame.counts.triangles < 0 || frame.counts.entities < 0 || frame.counts.ticks < 0 || frame.counts.sent < 0 || frame.counts.received < 0 || frame.gpu_length < 0 || frame.counts.links < 0 || frame.counts.rtt < 0 || frame.counts.loss < 0 || frame.counts.snapshot < 0 || frame.counts.corrections < 0 || frame.counts.voices < 0 || frame.counts.silent_voices < 0 || !pressed ) {

		why = stock::text ( stock::writer ( ).add ( "frame " ).number ( index ).add ( " has a negative time or count" ).get ( ) );

		return false;

	}

	if ( ( flags & ~1u ) != 0 || spare != 0 ) {

		why = stock::text ( stock::writer ( ).add ( "frame " ).number ( index ).add ( " sets flags this Lathe does not know" ).get ( ) );

		return false;

	}

	return true;

}

bool tools::saving_read_marks ( saving_reader& in, profile_frame& frame, int32_t index, int32_t names, int32_t lanes, stock::text& why ) {

	uint32_t marks = in.u32 ( );

	if ( marks > SAVING_MARKS_MOST || static_cast < int64_t > ( marks ) * SAVING_MARK_BYTES > in.left ) {

		why = stock::text ( stock::writer ( ).add ( "frame " ).number ( index ).add ( " claims " ).natural ( marks ).add ( " marks, more than the file has left" ).get ( ) );

		return false;

	}

	frame.marks.reserve ( static_cast < int32_t > ( marks ) );

	for ( uint32_t m = 0; m < marks; m++ ) {

		profile_mark made;

		made.start = in.i64 ( );
		made.length = in.i64 ( );
		made.self = in.i64 ( );

		uint32_t name = in.u32 ( );
		uint16_t lane = in.u16 ( );

		made.depth = in.u8 ( );
		made.group = in.u8 ( );
		made.value = in.u32 ( );
		made.flags = in.u32 ( );

		if ( name >= static_cast < uint32_t > ( names ) ) {

			why = stock::text ( stock::writer ( ).add ( "mark " ).natural ( m ).add ( " of frame " ).number ( index ).add ( " names entry " ).natural ( name ).add ( " but the file has " ).number ( names ).add ( " names" ).get ( ) );

			return false;

		}

		if ( lane >= lanes ) {

			why = stock::text ( stock::writer ( ).add ( "mark " ).natural ( m ).add ( " of frame " ).number ( index ).add ( " is on lane " ).natural ( lane ).add ( " but the file has " ).number ( lanes ).add ( " lanes" ).get ( ) );

			return false;

		}

		if ( made.group >= static_cast < uint8_t > ( mark_group::COUNT ) || ( made.flags & ~( FRAMES_BEGAN_BEFORE | FRAMES_ENDS_AFTER ) ) != 0 ) {

			why = stock::text ( stock::writer ( ).add ( "mark " ).natural ( m ).add ( " of frame " ).number ( index ).add ( " has a kind or flags this Lathe does not know" ).get ( ) );

			return false;

		}

		if ( made.start < 0 || made.length < 0 || made.self < 0 || made.self > made.length || made.start > frame.length || made.length > frame.length - made.start ) {

			why = stock::text ( stock::writer ( ).add ( "mark " ).natural ( m ).add ( " of frame " ).number ( index ).add ( " does not fit inside its frame" ).get ( ) );

			return false;

		}

		made.name = static_cast < int32_t > ( name );
		made.lane = static_cast < int16_t > ( lane );
		frame.marks.push ( made );

	}

	return true;

}

bool tools::saving_read_passes ( saving_reader& in, profile_frame& frame, int32_t index, int32_t names, stock::text& why ) {

	uint32_t passes = in.u32 ( );

	if ( passes > SAVING_PASSES_MOST || static_cast < int64_t > ( passes ) * SAVING_PASS_BYTES > in.left ) {

		why = stock::text ( stock::writer ( ).add ( "frame " ).number ( index ).add ( " claims " ).natural ( passes ).add ( " graphics card passes, more than the file has left" ).get ( ) );

		return false;

	}

	for ( uint32_t p = 0; p < passes; p++ ) {

		profile_pass made;

		made.start = in.i64 ( );
		made.length = in.i64 ( );

		uint32_t name = in.u32 ( );
		uint32_t depth = in.u32 ( );

		if ( name >= static_cast < uint32_t > ( names ) || depth > SAVING_DEPTH_MOST || made.start < 0 || made.length < 0 ) {

			why = stock::text ( stock::writer ( ).add ( "graphics card pass " ).natural ( p ).add ( " of frame " ).number ( index ).add ( " names a missing entry, nests too deep or has a negative time" ).get ( ) );

			return false;

		}

		made.name = static_cast < int32_t > ( name );
		made.depth = static_cast < int32_t > ( depth );
		frame.passes.push ( made );

	}

	return true;

}

bool tools::saving_read_levels ( saving_reader& in, profile_frame& frame, int32_t index, int32_t names, stock::text& why ) {

	uint32_t levels = in.u32 ( );

	if ( levels > SAVING_LEVELS_MOST || static_cast < int64_t > ( levels ) * SAVING_LEVEL_BYTES > in.left ) {

		why = stock::text ( stock::writer ( ).add ( "frame " ).number ( index ).add ( " claims " ).natural ( levels ).add ( " bus levels, more than the file has left" ).get ( ) );

		return false;

	}

	for ( uint32_t l = 0; l < levels; l++ ) {

		profile_level made;
		uint32_t name = in.u32 ( );

		made.decibels = stock::float_from_bits ( in.u32 ( ) );

		if ( name >= static_cast < uint32_t > ( names ) || !stock::is_finite ( made.decibels ) ) {

			why = stock::text ( stock::writer ( ).add ( "bus level " ).natural ( l ).add ( " of frame " ).number ( index ).add ( " names a missing entry or is not a number" ).get ( ) );

			return false;

		}

		made.name = static_cast < int32_t > ( name );
		frame.counts.levels.push ( made );

	}

	return true;

}

bool tools::saving_save ( const profile_capture& from, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;

	saving_write ( from, bytes );

	os::file_error result = os::file_replace ( path, bytes );

	if ( result != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).add ( ": " ).add ( os::file_error_name ( result ) ).get ( ) );

		return false;

	}

	return true;

}

bool tools::saving_open ( const stock::text& path, profile_capture& into, stock::text& why ) {

	int64_t size = 0;
	stock::list < uint8_t > bytes;

	if ( os::file_size ( path, size ) == os::file_error::NONE && size > SAVING_FILE_MOST ) {

		why = stock::writer ( ).add ( path ).add ( " is " ).bytes ( size ).add ( "; a profile is at most " ).bytes ( SAVING_FILE_MOST ).take ( );

		return false;

	}

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	profile_capture read;

	if ( !saving_read ( bytes.data ( ), bytes.count ( ), read, why ) )
		return false;

	capture_stop ( into );
	into = stock::move ( read );

	return true;

}