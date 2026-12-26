#include "films/files/reading/reading.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/ranging/ranging.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool films::reader_open ( reader& to, const stock::text& path, double rate, stock::text& why, bool early, const stock::atomic < int32_t >* stop ) {

	reader_close ( to );
	to.path = path;

	bool fine = false;

	if ( !content::web_is ( path ) && content::kinds_of ( path ) == content::asset_kind::PICTURE )
		fine = reader_open_moving ( to, why ) || ( why.empty ( ) && reader_open_pictures ( to, rate, why ) );
	else
		fine = reader_open_file ( to, early, stop, why );

	if ( fine )
		return true;

	reader_close ( to );
	why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ": " ).add ( why ).take ( );

	return false;

}

films::reader::~reader ( ) {

	reader_close ( *this );

}

void films::reader_close ( reader& of ) {

	of.kind = reader_kind::NONE;
	of.file.close ( );
	of.away = nullptr;
	of.heard.close ( );
	showing_close ( of.listed );
	of.listed = nullptr;
	of.moving = image::aseprite_file ( );
	coded_close ( of.coded );
	of.voice = voicing ( );
	of.unheard = stock::text ( );
	of.starts.clear ( );
	of.frames = 0;
	of.length = 0.0;
	of.channels = 0;
	of.sample_rate = 0;
	of.samples = 0;

}

void films::reader_leave ( reader& of ) {

	if ( of.away )
		content::distant_leave ( *of.away );

	if ( of.listed )
		showing_leave ( *of.listed );

}

void films::reader_finest ( reader& of ) {

	if ( of.listed )
		showing_finest ( *of.listed );

}

bool films::reader_grows ( const reader& of ) {

	return of.kind == reader_kind::CODED && !of.coded.done;

}

bool films::reader_open_away ( reader& to, const stock::atomic < int32_t >* stop, stock::text& why ) {

	to.away = content::distant_open ( to.path, stop, to.file.length, why );

	if ( !to.away )
		return false;

	to.file.owner = to.away;
	to.file.reads = content::distant_read;
	to.file.drops = content::distant_drop;

	return true;

}

bool films::reader_open_file ( reader& to, bool early, const stock::atomic < int32_t >* stop, stock::text& why ) {

	uint8_t mark [ 16 ] = { };
	int64_t got = 0;
	bool away = content::web_is ( to.path );
	content::mounted_range* packed = away ? nullptr : content::ranging_open ( to.path );

	if ( away ) {

		if ( !reader_open_away ( to, stop, why ) )
			return false;

	} else if ( packed ) {

		to.file.owner = packed;
		to.file.reads = content::ranging_read;
		to.file.drops = content::ranging_drop;
		to.file.length = packed->size;

	} else if ( to.file.file.open ( to.path, os::file_mode::READ ) != os::file_error::NONE ) {

		why = stock::text ( "there is no such file" );
		return false;

	}

	to.file.read_at ( 0, mark, sizeof ( mark ), got );

	if ( reel_is ( mark, got ) ) {

		if ( !reel_open ( to.reel, to.file, why ) )
			return false;

		to.kind = reader_kind::REEL;
		to.shape = to.reel.head.shape;
		to.frames = to.reel.head.frames;
		to.rate = static_cast < double > ( to.reel.head.rate ) / to.reel.head.per;
		to.length = to.frames / to.rate;

		return to.reel.head.sound_size == 0 || reader_open_sound ( to, to.reel.head.sound_at, to.reel.head.sound_size, why );

	}

	if ( plain_is ( mark, got ) ) {

		if ( !plain_open ( to.plain, to.file, why ) )
			return false;

		to.kind = reader_kind::PLAIN;
		to.shape = to.plain.shape;
		to.frames = to.plain.frames;
		to.rate = static_cast < double > ( to.plain.rate ) / to.plain.per;
		to.length = to.frames / to.rate;

		return true;

	}

	if ( coded_is ( mark, got ) )
		return reader_open_coded ( to, early, why );

	if ( away && got > 0 && ( mark [ 0 ] == '#' || mark [ 0 ] == '<' || mark [ 0 ] == 0xEF ) )
		return reader_open_listed ( to, stop, why );

	why = stock::text ( "it is no film Lathe reads" );

	return false;

}

