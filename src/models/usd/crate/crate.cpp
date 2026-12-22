#include "models/usd/crate/crate.h"
#include "stock/codecs/lz4/lz4.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint64_t models::crate_reading::number ( int32_t bytes ) {

	uint64_t made = 0;

	if ( bad || at < 0 || at > end - bytes ) {

		bad = true;

		return 0;

	}

	stock::bytes_copy ( &made, layer->bytes.data ( ) + at, bytes );
	at += bytes;

	return made;

}

int64_t models::crate_reading::count ( int64_t least ) {

	uint64_t made = number ( 8 );

	if ( bad || made > static_cast < uint64_t > ( USD_NUMBERS_MOST ) || static_cast < int64_t > ( made ) * least > end - at ) {

		bad = true;

		return 0;

	}

	return static_cast < int64_t > ( made );

}

bool models::crate_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 8 && stock::bytes_equal ( bytes, "PXR-USDC", 8 );

}

bool models::crate_section ( const usd_layer& layer, const char* name, crate_reading& out ) {

	crate_reading table;

	table.layer = &layer;
	table.end = layer.bytes.count ( );
	table.at = 16;
	table.at = static_cast < int64_t > ( table.number ( 8 ) );

	int64_t many = table.count ( CRATE_SECTION );

	if ( table.bad || many > CRATE_SECTIONS_MOST )
		return false;

	for ( int64_t i = 0; i < many; i++, table.at += CRATE_SECTION ) {

		char word [ 17 ] = { };
		crate_reading place = table;

		stock::bytes_copy ( word, layer.bytes.data ( ) + table.at, 16 );
		place.at += 16;

		uint64_t start = place.number ( 8 );
		uint64_t size = place.number ( 8 );
		uint64_t whole = static_cast < uint64_t > ( layer.bytes.count ( ) );

		if ( !stock::equal ( word, name ) )
			continue;

		out.layer = &layer;
		out.at = static_cast < int64_t > ( start );
		out.end = static_cast < int64_t > ( start + size );

		return start <= whole && size <= whole - start;

	}

	return false;

}

bool models::crate_open ( crate_reading& from, int64_t size, int64_t most, stock::list < uint8_t >& out ) {

	const uint8_t* bytes = from.layer->bytes.data ( ) + from.at;
	int64_t at = 1;

	out.clear ( );

	if ( from.bad || size < 1 || size > from.end - from.at || most > CRATE_OPEN_MOST )
		return false;

	int32_t chunks = bytes [ 0 ];

	from.at += size;

	if ( chunks == 0 )
		return stock::lz4_open ( bytes + 1, size - 1, most, out );

	for ( int32_t i = 0; i < chunks; i++ ) {

		uint32_t packed = 0;

		if ( size - at < 4 )
			return false;

		stock::bytes_copy ( &packed, bytes + at, 4 );
		at += 4;

		if ( packed > size - at || !stock::lz4_open ( bytes + at, packed, most - out.count ( ), out ) )
			return false;

		at += packed;

	}

	return true;

}

bool models::crate_wholes ( crate_reading& from, int64_t count, int32_t bytes, stock::list < int64_t >& out ) {

	stock::list < uint8_t > open;
	int64_t codes = ( count * 2 + 7 ) / 8;
	int64_t at = bytes + codes;
	int64_t common = 0;
	uint64_t sum = 0;

	out.clear ( );

	if ( count == 0 )
		return true;

	int64_t size = from.count ( 1 );

	if ( !crate_open ( from, size, bytes + codes + count * bytes, open ) || open.count ( ) < at )
		return false;

	common = bytes == 4 ? static_cast < int64_t > ( *reinterpret_cast < const int32_t* > ( open.data ( ) ) ) : *reinterpret_cast < const int64_t* > ( open.data ( ) );
	out.reserve ( static_cast < int32_t > ( count ) );

	for ( int64_t i = 0; i < count; i++ ) {

		int32_t code = open [ static_cast < int32_t > ( bytes + i / 4 ) ] >> ( i % 4 * 2 ) & 3;
		int32_t width = code == 0 ? 0 : bytes / 4 << ( code - 1 );
		uint64_t step = 0;

		if ( width > open.count ( ) - at )
			return false;

		stock::bytes_copy ( &step, open.data ( ) + at, width );
		at += width;

		if ( width > 0 && width < 8 && ( step >> ( width * 8 - 1 ) & 1 ) )
			step |= ~0ull << ( width * 8 );

		sum += code == 0 ? static_cast < uint64_t > ( common ) : step;
		out.push ( bytes == 4 ? static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( sum ) ) ) : static_cast < int64_t > ( sum ) );

	}

	return true;

}

