#include "models/alembic/older/older.h"
#include "models/alembic/archive/archive.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool models::older_read ( const uint8_t* bytes, int64_t size, stock::list < uint8_t >& out, stock::text& why ) {

	older_form form;
	stock::hdf_object root;
	stock::text notes;
	stock::list < uint64_t > parts;
	uint64_t top = 0;
	uint64_t times = 0;
	uint64_t place = 0;
	bool skipped = false;

	form.out.resize ( ARCHIVE_HEAD );

	bool read = stock::hdf_open ( bytes, size, form.from ) && stock::hdf_read ( form.from, form.from.root, root );
	int32_t first = read ? stock::hdf_find_link ( root, "ABC" ) : -1;

	if ( read && first < 0 )
		read = stock::hdf_fail ( form.from, "it is an HDF5 file, but no Alembic file" );

	read = read && older_object ( form, root.links [ first ].at, 0, notes, top, skipped ) && older_times ( form, root, times );

	if ( read && ( skipped || top == 0 ) )
		read = stock::hdf_fail ( form.from, "its table of contents is damaged" );

	if ( read ) {

		parts.push ( ARCHIVE_DATA );
		parts.push ( ARCHIVE_DATA );
		parts.push ( top );
		parts.push ( ARCHIVE_DATA );
		parts.push ( times );
		parts.push ( ARCHIVE_DATA );
		read = older_group ( form, parts, place );

	}

	if ( !read ) {

		why = form.from.why;
		return false;

	}

	stock::bytes_copy ( form.out.data ( ), "Ogawa\xFF\0\1", 8 );
	stock::write_le64 ( form.out.data ( ) + 8, place );
	out = stock::move ( form.out );

	return true;

}