bool films::reader_open_coded ( reader& to, bool early, stock::text& why ) {

	jobs::pool on;
	stock::text quiet ( "Lathe reads Opus, Vorbis and plain sound" );

	bool fine = on.start ( 1 ) && coded_open ( to.coded, to.file, on, early, to.shape, to.starts, to.length, why );

	on.stop ( );

	if ( !fine )
		return false;

	const track* heard = to.coded.heard ? to.coded.heard : packets_unread ( to.coded.set );

	to.kind = reader_kind::CODED;
	to.frames = to.starts.count ( );
	to.rate = to.coded.done || to.frames < 2 ? to.frames / to.length : ( to.frames - 1 ) / to.starts.back ( );
	to.voice.more = coded_more;
	to.voice.given = &to.coded;

	if ( !heard )
		return true;

	if ( to.coded.heard && voicing_open ( to.voice, to.file, *heard, to.length, quiet ) ) {

		to.heard.owner = &to.voice;
		to.heard.reads = voicing_read;
		to.heard.length = VOICING_HEAD + to.voice.frames * to.voice.channels * 4;

		if ( reader_open_wave ( to, quiet ) )
			return true;

	}

	to.unheard = stock::writer ( ).add ( "its sound (" ).add ( packets_known ( heard->name.get ( ) ) ).add ( ") is left out: " ).add ( quiet ).take ( );

	return true;

}

bool films::reader_open_listed ( reader& to, const stock::atomic < int32_t >* stop, stock::text& why ) {

	stock::list < uint8_t > letters;
	stock::text quiet;
	jobs::pool on;

	if ( to.file.length > LISTING_TEXT_MOST || !packets_load ( to.file, 0, to.file.length, letters ) || !showing_is ( reinterpret_cast < const char* > ( letters.data ( ) ), letters.count ( ) ) ) {

		why = stock::text ( "it is no film Lathe reads" );
		return false;

	}

	if ( !on.start ( 1 ) )
		return false;

	to.listed = showing_open ( to.path, letters, stop, on, to.shape, why );
	on.stop ( );

	if ( !to.listed )
		return false;

	to.kind = reader_kind::LISTED;
	to.frames = to.listed->frames;
	to.rate = to.listed->rate;
	to.length = to.listed->list.length;
	to.voice.more = showing_more;
	to.voice.jump = showing_jump;
	to.voice.given = to.listed;

	if ( showing_hear ( *to.listed, stop, quiet ) && voicing_open ( to.voice, to.listed->sounds.bytes, to.listed->heard, to.length, quiet ) ) {

		to.heard.owner = &to.voice;
		to.heard.reads = voicing_read;
		to.heard.length = VOICING_HEAD + to.voice.frames * to.voice.channels * 4;

		if ( reader_open_wave ( to, quiet ) )
			return true;

	}

	if ( !quiet.empty ( ) )
		to.unheard = stock::writer ( ).add ( "its sound (" ).add ( packets_known ( to.listed->heard.name.get ( ) ) ).add ( ") is left out: " ).add ( quiet ).take ( );

	return true;

}