bool models::crate_tokens ( usd_layer& layer ) {

	crate_reading from;
	stock::list < uint8_t > open;
	int32_t start = 0;

	if ( !crate_section ( layer, "TOKENS", from ) )
		return false;

	uint64_t many = from.number ( 8 );
	uint64_t whole = from.number ( 8 );
	int64_t packed = from.count ( 1 );

	if ( whole > static_cast < uint64_t > ( CRATE_OPEN_MOST ) || !crate_open ( from, packed, static_cast < int64_t > ( whole ), open ) )
		return false;

	for ( int32_t i = 0; i < open.count ( ) && static_cast < uint64_t > ( layer.tokens.count ( ) ) < many; i++ ) {

		if ( open [ i ] != 0 )
			continue;

		layer.tokens.push ( stock::text ( reinterpret_cast < const char* > ( open.data ( ) ) + start, i - start ) );
		start = i + 1;

	}

	if ( static_cast < uint64_t > ( layer.tokens.count ( ) ) != many || !crate_section ( layer, "STRINGS", from ) )
		return false;

	int64_t strings = from.count ( 4 );

	for ( int64_t i = 0; i < strings; i++ )
		layer.strings.push ( static_cast < int32_t > ( from.number ( 4 ) ) );

	return !from.bad;

}

bool models::crate_path_make ( usd_layer& layer, const stock::text& above, int64_t token, int64_t& letters, stock::text& out ) {

	bool property = token < 0;
	int64_t at = property ? -token : token;
	stock::writer made;

	if ( above.empty ( ) ) {

		out = stock::text ( "/" );

		return true;

	}

	if ( at >= layer.tokens.count ( ) )
		return false;

	const stock::text& word = layer.tokens [ static_cast < int32_t > ( at ) ];

	letters += above.size ( ) + word.size ( ) + 1;

	if ( above.size ( ) + word.size ( ) >= USD_PATH_MOST || letters > CRATE_PATH_LETTERS_MOST )
		return false;

	if ( property )
		out = made.add ( above ).letter ( '.' ).add ( word ).take ( );
	else if ( word.starts ( "{" ) || word.starts ( "[" ) || word.starts ( "." ) )
		out = made.add ( above ).add ( word ).take ( );
	else
		out = usd_child ( above, word );

	return true;

}