void models::older_whole ( stock::list < uint8_t >& to, uint64_t value, int32_t width ) {

	for ( int32_t i = 0; i < width; i++ )
		to.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

bool models::older_data ( older_form& form, const uint8_t* bytes, int64_t size, bool keyed, uint64_t& place ) {

	if ( form.out.count ( ) + size > OLDER_MOST )
		return stock::hdf_fail ( form.from, "it holds more than Lathe takes" );

	place = static_cast < uint64_t > ( form.out.count ( ) ) | ARCHIVE_DATA;
	older_whole ( form.out, static_cast < uint64_t > ( size + ( keyed ? ARCHIVE_KEY : 0 ) ), 8 );

	for ( int32_t i = 0; keyed && i < ARCHIVE_KEY; i++ )
		form.out.push ( 0 );

	if ( size > 0 )
		form.out.add ( bytes, static_cast < int32_t > ( size ) );

	return true;

}

bool models::older_group ( older_form& form, const stock::list < uint64_t >& parts, uint64_t& place ) {

	if ( form.out.count ( ) + static_cast < int64_t > ( parts.count ( ) ) * 8 > OLDER_MOST )
		return stock::hdf_fail ( form.from, "it holds more than Lathe takes" );

	place = static_cast < uint64_t > ( form.out.count ( ) );
	older_whole ( form.out, static_cast < uint64_t > ( parts.count ( ) ), 8 );

	for ( uint64_t part : parts )
		older_whole ( form.out, part, 8 );

	return true;

}

bool models::older_words ( older_form& form, const stock::hdf_object& in, const stock::text& name, stock::text& out ) {

	stock::list < uint8_t > data;
	int32_t at = stock::hdf_find_value ( in, name.get ( ) );
	int32_t size = 0;

	out = stock::text ( );

	if ( at < 0 )
		return true;

	if ( !stock::hdf_value_load ( form.from, in.values [ at ], data ) )
		return false;

	if ( in.values [ at ].type.kind != stock::hdf_kind::WORDS )
		return stock::hdf_fail ( form.from, "a note in it is damaged" );

	while ( size < data.count ( ) && data [ size ] )
		size++;

	out = stock::text ( reinterpret_cast < const char* > ( data.data ( ) ), size );

	return true;

}

bool models::older_wholes ( older_form& form, const stock::hdf_value& in, stock::list < uint32_t >& out ) {

	stock::list < uint8_t > data;

	out.clear ( );

	if ( !stock::hdf_value_load ( form.from, in, data ) )
		return false;

	if ( in.type.kind != stock::hdf_kind::WHOLE || in.type.size != 4 )
		return stock::hdf_fail ( form.from, "a value in it is damaged" );

	for ( int32_t i = 0; i < data.count ( ) / 4; i++ )
		out.push ( stock::read_le32 ( data.data ( ) + i * 4 ) );

	return true;

}

bool models::older_real ( older_form& form, const stock::hdf_value& in, stock::list < double >& out ) {

	stock::list < uint8_t > data;

	out.clear ( );

	if ( !stock::hdf_value_load ( form.from, in, data ) )
		return false;

	if ( in.type.kind != stock::hdf_kind::REAL || in.type.size != 8 )
		return stock::hdf_fail ( form.from, "its times are damaged" );

	for ( int32_t i = 0; i < data.count ( ) / 8; i++ )
		out.push ( stock::double_from_bits ( stock::read_le64 ( data.data ( ) + i * 8 ) ) );

	return true;

}

bool models::older_times ( older_form& form, const stock::hdf_object& in, uint64_t& place ) {

	stock::list < uint8_t > heads;

	older_whole ( heads, 1, 4 );
	older_whole ( heads, stock::double_bits ( 1.0 ), 8 );
	older_whole ( heads, 1, 4 );
	older_whole ( heads, stock::double_bits ( 0.0 ), 8 );

	for ( int32_t i = 1; ; i++ ) {

		int32_t at = stock::hdf_find_value ( in, stock::writer ( ).number ( i ).add ( ".time" ).take ( ).get ( ) );
		int32_t each = stock::hdf_find_value ( in, stock::writer ( ).number ( i ).add ( ".tspc" ).take ( ).get ( ) );
		int32_t cycle = stock::hdf_find_value ( in, stock::writer ( ).number ( i ).add ( ".ttpc" ).take ( ).get ( ) );
		stock::list < double > times;
		stock::list < uint32_t > counts;
		stock::list < double > cycles;

		if ( at < 0 )
			break;

		if ( !older_real ( form, in.values [ at ], times ) || ( each >= 0 && !older_wholes ( form, in.values [ each ], counts ) ) || ( cycle >= 0 && !older_real ( form, in.values [ cycle ], cycles ) ) )
			return false;

		uint32_t count = counts.empty ( ) ? 1u : counts [ 0 ];
		bool free = count > static_cast < uint32_t > ( times.count ( ) );

		if ( times.empty ( ) || count == 0 )
			return stock::hdf_fail ( form.from, "its times are damaged" );

		if ( free )
			count = static_cast < uint32_t > ( times.count ( ) );

		older_whole ( heads, count, 4 );
		older_whole ( heads, stock::double_bits ( free ? OLDER_STEADY : cycles.empty ( ) ? 1.0 : cycles [ 0 ] ), 8 );
		older_whole ( heads, count, 4 );

		for ( uint32_t k = 0; k < count; k++ )
			older_whole ( heads, stock::double_bits ( times [ static_cast < int32_t > ( k ) ] ), 8 );

	}

	return older_data ( form, heads.data ( ), heads.count ( ), false, place );

}

bool models::older_object ( older_form& form, int64_t at, int32_t depth, stock::text& notes, uint64_t& place, bool& skipped ) {

	stock::hdf_object in;
	stock::list < uint64_t > parts;
	stock::list < uint8_t > heads;
	uint64_t part = 0;

	if ( depth > ARCHIVE_DEEPEST )
		return stock::hdf_fail ( form.from, "it is nested deeper than Lathe follows" );

	if ( ++form.objects > ARCHIVE_OBJECTS_MOST )
		return stock::hdf_fail ( form.from, "it holds more than Lathe takes" );

	if ( !stock::hdf_read ( form.from, at, in ) || !older_words ( form, in, stock::text ( ".prop.meta" ), notes ) )
		return false;

	skipped = in.layout != stock::hdf_layout::NONE;

	if ( skipped )
		return true;

	int32_t values = stock::hdf_find_link ( in, ".prop" );

	if ( values >= 0 && !older_compound ( form, in.links [ values ].at, 0, part ) )
		return false;

	parts.push ( part );

	for ( int32_t i = 0; i < in.links.count ( ); i++ ) {

		const stock::hdf_link& link = in.links [ i ];
		stock::text said;
		bool other = false;

		if ( i == values )
			continue;

		if ( !older_object ( form, link.at, depth + 1, said, part, other ) )
			return false;

		if ( other )
			continue;

		older_whole ( heads, static_cast < uint64_t > ( link.name.size ( ) ), 4 );
		heads.add ( reinterpret_cast < const uint8_t* > ( link.name.get ( ) ), link.name.size ( ) );
		heads.push ( 0xFF );
		older_whole ( heads, static_cast < uint64_t > ( said.size ( ) ), 4 );
		heads.add ( reinterpret_cast < const uint8_t* > ( said.get ( ) ), said.size ( ) );
		parts.push ( part );

	}

	heads.resize ( heads.count ( ) + ARCHIVE_HASHES );

	if ( !older_data ( form, heads.data ( ), heads.count ( ), false, part ) )
		return false;

	parts.push ( part );

	return older_group ( form, parts, place );

}

bool models::older_compound ( older_form& form, int64_t at, int32_t depth, uint64_t& place ) {

	stock::hdf_object in;
	stock::list < uint64_t > parts;
	stock::list < uint8_t > heads;
	uint64_t part = 0;

	if ( depth > ARCHIVE_DEEPEST )
		return stock::hdf_fail ( form.from, "it is nested deeper than Lathe follows" );

	if ( ++form.objects > ARCHIVE_OBJECTS_MOST )
		return stock::hdf_fail ( form.from, "it holds more than Lathe takes" );

	if ( !stock::hdf_read ( form.from, at, in ) )
		return false;

	for ( const stock::hdf_value& value : in.values ) {

		older_property one;
		stock::text notes;

		if ( !value.name.ends ( ".info" ) )
			continue;

		one.name = value.name.part ( 0, value.name.size ( ) - 5 );

		if ( !stock::hdf_spend ( form.from, 64 + in.values.count ( ) * 8 ) || !older_facts ( form, in, value, one ) || !older_words ( form, in, stock::writer ( ).add ( one.name ).add ( ".meta" ).take ( ), notes ) )
			return false;

		part = 0;

		if ( ( one.info & 3u ) == 0u ) {

			int32_t inner = stock::hdf_find_link ( in, one.name.get ( ) );

			if ( inner >= 0 && !older_compound ( form, in.links [ inner ].at, depth + 1, part ) )
				return false;

		} else if ( !older_samples ( form, in, one, part ) )
			return false;

		older_whole ( heads, one.info, 4 );

		if ( one.info & 3u ) {

			older_whole ( heads, one.samples, 4 );
			older_whole ( heads, one.first, 4 );
			older_whole ( heads, one.last, 4 );
			older_whole ( heads, one.timing, 4 );

		}

		older_whole ( heads, static_cast < uint64_t > ( one.name.size ( ) ), 4 );
		heads.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) );
		older_whole ( heads, static_cast < uint64_t > ( notes.size ( ) ), 4 );
		heads.add ( reinterpret_cast < const uint8_t* > ( notes.get ( ) ), notes.size ( ) );
		parts.push ( part );

	}

	if ( !older_data ( form, heads.data ( ), heads.count ( ), false, part ) )
		return false;

	parts.push ( part );

	return older_group ( form, parts, place );

}

