#include "models/alembic/archive/archive.h"
#include "models/alembic/older/older.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/formats/hdf/hdf.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool models::archive_open ( const uint8_t* bytes, int64_t size, archive& out ) {

	stock::list < uint64_t > parts;
	archive_piece timings;
	archive_piece notes;

	out = archive ( );
	out.bytes = bytes;
	out.size = size;

	if ( stock::hdf_is ( bytes, size ) ) {

		stock::list < uint8_t > laid;

		if ( !older_read ( bytes, size, laid, out.why ) || !archive_open ( laid.data ( ), laid.count ( ), out ) )
			return false;

		out.kept = stock::move ( laid );
		out.bytes = out.kept.data ( );

		return true;

	}

	if ( size < ARCHIVE_HEAD || !stock::bytes_equal ( bytes, "Ogawa", 5 ) )
		return archive_fail ( out, "it is no Alembic file" );

	if ( bytes [ 5 ] != 0xFF )
		return archive_fail ( out, "it was never finished; the program that wrote it stopped on the way" );

	if ( bytes [ 6 ] != 0 || bytes [ 7 ] != 1 )
		return archive_fail ( out, "it is of a newer version than Lathe reads" );

	if ( !archive_group ( out, stock::read_le64 ( bytes + 8 ), parts ) )
		return false;

	if ( parts.count ( ) < 6 || ( parts [ 2 ] & ARCHIVE_DATA ) || !archive_data ( out, parts [ 4 ], timings ) || !archive_data ( out, parts [ 5 ], notes ) )
		return archive_fail ( out, "its table of contents is damaged" );

	return archive_timings ( out, timings ) && archive_notes ( out, notes ) && archive_objects ( out, parts [ 2 ], -1, 0 );

}

bool models::archive_fail ( archive& from, const char* why ) {

	if ( from.why.empty ( ) )
		from.why = stock::text ( why );

	return false;

}

bool models::archive_group ( archive& from, uint64_t at, stock::list < uint64_t >& out ) {

	out.clear ( );

	if ( at & ARCHIVE_DATA )
		return archive_fail ( from, "a list was expected where it holds numbers" );

	if ( at == 0 )
		return true;

	if ( from.size < 8 || at > static_cast < uint64_t > ( from.size - 8 ) )
		return archive_fail ( from, "it points past its own end" );

	uint64_t count = stock::read_le64 ( from.bytes + at );

	if ( count > ( static_cast < uint64_t > ( from.size ) - at - 8 ) / 8 )
		return archive_fail ( from, "it points past its own end" );

	from.work += static_cast < int64_t > ( count ) + 1;

	if ( from.work > ARCHIVE_WORK_MOST )
		return archive_fail ( from, "it holds more than Lathe takes" );

	out.resize ( static_cast < int32_t > ( count ) );

	for ( int32_t i = 0; i < out.count ( ); i++ )
		out [ i ] = stock::read_le64 ( from.bytes + at + 8 + static_cast < uint64_t > ( i ) * 8 );

	return true;

}

bool models::archive_child ( const archive& from, uint64_t group, int32_t which, uint64_t& out ) {

	uint64_t size = static_cast < uint64_t > ( from.size );

	if ( group == 0 || ( group & ARCHIVE_DATA ) || size < 8 || group > size - 8 )
		return false;

	uint64_t count = stock::read_le64 ( from.bytes + group );

	if ( count > ( size - group - 8 ) / 8 || static_cast < uint64_t > ( which ) >= count )
		return false;

	out = stock::read_le64 ( from.bytes + group + 8 + static_cast < uint64_t > ( which ) * 8 );

	return true;

}

bool models::archive_data ( archive& from, uint64_t at, archive_piece& out ) {

	out = archive_piece ( );

	if ( !( at & ARCHIVE_DATA ) )
		return archive_fail ( from, "numbers were expected where it holds a list" );

	at &= ~ARCHIVE_DATA;

	if ( at == 0 )
		return true;

	if ( from.size < 8 || at > static_cast < uint64_t > ( from.size - 8 ) || stock::read_le64 ( from.bytes + at ) > static_cast < uint64_t > ( from.size ) - at - 8 )
		return archive_fail ( from, "it points past its own end" );

	out.at = static_cast < int64_t > ( at ) + 8;
	out.size = static_cast < int64_t > ( stock::read_le64 ( from.bytes + at ) );

	return true;

}