bool models::crate_paths ( usd_layer& layer ) {

	crate_reading from;
	stock::list < int64_t > places;
	stock::list < int64_t > words;
	stock::list < int64_t > jumps;
	stock::list < int32_t > open;
	stock::list < int32_t > above;
	int64_t letters = 0;
	int32_t seen = 0;
	int32_t at = 0;
	int32_t parent = -1;

	if ( !crate_section ( layer, "PATHS", from ) )
		return false;

	uint64_t many = from.number ( 8 );
	uint64_t again = from.number ( 8 );

	if ( from.bad || many != again || many > USD_SPECS_MOST )
		return false;

	int32_t count = static_cast < int32_t > ( many );

	if ( !crate_wholes ( from, count, 4, places ) || !crate_wholes ( from, count, 4, words ) || !crate_wholes ( from, count, 4, jumps ) )
		return false;

	layer.paths.resize ( count );

	while ( at < count ) {

		int64_t place = places [ at ];
		int64_t jump = jumps [ at ];
		bool child = jump > 0 || jump == -1;
		stock::text made;

		if ( place < 0 || place >= count || jump < -2 || jump >= count - at || seen++ >= count || !crate_path_make ( layer, parent < 0 ? stock::text ( ) : layer.paths [ parent ], words [ at ], letters, made ) )
			return false;

		layer.paths [ static_cast < int32_t > ( place ) ] = stock::move ( made );

		if ( jump > 0 ) {

			open.push ( at + static_cast < int32_t > ( jump ) );
			above.push ( parent );

		}

		if ( child ) {

			parent = static_cast < int32_t > ( place );
			at++;

		} else if ( jump == 0 ) {

			at++;

		} else if ( !open.empty ( ) ) {

			at = open.back ( );
			parent = above.back ( );
			open.pop ( );
			above.pop ( );

		} else {

			return true;

		}

	}

	return count == 0;

}