bool models::older_facts ( older_form& form, const stock::hdf_object& in, const stock::hdf_value& value, older_property& out ) {

	stock::list < uint32_t > facts;
	stock::text first = stock::writer ( ).add ( out.name ).add ( ".smp0" ).take ( );

	if ( !older_wholes ( form, value, facts ) )
		return false;

	if ( facts.empty ( ) || facts.count ( ) > 5 )
		return stock::hdf_fail ( form.from, "a value in it is damaged" );

	uint32_t info = facts [ 0 ];

	out.info = OLDER_WIDE | OLDER_OWN_NOTES;

	if ( ( info & 3u ) == 0u )
		return true;

	out.info |= ( info & 2u ? 2u : 1u ) | ( info >> 2 & 15u ) << 4 | ( info >> 8 & 255u ) << 12 | OLDER_TIMED | OLDER_BOUNDED;

	if ( ( info & 64u ) && facts.count ( ) > 1 ) {

		out.timing = facts.back ( );
		facts.pop ( );

	}

	if ( facts.count ( ) > 1 )
		out.samples = facts [ 1 ];
	else if ( stock::hdf_find_value ( in, first.get ( ) ) >= 0 || stock::hdf_find_link ( in, first.get ( ) ) >= 0 )
		out.samples = 1;

	if ( facts.count ( ) > 3 ) {

		out.first = facts [ 2 ];
		out.last = facts [ 3 ];

	} else if ( ( info & 128u ) && out.samples > 1 ) {

		out.first = 1;
		out.last = out.samples - 1;

	}

	if ( out.last > 0 )
		out.first = stock::max ( out.first, 1u );

	return ( out.samples <= 0x7FFFFFFFu && out.first <= out.last && ( out.samples == 0 ? out.last == 0 : out.last < out.samples ) ) || stock::hdf_fail ( form.from, "a value in it is damaged" );

}