bool models::archive_timings ( archive& from, const archive_piece& piece ) {

	archive_reader in = { from.bytes + piece.at, piece.size };

	while ( in.at < in.size ) {

		archive_timing made;

		archive_take ( in, 4 );

		uint64_t cycle = archive_take ( in, 8 );
		uint64_t count = archive_take ( in, 4 );

		made.cycle = stock::double_from_bits ( cycle );

		if ( in.bad || count == 0 || count > static_cast < uint64_t > ( in.size - in.at ) / 8 || !stock::is_finite ( made.cycle ) )
			return archive_fail ( from, "its times are damaged" );

		for ( uint64_t i = 0; i < count; i++ ) {

			double time = stock::double_from_bits ( archive_take ( in, 8 ) );

			if ( !stock::is_finite ( time ) || ( i > 0 && time < made.times.back ( ) ) )
				return archive_fail ( from, "its times do not rise" );

			made.times.push ( time );

		}

		from.timings.push ( stock::move ( made ) );

	}

	return true;

}

bool models::archive_notes ( archive& from, const archive_piece& piece ) {

	archive_reader in = { from.bytes + piece.at, piece.size };

	from.notes.push ( stock::text ( ) );

	while ( in.at < in.size && !in.bad )
		from.notes.push ( archive_take_text ( in, archive_take ( in, 1 ) ) );

	return !in.bad || archive_fail ( from, "its notes are damaged" );

}

bool models::archive_objects ( archive& from, uint64_t group, int32_t parent, int32_t depth ) {

	stock::list < uint64_t > parts;
	archive_piece heads;

	if ( depth > ARCHIVE_DEEPEST )
		return archive_fail ( from, "it is nested deeper than Lathe follows" );

	if ( !archive_group ( from, group, parts ) )
		return false;

	if ( parts.empty ( ) )
		return true;

	if ( parts [ 0 ] & ARCHIVE_DATA )
		return parts.count ( ) == 1 || archive_fail ( from, "an object in it is damaged" );

	if ( parent >= 0 )
		from.objects [ parent ].values = parts [ 0 ];

	if ( parts.count ( ) < 3 )
		return true;

	if ( !archive_data ( from, parts.back ( ), heads ) )
		return false;

	if ( heads.size < ARCHIVE_HASHES )
		return archive_fail ( from, "an object in it is damaged" );

	archive_reader in = { from.bytes + heads.at, heads.size - ARCHIVE_HASHES };

	for ( int32_t i = 1; i + 1 < parts.count ( ); i++ ) {

		archive_object made;

		made.name = archive_take_text ( in, archive_take ( in, 4 ) );

		uint64_t note = archive_take ( in, 1 );
		stock::text notes = note == 0xFF ? archive_take_text ( in, archive_take ( in, 4 ) ) : note < static_cast < uint64_t > ( from.notes.count ( ) ) ? from.notes [ static_cast < int32_t > ( note ) ] : stock::text ( );

		if ( in.bad || from.objects.count ( ) >= ARCHIVE_OBJECTS_MOST )
			return archive_fail ( from, in.bad ? "an object in it is damaged" : "it holds more than Lathe takes" );

		made.schema = archive_note ( notes, "schema" );
		made.parent = parent;
		from.objects.push ( stock::move ( made ) );

		if ( !archive_objects ( from, parts [ i ], from.objects.count ( ) - 1, depth + 1 ) )
			return false;

	}

	return true;

}

stock::text models::archive_note ( const stock::text& notes, const char* key ) {

	int32_t head = stock::length ( key );

	for ( int32_t at = 0; at < notes.size ( ); ) {

		int32_t end = notes.find ( ";", at );

		if ( end < 0 )
			end = notes.size ( );

		if ( end - at > head && notes [ at + head ] == '=' && stock::bytes_equal ( notes.get ( ) + at, key, head ) )
			return notes.part ( at + head + 1, end - at - head - 1 );

		at = end + 1;

	}

	return stock::text ( );

}