bool models::crate_specs ( usd_layer& layer ) {

	crate_reading from;
	stock::list < int64_t > names;
	stock::list < int64_t > sets;
	stock::list < int64_t > places;
	stock::list < int64_t > groups;
	stock::list < int64_t > forms;
	stock::list < uint8_t > packed;
	usd_value words;
	int32_t held = 0;

	if ( !crate_section ( layer, "FIELDS", from ) )
		return false;

	int64_t fields = static_cast < int64_t > ( stock::min ( from.number ( 8 ), static_cast < uint64_t > ( USD_NUMBERS_MOST ) ) );

	if ( fields > USD_FIELDS_MOST || !crate_wholes ( from, fields, 4, names ) )
		return false;

	int64_t size = fields > 0 ? from.count ( 1 ) : 0;

	if ( fields > 0 && ( !crate_open ( from, size, fields * 8, packed ) || packed.count ( ) != fields * 8 ) )
		return false;

	if ( !crate_section ( layer, "FIELDSETS", from ) )
		return false;

	uint64_t many = from.number ( 8 );

	if ( many > USD_FIELDS_MOST * 2ull || !crate_wholes ( from, static_cast < int64_t > ( many ), 4, sets ) || !crate_section ( layer, "SPECS", from ) )
		return false;

	uint64_t specs = from.number ( 8 );

	if ( from.bad || specs > USD_SPECS_MOST || !crate_wholes ( from, static_cast < int64_t > ( specs ), 4, places ) || !crate_wholes ( from, static_cast < int64_t > ( specs ), 4, groups ) || !crate_wholes ( from, static_cast < int64_t > ( specs ), 4, forms ) )
		return false;

	layer.specs.reserve ( static_cast < int32_t > ( specs ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( specs ); i++ ) {

		int64_t at = groups [ i ];

		if ( places [ i ] < 0 || places [ i ] >= layer.paths.count ( ) || at < 0 || at > sets.count ( ) )
			return false;

		usd_spec* made = usd_spec_make ( layer, layer.paths [ static_cast < int32_t > ( places [ i ] ) ], forms [ i ] > 0 && forms [ i ] <= static_cast < int64_t > ( usd_form::VARIANT_SET ) ? static_cast < usd_form > ( forms [ i ] ) : usd_form::NONE );

		if ( !made || !made->fields.empty ( ) )
			return false;

		for ( ; at < sets.count ( ) && sets [ static_cast < int32_t > ( at ) ] >= 0; at++ ) {

			int64_t field = sets [ static_cast < int32_t > ( at ) ];
			usd_field one;

			if ( field >= fields || names [ static_cast < int32_t > ( field ) ] < 0 || names [ static_cast < int32_t > ( field ) ] >= layer.tokens.count ( ) || held++ >= USD_FIELDS_MOST )
				return false;

			one.name = static_cast < int32_t > ( names [ static_cast < int32_t > ( field ) ] );
			stock::bytes_copy ( &one.packed, packed.data ( ) + field * 8, 8 );
			made->fields.push ( one );

			const stock::text& name = layer.tokens [ one.name ];
			bool children = name == "primChildren";

			if ( ( !children && name != "properties" ) || !crate_value ( layer, one.packed, words ) || !words.array )
				continue;

			held += words.words.count ( );
			( children ? made->children : made->properties ) = stock::move ( words.words );

		}

	}

	return true;

}

bool models::crate_read ( usd_layer& layer, stock::text& why ) {

	bool head = crate_is ( layer.bytes.data ( ), layer.bytes.count ( ) ) && layer.bytes.count ( ) >= CRATE_HEAD;

	if ( head && ( layer.bytes [ 8 ] != 0 || layer.bytes [ 9 ] < CRATE_VERSION_LEAST || layer.bytes [ 9 ] > CRATE_VERSION_MOST ) ) {

		why = stock::writer ( ).add ( "the USD file has version " ).number ( layer.bytes [ 8 ] ).add ( "." ).number ( layer.bytes [ 9 ] ).add ( ", and Lathe reads 0." ).number ( CRATE_VERSION_LEAST ).add ( " to 0." ).number ( CRATE_VERSION_MOST ).take ( );

		return false;

	}

	layer.version = head ? layer.bytes [ 9 ] : 0;

	if ( head && crate_tokens ( layer ) && crate_paths ( layer ) && crate_specs ( layer ) )
		return true;

	why = stock::text ( "the USD file is damaged" );

	return false;

}

int32_t models::crate_index ( const usd_layer& layer, uint64_t packed ) {

	return static_cast < int32_t > ( stock::min ( packed & 0xFFFFFFFFFFFFull, static_cast < uint64_t > ( layer.bytes.count ( ) ) ) );

}

stock::text models::crate_word ( const usd_layer& layer, uint64_t index, usd_type type ) {

	if ( type == usd_type::STRING )
		index = index < static_cast < uint64_t > ( layer.strings.count ( ) ) ? static_cast < uint32_t > ( layer.strings [ static_cast < int32_t > ( index ) ] ) : ~0ull;

	if ( type == usd_type::PATHS )
		return index < static_cast < uint64_t > ( layer.paths.count ( ) ) ? layer.paths [ static_cast < int32_t > ( index ) ] : stock::text ( );

	return index < static_cast < uint64_t > ( layer.tokens.count ( ) ) ? layer.tokens [ static_cast < int32_t > ( index ) ] : stock::text ( );

}

double models::crate_real ( uint64_t bits, usd_type base ) {

	if ( base == usd_type::DOUBLE )
		return __builtin_bit_cast ( double, bits );

	if ( base == usd_type::FLOAT )
		return static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( bits ) ) );

	if ( base == usd_type::HALF )
		return static_cast < double > ( stock::half_to_float ( static_cast < uint16_t > ( bits ) ) );

	if ( base == usd_type::INT )
		return static_cast < double > ( static_cast < int32_t > ( static_cast < uint32_t > ( bits ) ) );

	if ( base == usd_type::INT64 )
		return static_cast < double > ( static_cast < int64_t > ( bits ) );

	return static_cast < double > ( bits );

}