bool models::older_samples ( older_form& form, const stock::hdf_object& in, const older_property& one, uint64_t& place ) {

	stock::list < uint64_t > parts;
	stock::hdf_object rest;
	uint64_t part = 0;
	int32_t hint = 0;
	bool rows = ( one.info & 2u ) != 0u;

	if ( one.samples == 0 )
		return true;

	if ( !older_sample ( form, in, stock::writer ( ).add ( one.name ).add ( ".smp0" ).take ( ), one, hint, part ) )
		return false;

	parts.push ( part );

	if ( rows )
		parts.push ( ARCHIVE_DATA );

	if ( one.last > 0 ) {

		int32_t at = stock::hdf_find_link ( in, stock::writer ( ).add ( one.name ).add ( ".smpi" ).take ( ).get ( ) );

		if ( at < 0 )
			return stock::hdf_fail ( form.from, "a moment in it is missing" );

		if ( !stock::hdf_read ( form.from, in.links [ at ].at, rest ) )
			return false;

		hint = 0;

		for ( uint32_t i = one.first; i <= one.last; i++ ) {

			if ( !older_sample ( form, rest, stock::writer ( ).padded ( i, 4, '0' ).take ( ), one, hint, part ) )
				return false;

			parts.push ( part );

			if ( rows )
				parts.push ( ARCHIVE_DATA );

		}

	}

	return older_group ( form, parts, place );

}

bool models::older_sample ( older_form& form, const stock::hdf_object& in, const stock::text& name, const older_property& one, int32_t& hint, uint64_t& place ) {

	stock::list < uint8_t > data;
	stock::hdf_type type;
	int64_t source = 0;
	archive_pod pod = static_cast < archive_pod > ( one.info >> 4 & 15u );
	int32_t at = stock::hdf_find_value ( in, name.get ( ), hint );

	if ( at >= 0 ) {

		type = in.values [ at ].type;

		if ( !stock::hdf_value_load ( form.from, in.values [ at ], data ) )
			return false;

	} else {

		stock::hdf_object from;

		at = stock::hdf_find_link ( in, name.get ( ), hint );

		if ( at < 0 )
			return stock::hdf_fail ( form.from, "a moment in it is missing" );

		source = in.links [ at ].at;

		if ( const uint64_t* known = form.laid.find ( static_cast < uint64_t > ( source ) ) ) {

			hint = at + 1;
			place = *known;

			return true;

		}

		if ( !stock::hdf_read ( form.from, source, from ) || !stock::hdf_load ( form.from, from, data ) )
			return false;

		type = from.type;

	}

	hint = at + 1;

	if ( pod >= archive_pod::COUNT )
		return stock::hdf_fail ( form.from, "a value in it is damaged" );

	int32_t width = archive_width ( pod );

	if ( width > 0 && !data.empty ( ) && ( type.size != width || type.kind == stock::hdf_kind::WORDS || type.kind == stock::hdf_kind::OTHER ) )
		return stock::hdf_fail ( form.from, "a value in it is of another kind than it says" );

	if ( type.kind == stock::hdf_kind::WORDS && ( data.empty ( ) || data.back ( ) != 0 ) )
		data.push ( 0 );

	if ( !older_data ( form, data.data ( ), data.count ( ), true, place ) )
		return false;

	if ( source > 0 )
		form.laid.set ( static_cast < uint64_t > ( source ), place );

	return true;

}