bool models::archive_properties ( archive& from, uint64_t group, stock::list < archive_property >& out ) {

	stock::list < uint64_t > parts;
	archive_piece heads;

	out.clear ( );

	if ( !archive_group ( from, group, parts ) )
		return false;

	if ( parts.empty ( ) )
		return true;

	if ( !archive_data ( from, parts.back ( ), heads ) )
		return false;

	archive_reader in = { from.bytes + heads.at, heads.size };

	for ( int32_t i = 0; i + 1 < parts.count ( ); i++ ) {

		uint32_t info = static_cast < uint32_t > ( archive_take ( in, 4 ) );
		int32_t width = ( info >> 2 & 3u ) == 0u ? 1 : ( info >> 2 & 3u ) == 1u ? 2 : 4;
		uint32_t note = info >> 20 & 0xFFu;
		archive_property made;
		uint64_t samples = 0;
		uint64_t first = 0;
		uint64_t last = 0;

		made.kind = ( info & 3u ) == 0u ? archive_kind::COMPOUND : ( info & 2u ) ? archive_kind::ARRAY : archive_kind::SCALAR;
		made.group = parts [ i ];

		if ( made.kind != archive_kind::COMPOUND ) {

			made.pod = static_cast < archive_pod > ( info >> 4 & 0xFu );
			made.extent = stock::max ( static_cast < int32_t > ( info >> 12 & 0xFFu ), 1 );
			samples = archive_take ( in, width );

			if ( info & 0x200u ) {

				first = archive_take ( in, width );
				last = archive_take ( in, width );

			} else if ( !( info & 0x800u ) ) {

				first = 1;
				last = samples > 0 ? samples - 1 : 0;

			}

			if ( info & 0x100u )
				made.timing = static_cast < int32_t > ( archive_take ( in, width ) & 0x7FFFFFFFu );

			if ( made.pod >= archive_pod::COUNT || samples > 0x7FFFFFFFu || first > samples || last > samples || ( last > 0 && first > last + 1 ) )
				return archive_fail ( from, "a value in it is damaged" );

		}

		made.name = archive_take_text ( in, archive_take ( in, width ) );
		made.notes = note == 0xFFu ? archive_take_text ( in, archive_take ( in, width ) ) : note < static_cast < uint32_t > ( from.notes.count ( ) ) ? from.notes [ static_cast < int32_t > ( note ) ] : stock::text ( );
		made.samples = static_cast < int32_t > ( samples );
		made.first = static_cast < int32_t > ( first );
		made.last = static_cast < int32_t > ( last );

		if ( in.bad )
			return archive_fail ( from, "a value in it is damaged" );

		out.push ( stock::move ( made ) );

	}

	return true;

}

const models::archive_property* models::archive_find ( const stock::list < archive_property >& in, const char* name ) {

	for ( const archive_property& one : in )
		if ( one.name == name )
			return &one;

	return nullptr;

}

int32_t models::archive_stored ( const archive_property& one, int32_t sample ) {

	if ( sample < one.first || ( one.first == 0 && one.last == 0 ) )
		return 0;

	return stock::min ( sample, one.last ) - one.first + 1;

}

bool models::archive_sample ( archive& from, const archive_property& one, int32_t sample, archive_piece& out ) {

	uint64_t place = 0;
	int32_t at = archive_stored ( one, stock::clamp ( sample, 0, stock::max ( one.samples - 1, 0 ) ) ) * ( one.kind == archive_kind::ARRAY ? 2 : 1 );

	out = archive_piece ( );

	if ( one.samples == 0 )
		return true;

	if ( one.kind == archive_kind::COMPOUND || !archive_child ( from, one.group, at, place ) || !archive_data ( from, place, out ) )
		return archive_fail ( from, "a value in it is damaged" );

	int64_t key = stock::min ( out.size, static_cast < int64_t > ( ARCHIVE_KEY ) );

	out.at += key;
	out.size -= key;
	from.work += out.size / 16;

	return from.work <= ARCHIVE_WORK_MOST || archive_fail ( from, "it holds more than Lathe takes" );

}

double models::archive_time ( const archive& from, const archive_property& one, int32_t sample ) {

	if ( one.timing >= from.timings.count ( ) )
		return sample;

	const archive_timing& timing = from.timings [ one.timing ];
	int32_t count = timing.times.count ( );

	if ( timing.cycle > ARCHIVE_ACYCLIC )
		return timing.times [ stock::min ( sample, count - 1 ) ];

	return timing.times [ sample % count ] + timing.cycle * ( sample / count );

}

int32_t models::archive_width ( archive_pod pod ) {

	const int32_t widths [ static_cast < int32_t > ( archive_pod::COUNT ) ] = { 1, 1, 1, 2, 2, 4, 4, 8, 8, 2, 4, 8, 0, 0 };

	return widths [ static_cast < int32_t > ( pod ) ];

}