bool models::crate_inline ( const usd_layer& layer, uint64_t packed, usd_type type, usd_value& out ) {

	usd_shape shape = usd_shape_of ( type );
	uint32_t bits = static_cast < uint32_t > ( packed );
	int32_t kind = static_cast < int32_t > ( type );

	if ( type == usd_type::STRING || type == usd_type::TOKEN || type == usd_type::ASSET ) {

		out.words.push ( crate_word ( layer, bits, type ) );

		return true;

	}

	if ( type == usd_type::SPECIFIER || type == usd_type::PERMISSION || type == usd_type::VARIABILITY ) {

		out.numbers.push ( static_cast < double > ( bits ) );

		return true;

	}

	if ( shape.bytes == 0 )
		return type == usd_type::DICTIONARY;

	if ( shape.width == 1 ) {

		out.numbers.push ( crate_real ( bits, shape.base == usd_type::DOUBLE ? usd_type::FLOAT : shape.base == usd_type::INT64 ? usd_type::INT : shape.base ) );

		return true;

	}

	bool square = kind >= static_cast < int32_t > ( usd_type::MATRIX2 ) && kind <= static_cast < int32_t > ( usd_type::MATRIX4 );
	int32_t side = square ? kind - static_cast < int32_t > ( usd_type::MATRIX2 ) + 2 : shape.width;

	out.width = shape.width;
	out.numbers.fill ( shape.width, 0.0 );

	for ( int32_t i = 0; i < side; i++ )
		out.numbers [ square ? i * side + i : i ] = static_cast < double > ( static_cast < int8_t > ( bits >> ( i * 8 ) & 255 ) );

	return true;

}

bool models::crate_array ( const usd_layer& layer, uint64_t packed, usd_type type, usd_value& out ) {

	usd_shape shape = usd_shape_of ( type );
	crate_reading from;
	stock::list < int64_t > wholes;
	bool whole = type == usd_type::INT || type == usd_type::UINT || type == usd_type::INT64 || type == usd_type::UINT64;
	bool real = type == usd_type::HALF || type == usd_type::FLOAT || type == usd_type::DOUBLE;

	out.array = true;
	out.width = shape.width;
	from.layer = &layer;
	from.end = layer.bytes.count ( );
	from.at = crate_index ( layer, packed );

	if ( from.at == 0 )
		return true;

	if ( layer.version == CRATE_VERSION_LEAST )
		from.number ( 4 );

	uint64_t many = from.number ( layer.version < CRATE_VERSION_LONG ? 4 : 8 );

	if ( from.bad || shape.bytes == 0 || many > static_cast < uint64_t > ( USD_NUMBERS_MOST / shape.width ) )
		return false;

	int32_t count = static_cast < int32_t > ( many ) * shape.width;
	bool squeezed = ( packed >> 56 & CRATE_SQUEEZED ) && many >= 16;

	if ( squeezed && whole ) {

		if ( !crate_wholes ( from, count, shape.bytes, wholes ) )
			return false;

		out.numbers.reserve ( count );

		for ( int64_t one : wholes )
			out.numbers.push ( type == usd_type::UINT ? static_cast < double > ( static_cast < uint32_t > ( one ) ) : static_cast < double > ( one ) );

		return true;

	}

	if ( squeezed && real ) {

		uint64_t kind = from.number ( 1 );
		stock::list < double > values;

		if ( kind == 't' ) {

			uint64_t held = from.number ( 4 );

			if ( from.bad || held > static_cast < uint64_t > ( ( from.end - from.at ) / shape.bytes ) )
				return false;

			for ( uint64_t i = 0; i < held; i++ )
				values.push ( crate_real ( from.number ( shape.bytes ), shape.base ) );

		}

		if ( ( kind != 't' && kind != 'i' ) || !crate_wholes ( from, count, 4, wholes ) )
			return false;

		out.numbers.reserve ( count );

		for ( int64_t one : wholes ) {

			if ( kind == 't' && ( one < 0 || one >= values.count ( ) ) )
				return false;

			out.numbers.push ( kind == 't' ? values [ static_cast < int32_t > ( one ) ] : static_cast < double > ( one ) );

		}

		return true;

	}

	if ( static_cast < int64_t > ( count ) * shape.bytes > from.end - from.at )
		return false;

	if ( type == usd_type::STRING || type == usd_type::TOKEN || type == usd_type::ASSET ) {

		for ( int32_t i = 0; i < count; i++ )
			out.words.push ( crate_word ( layer, from.number ( 4 ), type ) );

		return !from.bad;

	}

	out.numbers.reserve ( count );

	for ( int32_t i = 0; i < count; i++ )
		out.numbers.push ( crate_real ( from.number ( shape.bytes ), shape.base ) );

	return !from.bad;

}