bool films::reader_open_moving ( reader& to, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text ending = stock::path_extension ( to.path );
	int64_t size = 0;

	if ( !stock::equal_folded ( ending.get ( ), "gif" ) && !stock::equal_folded ( ending.get ( ), "webp" ) && !stock::equal_folded ( ending.get ( ), "ktx2" ) && !stock::equal_folded ( ending.get ( ), "basis" ) && !stock::equal_folded ( ending.get ( ), "ase" ) && !stock::equal_folded ( ending.get ( ), "aseprite" ) )
		return false;

	if ( content::mounting_size ( to.path, size ) != os::file_error::NONE || size > READING_PICTURE_MOST || content::mounting_load ( to.path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( "it cannot be read" );
		return false;

	}

	if ( !image::decoding_frames ( bytes.data ( ), bytes.count ( ), to.moving, why ) )
		return false;

	if ( to.moving.frames.count ( ) < 2 )
		return false;

	to.kind = reader_kind::MOVING;
	to.shape.width = to.moving.width;
	to.shape.height = to.moving.height;
	to.shape.alpha = true;
	to.frames = to.moving.frames.count ( );

	for ( const image::aseprite_frame& one : to.moving.frames ) {

		to.starts.push ( to.length );
		to.length += stock::max ( one.duration, 1 ) / 1000.0;

	}

	to.rate = to.frames / to.length;

	return true;

}

bool films::reader_open_pictures ( reader& to, double rate, stock::text& why ) {

	stock::text stem = stock::path_stem ( to.path );
	stock::list < uint8_t > rgba;
	int64_t number = 0;

	while ( to.digits < stem.size ( ) && to.digits < READING_DIGITS_MOST && stock::scan_digit ( stem [ stem.size ( ) - to.digits - 1 ] ) )
		to.digits++;

	if ( to.digits == 0 ) {

		why = stock::text ( "it is one picture; name the first of a numbered row, such as shot_0001.png" );
		return false;

	}

	stock::scan_number ( stem.get ( ) + stem.size ( ) - to.digits, to.digits, number );
	to.first = static_cast < int32_t > ( number );
	to.before = stock::path_join ( stock::path_parent ( to.path ), stem.part ( 0, stem.size ( ) - to.digits ) );
	to.after = stock::writer ( ).letter ( '.' ).add ( stock::path_extension ( to.path ) ).take ( );

	if ( stem.size ( ) == to.digits )
		to.before = stock::writer ( ).add ( stock::path_parent ( to.path ) ).letter ( '/' ).take ( );

	if ( !reader_picture_load ( to.path, to.shape.width, to.shape.height, to.shape.alpha, rgba, why ) )
		return false;

	while ( to.frames < REEL_FRAMES_MOST && content::mounting_exists ( reader_picture ( to, to.frames ) ) )
		to.frames++;

	to.kind = reader_kind::PICTURES;
	to.rate = rate > 0.0 ? rate : READING_PICTURE_RATE;
	to.length = to.frames / to.rate;

	return to.frames > 0;

}

stock::text films::reader_picture ( const reader& of, int32_t which ) {

	stock::text number = stock::writer ( ).number ( static_cast < int64_t > ( of.first ) + which ).take ( );
	stock::writer out;

	return out.add ( of.before ).repeat ( '0', stock::max ( of.digits - number.size ( ), 0 ) ).add ( number ).add ( of.after ).take ( );

}

bool films::reader_picture_load ( const stock::text& path, int32_t& width, int32_t& height, bool& alpha, stock::list < uint8_t >& rgba, stock::text& why ) {

	stock::list < uint8_t > bytes;
	image::picture read;
	image::picture plain;
	int64_t size = 0;

	if ( content::mounting_size ( path, size ) != os::file_error::NONE || size > READING_PICTURE_MOST || content::mounting_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );
		return false;

	}

	if ( !image::decoding_read ( bytes.data ( ), bytes.count ( ), "", read, why ) || !image::convert_for_file ( read, image::layout::RGBA8, plain ) )
		return false;

	width = plain.width;
	height = plain.height;
	alpha = image::layout_has_alpha ( read.form );
	rgba.clear ( );
	rgba.add ( plain.pixels, static_cast < int32_t > ( plain.bytes ( ) ) );

	return true;

}

bool films::reader_open_sound ( reader& to, int64_t at, int64_t size, stock::text& why ) {

	int64_t whole = 0;

	if ( to.file.size ( whole ) != os::file_error::NONE || at > whole || size > whole - at ) {

		why = stock::text ( "it is cut short" );
		return false;

	}

	to.window = reader_window { &to.file, at, size };
	to.heard.owner = &to.window;
	to.heard.reads = reader_window_read;
	to.heard.length = size;

	return reader_open_wave ( to, why );

}

bool films::reader_open_wave ( reader& to, stock::text& why ) {

	if ( !sound::wav_feed_open ( to.wave, to.heard, why ) )
		return false;

	to.channels = to.wave.format.channels;
	to.sample_rate = to.wave.format.sample_rate;
	to.samples = to.wave.frames;

	return true;

}

os::file_error films::reader_window_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	const reader_window& window = *static_cast < const reader_window* > ( given );

	got = 0;

	if ( offset < 0 || offset >= window.size || size <= 0 )
		return os::file_error::NONE;

	return window.of->read_at ( window.at + offset, into, stock::min ( size, window.size - offset ), got );

}