bool models::archive_reals ( archive& from, const archive_property& one, int32_t sample, stock::list < float >& out ) {

	archive_piece piece;
	int32_t width = archive_width ( one.pod );

	out.clear ( );

	if ( !archive_sample ( from, one, sample, piece ) )
		return false;

	if ( width == 0 || piece.size / width > 0x7FFFFFFF )
		return archive_fail ( from, "a value in it is damaged" );

	out.resize ( static_cast < int32_t > ( piece.size / width ) );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		double value = archive_real_at ( from.bytes + piece.at + static_cast < int64_t > ( i ) * width, one.pod );

		out [ i ] = stock::is_finite ( static_cast < float > ( value ) ) ? static_cast < float > ( value ) : 0.0f;

	}

	return true;

}

bool models::archive_wholes ( archive& from, const archive_property& one, int32_t sample, stock::list < int32_t >& out ) {

	archive_piece piece;
	int32_t width = archive_width ( one.pod );

	out.clear ( );

	if ( !archive_sample ( from, one, sample, piece ) )
		return false;

	if ( width == 0 || one.pod >= archive_pod::REAL16 || piece.size / width > 0x7FFFFFFF )
		return archive_fail ( from, "a value in it is damaged" );

	out.resize ( static_cast < int32_t > ( piece.size / width ) );

	for ( int32_t i = 0; i < out.count ( ); i++ )
		out [ i ] = stock::to_int32 ( archive_real_at ( from.bytes + piece.at + static_cast < int64_t > ( i ) * width, one.pod ) );

	return true;

}

bool models::archive_doubles ( archive& from, const archive_property& one, int32_t sample, stock::list < double >& out ) {

	archive_piece piece;
	int32_t width = archive_width ( one.pod );

	out.clear ( );

	if ( !archive_sample ( from, one, sample, piece ) )
		return false;

	if ( width == 0 || piece.size / width > 0x7FFFFFFF )
		return archive_fail ( from, "a value in it is damaged" );

	out.resize ( static_cast < int32_t > ( piece.size / width ) );

	for ( int32_t i = 0; i < out.count ( ); i++ )
		out [ i ] = archive_real_at ( from.bytes + piece.at + static_cast < int64_t > ( i ) * width, one.pod );

	return true;

}

double models::archive_real_at ( const uint8_t* at, archive_pod pod ) {

	switch ( pod ) {

		case archive_pod::TRUTH:
		case archive_pod::UINT8:
			return at [ 0 ];

		case archive_pod::INT8:
			return static_cast < int8_t > ( at [ 0 ] );

		case archive_pod::UINT16:
			return stock::read_le16 ( at );

		case archive_pod::INT16:
			return static_cast < int16_t > ( stock::read_le16 ( at ) );

		case archive_pod::UINT32:
			return stock::read_le32 ( at );

		case archive_pod::INT32:
			return static_cast < int32_t > ( stock::read_le32 ( at ) );

		case archive_pod::UINT64:
			return static_cast < double > ( stock::read_le64 ( at ) );

		case archive_pod::INT64:
			return static_cast < double > ( static_cast < int64_t > ( stock::read_le64 ( at ) ) );

		case archive_pod::REAL16:
			return stock::half_to_float ( stock::read_le16 ( at ) );

		case archive_pod::REAL32:
			return stock::float_from_bits ( stock::read_le32 ( at ) );

		case archive_pod::REAL64:
			return stock::double_from_bits ( stock::read_le64 ( at ) );

		default:
			return 0.0;

	}

}

uint64_t models::archive_take ( archive_reader& from, int32_t bytes ) {

	uint64_t value = 0;

	if ( from.bad || from.size - from.at < bytes ) {

		from.bad = true;
		return 0;

	}

	for ( int32_t i = 0; i < bytes; i++ )
		value |= static_cast < uint64_t > ( from.bytes [ from.at + i ] ) << ( i * 8 );

	from.at += bytes;

	return value;

}

stock::text models::archive_take_text ( archive_reader& from, uint64_t size ) {

	if ( from.bad || size > static_cast < uint64_t > ( from.size - from.at ) || size > 0x7FFFFFFFull ) {

		from.bad = true;
		return stock::text ( );

	}

	stock::text made ( reinterpret_cast < const char* > ( from.bytes + from.at ), static_cast < int32_t > ( size ) );

	from.at += static_cast < int64_t > ( size );

	return made;

}