bool models::crate_words ( const usd_layer& layer, crate_reading& from, usd_type type, usd_value& out ) {

	int64_t many = from.count ( 4 );

	out.array = true;

	for ( int64_t i = 0; i < many; i++ )
		out.words.push ( crate_word ( layer, from.number ( 4 ), type ) );

	return !from.bad;

}

bool models::crate_value ( const usd_layer& layer, uint64_t packed, usd_value& out ) {

	usd_type type = static_cast < usd_type > ( packed >> 48 & 255 );
	usd_shape shape = usd_shape_of ( type );
	crate_reading from;

	out = usd_value ( );
	out.type = type;

	if ( type == usd_type::BLOCK ) {

		out.blocked = true;

		return true;

	}

	if ( packed >> 56 & CRATE_ARRAY )
		return crate_array ( layer, packed, type, out );

	if ( packed >> 56 & CRATE_INLINE )
		return crate_inline ( layer, packed, type, out );

	from.layer = &layer;
	from.end = layer.bytes.count ( );
	from.at = crate_index ( layer, packed );

	if ( type == usd_type::TOKENS )
		return crate_words ( layer, from, usd_type::TOKEN, out );

	if ( type == usd_type::STRINGS )
		return crate_words ( layer, from, usd_type::STRING, out );

	if ( type == usd_type::PATHS )
		return crate_words ( layer, from, usd_type::PATHS, out );

	if ( type == usd_type::DOUBLES ) {

		int64_t many = from.count ( 8 );

		out.array = true;
		out.numbers.reserve ( static_cast < int32_t > ( many ) );

		for ( int64_t i = 0; i < many; i++ )
			out.numbers.push ( crate_real ( from.number ( 8 ), usd_type::DOUBLE ) );

		return !from.bad;

	}

	if ( type == usd_type::OFFSETS ) {

		int64_t many = from.count ( 16 );

		for ( int64_t i = 0; i < many * 2; i++ )
			out.numbers.push ( crate_real ( from.number ( 8 ), usd_type::DOUBLE ) );

		return !from.bad;

	}

	if ( type == usd_type::SELECTIONS ) {

		int64_t many = from.count ( 8 );

		for ( int64_t i = 0; i < many * 2; i++ )
			out.words.push ( crate_word ( layer, from.number ( 4 ), usd_type::STRING ) );

		return !from.bad;

	}

	if ( shape.bytes == 0 || type == usd_type::STRING || type == usd_type::TOKEN || type == usd_type::ASSET )
		return false;

	out.width = shape.width;

	for ( int32_t i = 0; i < shape.width; i++ )
		out.numbers.push ( crate_real ( from.number ( shape.bytes ), shape.base ) );

	return !from.bad;

}

bool models::crate_times ( const usd_layer& layer, uint64_t packed, stock::list < double >& times, stock::list < usd_field >& samples ) {

	crate_reading from;
	usd_value at;

	times.clear ( );
	samples.clear ( );

	if ( static_cast < usd_type > ( packed >> 48 & 255 ) != usd_type::TIMES )
		return false;

	from.layer = &layer;
	from.end = layer.bytes.count ( );
	from.at = crate_index ( layer, packed );

	for ( int32_t part = 0; part < 2; part++ ) {

		int64_t start = from.at;
		uint64_t ahead = from.number ( 8 );

		if ( from.bad || ahead > static_cast < uint64_t > ( from.end - start ) )
			return false;

		from.at = start + static_cast < int64_t > ( ahead );

		if ( part == 0 && ( !crate_value ( layer, from.number ( 8 ), at ) || at.type != usd_type::DOUBLES ) )
			return false;

	}

	int64_t many = from.count ( 8 );

	if ( from.bad || many != at.numbers.count ( ) )
		return false;

	for ( int64_t i = 0; i < many; i++ ) {

		usd_field one;

		one.packed = from.number ( 8 );
		samples.push ( one );

	}

	times = stock::move ( at.numbers );

	return !from.bad;

}