bool films::reader_read ( reader& of, int32_t which, jobs::pool& on, frame& out, stock::text& why ) {

	which = stock::clamp ( which, 0, of.frames - 1 );

	if ( of.kind == reader_kind::REEL )
		return reel_read ( of.reel, of.file, which, on, out, why );

	if ( of.kind == reader_kind::CODED )
		return coded_read ( of.coded, of.file, which, on, out, why );

	if ( of.kind == reader_kind::LISTED )
		return showing_read ( *of.listed, which, on, out, why );

	if ( of.kind == reader_kind::PLAIN )
		return plain_read ( of.plain, of.file, which, out, why );

	out.time = reader_time ( of, which );

	if ( of.kind == reader_kind::MOVING ) {

		image::picture made;
		image::picture plain;

		if ( image::aseprite_compose ( of.moving, which, -1, made ) && image::convert_for_file ( made, image::layout::RGBA8, plain ) )
			return reader_paint ( of, plain.pixels, plain.width, plain.height, out, why );

		why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " cannot be put together" ).take ( );
		return false;

	}

	stock::list < uint8_t > rgba;
	int32_t width = 0;
	int32_t height = 0;
	bool alpha = false;

	return of.kind == reader_kind::PICTURES && reader_picture_load ( reader_picture ( of, which ), width, height, alpha, rgba, why ) && reader_paint ( of, rgba.data ( ), width, height, out, why );

}

bool films::reader_paint ( reader& of, const uint8_t* rgba, int32_t width, int32_t height, frame& out, stock::text& why ) {

	if ( width != of.shape.width || height != of.shape.height || ( !frame_shape_same ( out.shape, of.shape ) && !frame_make ( out, of.shape ) ) ) {

		why = stock::writer ( ).add ( "a picture is " ).number ( width ).add ( " by " ).number ( height ).add ( " and the first one " ).number ( of.shape.width ).add ( " by " ).number ( of.shape.height ).take ( );
		return false;

	}

	frame_from_rgba ( rgba, out );

	return true;

}

bool films::reader_tiled ( const reader& of ) {

	return of.kind == reader_kind::REEL && of.reel.head.levels > 0;

}

bool films::reader_read_part ( reader& of, int32_t which, const reel_part& part, jobs::pool& on, frame& out, stock::text& why ) {

	return reel_read_part ( of.reel, of.file, which, part, on, out, why );

}

int32_t films::reader_at ( const reader& of, double time ) {

	if ( of.starts.empty ( ) ) {

		double at = stock::floor ( time * of.rate + 0.0001 );

		return at <= 0.0 ? 0 : at >= of.frames - 1 ? of.frames - 1 : stock::to_int32 ( at );

	}

	int32_t low = 0;
	int32_t high = of.frames;

	while ( high - low > 1 ) {

		int32_t half = low + ( high - low ) / 2;

		if ( of.starts [ half ] <= time + READING_ROUNDED )
			low = half;
		else
			high = half;

	}

	return low;

}

double films::reader_time ( const reader& of, int32_t which ) {

	return !of.starts.empty ( ) ? of.starts [ stock::clamp ( which, 0, of.frames - 1 ) ] : which / of.rate;

}

int32_t films::reader_sound ( reader& of, int64_t from, float* const* planes, int32_t count ) {

	int32_t done = 0;

	while ( done < count && of.samples > 0 ) {

		float* here [ CLIP_CHANNELS_MOST ] = { };

		for ( int32_t c = 0; c < of.channels; c++ )
			here [ c ] = planes [ c ] + done;

		int32_t got = sound::wav_feed_read ( of.wave, of.heard, from + done, here, count - done );

		if ( got <= 0 )
			break;

		done += got;

	}

	return done;

}

bool films::reader_supply ( const stock::text& path, sound::supply& out, stock::text& why ) {

	reader* made = stock::create < reader > ( stock::memory_tag::SOUND );

	if ( !reader_open ( *made, path, 0.0, why, true ) || made->samples <= 0 ) {

		why = why.empty ( ) ? stock::text ( "it has no sound" ) : why;
		stock::destroy ( made );

		return false;

	}

	out.close ( );
	out.owner = made;
	out.reads = reader_supply_read;
	out.drops = reader_supply_drop;
	out.length = made->heard.length;

	return true;

}

void films::reader_supply_drop ( void* given ) {

	stock::destroy ( static_cast < reader* > ( given ) );

}

os::file_error films::reader_supply_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	return static_cast < reader* > ( given )->heard.read_at ( offset, into, size, got );

}

bool films::reader_poster ( const stock::text& path, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	reader from;
	frame one;
	jobs::pool on;
	stock::text why;

	if ( !reader_open ( from, path, 0.0, why, true ) || !on.start ( 1 ) )
		return false;

	bool fine = reader_read ( from, 0, on, one, why );

	on.stop ( );

	if ( !fine )
		return false;

	width = one.shape.width;
	height = one.shape.height;
	rgba.resize ( width * height * 4 );
	frame_to_rgba ( one, rgba.data ( ), 0, height );

	return true;

}