void models::crate_dictionary_pass ( crate_reading& from ) {

	int64_t many = from.count ( 12 );

	for ( int64_t i = 0; i < many && !from.bad; i++ ) {

		from.number ( 4 );

		int64_t start = from.at;
		uint64_t ahead = from.number ( 8 );

		if ( from.bad || ahead > static_cast < uint64_t > ( from.end - start ) ) {

			from.bad = true;

			return;

		}

		from.at = start + static_cast < int64_t > ( ahead );
		from.number ( 8 );

	}

}

bool models::crate_item ( const usd_layer& layer, crate_reading& from, usd_type type, usd_item& out ) {

	bool reference = type == usd_type::REFERENCE_LIST;

	out = usd_item ( );

	if ( type == usd_type::TOKEN_LIST || type == usd_type::STRING_LIST ) {

		out.path = crate_word ( layer, from.number ( 4 ), type == usd_type::STRING_LIST ? usd_type::STRING : usd_type::TOKEN );

		return !from.bad;

	}

	if ( type == usd_type::PATH_LIST ) {

		out.path = crate_word ( layer, from.number ( 4 ), usd_type::PATHS );

		return !from.bad;

	}

	out.asset = crate_word ( layer, from.number ( 4 ), usd_type::STRING );
	out.path = crate_word ( layer, from.number ( 4 ), usd_type::PATHS );

	if ( reference || layer.version >= CRATE_VERSION_OFFSETS ) {

		out.offset = crate_real ( from.number ( 8 ), usd_type::DOUBLE );
		out.scale = crate_real ( from.number ( 8 ), usd_type::DOUBLE );

	}

	if ( reference )
		crate_dictionary_pass ( from );

	return !from.bad;

}

bool models::crate_listing ( const usd_layer& layer, uint64_t packed, usd_listing& out ) {

	const usd_items order [ USD_ITEMS ] = { usd_items::WHOLE, usd_items::ADDED, usd_items::FRONT, usd_items::BACK, usd_items::GONE, usd_items::ORDER };
	const uint8_t marks [ USD_ITEMS ] = { 0x02, 0x04, 0x20, 0x40, 0x08, 0x10 };
	usd_type type = static_cast < usd_type > ( packed >> 48 & 255 );
	crate_reading from;

	out = usd_listing ( );
	from.layer = &layer;
	from.end = layer.bytes.count ( );
	from.at = crate_index ( layer, packed );

	if ( type == usd_type::PAYLOAD ) {

		usd_item one;

		out.whole = true;

		if ( !crate_item ( layer, from, type, one ) )
			return false;

		out.items [ static_cast < int32_t > ( usd_items::WHOLE ) ].push ( one );

		return true;

	}

	if ( type != usd_type::TOKEN_LIST && type != usd_type::STRING_LIST && type != usd_type::PATH_LIST && type != usd_type::REFERENCE_LIST && type != usd_type::PAYLOAD_LIST )
		return false;

	uint64_t held = from.number ( 1 );

	out.whole = held & 1;

	for ( int32_t i = 0; i < USD_ITEMS; i++ ) {

		if ( !( held & marks [ i ] ) )
			continue;

		int64_t many = from.count ( 4 );

		for ( int64_t k = 0; k < many; k++ ) {

			usd_item one;

			if ( !crate_item ( layer, from, type, one ) )
				return false;

			out.items [ static_cast < int32_t > ( order [ i ] ) ].push ( one );

		}

	}

	return !from.bad;

}