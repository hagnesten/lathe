#include "models/usd/crating/crating.h"
#include "models/usd/crate/crate.h"
#include "stock/codecs/lz4/lz4.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void models::crating_put ( crating& state, uint64_t value, int32_t bytes ) {

	state.out->add ( reinterpret_cast < const uint8_t* > ( &value ), bytes );

}

void models::crating_squeeze ( crating& state, const stock::list < uint8_t >& bytes ) {

	stock::list < uint8_t > packed;

	packed.push ( 0 );
	stock::lz4_pack ( bytes.data ( ), bytes.count ( ), packed );
	crating_put ( state, static_cast < uint64_t > ( packed.count ( ) ), 8 );
	state.out->add ( packed.data ( ), packed.count ( ) );

}

void models::crating_wholes ( crating& state, const stock::list < int32_t >& values ) {

	stock::table < int32_t, int32_t > counts;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > steps;
	int32_t common = 0;
	int32_t most = 0;
	uint32_t last = 0;

	if ( values.empty ( ) )
		return;

	for ( int32_t value : values ) {

		int32_t step = static_cast < int32_t > ( static_cast < uint32_t > ( value ) - last );
		int32_t many = ++counts.at_or_add ( step );

		last = static_cast < uint32_t > ( value );

		if ( many <= most )
			continue;

		most = many;
		common = step;

	}

	plain.add ( reinterpret_cast < const uint8_t* > ( &common ), 4 );
	plain.resize ( 4 + ( values.count ( ) * 2 + 7 ) / 8 );
	last = 0;

	for ( int32_t i = 0; i < values.count ( ); i++ ) {

		int32_t step = static_cast < int32_t > ( static_cast < uint32_t > ( values [ i ] ) - last );
		int32_t code = step == common ? 0 : step >= -128 && step < 128 ? 1 : step >= -32768 && step < 32768 ? 2 : 3;

		last = static_cast < uint32_t > ( values [ i ] );
		plain [ 4 + i / 4 ] = static_cast < uint8_t > ( plain [ 4 + i / 4 ] | code << ( i % 4 * 2 ) );
		steps.add ( reinterpret_cast < const uint8_t* > ( &step ), code == 0 ? 0 : 1 << ( code - 1 ) );

	}

	plain.add ( steps.data ( ), steps.count ( ) );
	crating_squeeze ( state, plain );

}

int32_t models::crating_token ( crating& state, const stock::text& word ) {

	const int32_t* known = state.token_of.find ( word );

	if ( known )
		return *known;

	state.token_of.set ( word, state.tokens.count ( ) );
	state.tokens.push ( word );

	return state.tokens.count ( ) - 1;

}

int32_t models::crating_string ( crating& state, const stock::text& word ) {

	const int32_t* known = state.string_of.find ( word );

	if ( known )
		return *known;

	state.string_of.set ( word, state.strings.count ( ) );
	state.strings.push ( crating_token ( state, word ) );

	return state.strings.count ( ) - 1;

}

stock::text models::crating_above ( const stock::text& path ) {

	int32_t at = path.size ( ) - 1;

	if ( path == "/" )
		return stock::text ( );

	if ( path [ at ] == '}' )
		return path.part ( 0, path.find_last ( '{' ) );

	while ( at > 0 && path [ at ] != '/' && path [ at ] != '.' && path [ at ] != '}' )
		at--;

	return path.part ( 0, path [ at ] == '}' || at == 0 ? at + 1 : at );

}

int32_t models::crating_path ( crating& state, const stock::text& path ) {

	const int32_t* known = state.path_of.find ( path );

	if ( known )
		return *known;

	if ( path != "/" )
		crating_path ( state, crating_above ( path ) );

	state.path_of.set ( path, state.paths.count ( ) );
	state.paths.push ( path );

	return state.paths.count ( ) - 1;

}

int64_t models::crating_align ( crating& state ) {

	while ( state.out->count ( ) % 8 != 0 )
		state.out->push ( 0 );

	return state.out->count ( );

}

uint64_t models::crating_made ( usd_type type, uint32_t flags, uint64_t payload ) {

	return static_cast < uint64_t > ( flags ) << 56 | static_cast < uint64_t > ( type ) << 48 | payload;

}

models::usd_type models::crating_type ( const stock::text& name, const usd_value& value ) {

	const char* const tokens [ ] = { "typeName", "interpolation", "upAxis", "defaultPrim", "kind", "colorSpace" };
	const char* const wholes [ ] = { "elementSize", "startFrame", "endFrame" };

	if ( value.type != usd_type::NONE )
		return value.type;

	for ( const char* one : tokens )
		if ( name == one )
			return usd_type::TOKEN;

	for ( const char* one : wholes )
		if ( name == one )
			return usd_type::INT;

	return name == "active" || name == "instanceable" || name == "hidden" ? usd_type::BOOL : value.words.empty ( ) ? usd_type::DOUBLE : usd_type::STRING;

}

uint32_t models::crating_word ( crating& state, usd_type type, const stock::text& word ) {

	return static_cast < uint32_t > ( type == usd_type::STRING ? crating_string ( state, word ) : crating_token ( state, word ) );

}

uint64_t models::crating_bits ( double value, usd_type base ) {

	if ( base == usd_type::DOUBLE )
		return stock::double_bits ( value );

	if ( base == usd_type::FLOAT )
		return stock::float_bits ( static_cast < float > ( value ) );

	if ( base == usd_type::HALF )
		return stock::half_from_float ( static_cast < float > ( value ) );

	return static_cast < uint64_t > ( stock::to_int64 ( value ) );

}

uint64_t models::crating_array ( crating& state, usd_type type, const usd_value& value ) {

	usd_shape shape = usd_shape_of ( type );
	bool worded = type == usd_type::STRING || type == usd_type::TOKEN || type == usd_type::ASSET;
	int32_t count = worded ? value.words.count ( ) : value.numbers.count ( ) / shape.width;
	bool squeezed = type == usd_type::INT && count >= CRATING_SQUEEZE_LEAST;
	stock::list < int32_t > wholes;
	stock::list < uint32_t > words;

	if ( count == 0 )
		return crating_made ( type, CRATE_ARRAY, 0 );

	for ( const stock::text& one : value.words )
		words.push ( crating_word ( state, type, one ) );

	uint64_t at = static_cast < uint64_t > ( crating_align ( state ) );

	crating_put ( state, static_cast < uint64_t > ( count ), 8 );

	if ( worded ) {

		state.out->add ( reinterpret_cast < const uint8_t* > ( words.data ( ) ), count * 4 );

		return crating_made ( type, CRATE_ARRAY, at );

	}

	for ( double one : value.numbers ) {

		if ( squeezed )
			wholes.push ( stock::to_int32 ( one ) );
		else
			crating_put ( state, crating_bits ( one, shape.base ), shape.bytes );

	}

	if ( squeezed )
		crating_wholes ( state, wholes );

	return crating_made ( type, CRATE_ARRAY | ( squeezed ? CRATE_SQUEEZED : 0u ), at );

}

uint64_t models::crating_value ( crating& state, const stock::text& name, const usd_value& value ) {

	usd_type type = crating_type ( name, value );
	usd_shape shape = usd_shape_of ( type );
	stock::list < uint32_t > words;

	if ( value.blocked )
		return crating_made ( usd_type::BLOCK, CRATE_INLINE, 0 );

	if ( type == usd_type::STRINGS || type == usd_type::TOKENS || type == usd_type::SELECTIONS ) {

		for ( const stock::text& one : value.words )
			words.push ( crating_word ( state, type == usd_type::TOKENS ? usd_type::TOKEN : usd_type::STRING, one ) );

		uint64_t at = static_cast < uint64_t > ( crating_align ( state ) );

		crating_put ( state, static_cast < uint64_t > ( type == usd_type::SELECTIONS ? words.count ( ) / 2 : words.count ( ) ), 8 );
		state.out->add ( reinterpret_cast < const uint8_t* > ( words.data ( ) ), words.count ( ) * 4 );

		return crating_made ( type, 0, at );

	}

	if ( type == usd_type::OFFSETS || type == usd_type::DOUBLES ) {

		uint64_t at = static_cast < uint64_t > ( crating_align ( state ) );

		crating_put ( state, static_cast < uint64_t > ( type == usd_type::OFFSETS ? value.numbers.count ( ) / 2 : value.numbers.count ( ) ), 8 );

		for ( double one : value.numbers )
			crating_put ( state, stock::double_bits ( one ), 8 );

		return crating_made ( type, 0, at );

	}

	if ( value.array )
		return crating_array ( state, type, value );

	if ( type == usd_type::STRING || type == usd_type::TOKEN || type == usd_type::ASSET )
		return crating_made ( type, CRATE_INLINE, crating_word ( state, type, value.words.empty ( ) ? stock::text ( ) : value.words [ 0 ] ) );

	double first = value.numbers.empty ( ) ? 0.0 : value.numbers [ 0 ];

	if ( type == usd_type::SPECIFIER || type == usd_type::VARIABILITY )
		return crating_made ( type, CRATE_INLINE, static_cast < uint64_t > ( stock::to_int32 ( first ) ) );

	if ( shape.width == 1 && shape.bytes <= 4 )
		return crating_made ( type, CRATE_INLINE, crating_bits ( first, shape.base ) & 0xFFFFFFFFull );

	if ( shape.width == 1 && shape.base == usd_type::DOUBLE && static_cast < double > ( static_cast < float > ( first ) ) == first )
		return crating_made ( type, CRATE_INLINE, crating_bits ( first, usd_type::FLOAT ) );

	if ( shape.bytes == 0 )
		return crating_made ( usd_type::DICTIONARY, CRATE_INLINE, 0 );

	uint64_t at = static_cast < uint64_t > ( crating_align ( state ) );

	for ( int32_t i = 0; i < shape.width; i++ )
		crating_put ( state, crating_bits ( i < value.numbers.count ( ) ? value.numbers [ i ] : 0.0, shape.base ), shape.bytes );

	return crating_made ( type, 0, at );

}

uint64_t models::crating_times ( crating& state, const stock::text& name, const usd_held& held ) {

	stock::list < uint64_t > values;
	usd_value times;

	times.type = usd_type::DOUBLES;
	times.numbers = held.times;

	for ( int32_t one : held.samples )
		values.push ( crating_value ( state, name, state.layer->held [ one ].value ) );

	uint64_t keys = crating_value ( state, name, times );
	uint64_t at = static_cast < uint64_t > ( crating_align ( state ) );

	crating_put ( state, 8, 8 );
	crating_put ( state, keys, 8 );
	crating_put ( state, 8, 8 );
	crating_put ( state, static_cast < uint64_t > ( values.count ( ) ), 8 );

	for ( uint64_t one : values )
		crating_put ( state, one, 8 );

	return crating_made ( usd_type::TIMES, 0, at );

}

uint64_t models::crating_listing ( crating& state, const stock::text& name, const usd_listing& listing ) {

	const usd_items order [ USD_ITEMS ] = { usd_items::WHOLE, usd_items::ADDED, usd_items::FRONT, usd_items::BACK, usd_items::GONE, usd_items::ORDER };
	const uint8_t marks [ USD_ITEMS ] = { 0x02, 0x04, 0x20, 0x40, 0x08, 0x10 };
	usd_type type = name == "references" ? usd_type::REFERENCE_LIST : name == "payload" ? usd_type::PAYLOAD_LIST : name == "apiSchemas" ? usd_type::TOKEN_LIST : name == "variantSetNames" ? usd_type::STRING_LIST : usd_type::PATH_LIST;
	uint8_t head = listing.whole ? 1 : 0;

	for ( int32_t i = 0; i < USD_ITEMS; i++ )
		if ( !listing.items [ static_cast < int32_t > ( order [ i ] ) ].empty ( ) )
			head = static_cast < uint8_t > ( head | marks [ i ] );

	uint64_t at = static_cast < uint64_t > ( crating_align ( state ) );

	crating_put ( state, head, 1 );

	for ( usd_items kind : order ) {

		const stock::list < usd_item >& items = listing.items [ static_cast < int32_t > ( kind ) ];

		if ( items.empty ( ) )
			continue;

		crating_put ( state, static_cast < uint64_t > ( items.count ( ) ), 8 );

		for ( const usd_item& one : items ) {

			if ( type == usd_type::TOKEN_LIST || type == usd_type::STRING_LIST ) {

				crating_put ( state, crating_word ( state, type == usd_type::TOKEN_LIST ? usd_type::TOKEN : usd_type::STRING, one.path ), 4 );

				continue;

			}

			if ( type != usd_type::PATH_LIST )
				crating_put ( state, static_cast < uint64_t > ( crating_string ( state, one.asset ) ), 4 );

			crating_put ( state, static_cast < uint64_t > ( one.path.empty ( ) ? 0 : crating_path ( state, one.path ) ), 4 );

			if ( type == usd_type::PATH_LIST )
				continue;

			crating_put ( state, stock::double_bits ( one.offset ), 8 );
			crating_put ( state, stock::double_bits ( one.scale ), 8 );

			if ( type == usd_type::REFERENCE_LIST )
				crating_put ( state, 0, 8 );

		}

	}

	return crating_made ( type, 0, at );

}

void models::crating_field ( crating& state, const char* name, uint64_t value ) {

	state.sets.push ( state.field_names.count ( ) );
	state.field_names.push ( crating_token ( state, stock::text ( name ) ) );
	state.field_values.push ( value );

}

void models::crating_names ( crating& state, const char* name, const stock::list < stock::text >& words ) {

	usd_value value;

	if ( words.empty ( ) )
		return;

	value.type = usd_type::TOKENS;
	value.words = words;
	crating_field ( state, name, crating_value ( state, stock::text ( name ), value ) );

}

void models::crating_specs ( crating& state ) {

	const usd_layer& layer = *state.layer;

	for ( int32_t i = 0; i < layer.specs.count ( ); i++ ) {

		const usd_spec& spec = layer.specs [ i ];

		state.set_of.push ( state.sets.count ( ) );

		for ( const usd_field& field : spec.fields ) {

			const stock::text& name = layer.tokens [ field.name ];
			const usd_held& held = layer.held [ field.held ];

			crating_field ( state, name.get ( ), held.listing >= 0 ? crating_listing ( state, name, layer.listings [ held.listing ] ) : name == "timeSamples" ? crating_times ( state, name, held ) : crating_value ( state, name, held.value ) );

		}

		crating_names ( state, "primChildren", spec.children );
		crating_names ( state, "properties", spec.properties );
		state.sets.push ( -1 );

	}

}

void models::crating_tree ( crating& state ) {

	stock::list < int32_t > first;
	stock::list < int32_t > last;
	stock::list < int32_t > next;
	stock::list < int32_t > places;
	stock::list < int32_t > words;
	stock::list < int32_t > jumps;
	stock::list < int32_t > open;
	stock::list < int32_t > waiting;

	first.fill ( state.paths.count ( ), -1 );
	last.fill ( state.paths.count ( ), -1 );
	next.fill ( state.paths.count ( ), -1 );

	for ( int32_t i = 1; i < state.paths.count ( ); i++ ) {

		int32_t above = *state.path_of.find ( crating_above ( state.paths [ i ] ) );

		( last [ above ] < 0 ? first [ above ] : next [ last [ above ] ] ) = i;
		last [ above ] = i;

	}

	open.push ( 0 );
	waiting.push ( -1 );

	while ( !open.empty ( ) ) {

		int32_t at = open.back ( );
		int32_t before = waiting.back ( );
		const stock::text& path = state.paths [ at ];
		int32_t head = at == 0 ? 0 : crating_above ( path ).size ( );
		bool property = at > 0 && path [ head ] == '.';
		bool skipped = at > 0 && ( property || path [ head ] == '/' );
		int32_t word = at == 0 ? 0 : crating_token ( state, path.part ( head + ( skipped ? 1 : 0 ), path.size ( ) - head ) );

		open.pop ( );
		waiting.pop ( );

		if ( before >= 0 )
			jumps [ before ] = jumps [ before ] == -1 ? places.count ( ) - before : 0;

		places.push ( at );
		words.push ( property ? -word : word );
		jumps.push ( first [ at ] < 0 ? -2 : -1 );

		if ( next [ at ] >= 0 ) {

			open.push ( next [ at ] );
			waiting.push ( places.count ( ) - 1 );

		}

		if ( first [ at ] >= 0 ) {

			open.push ( first [ at ] );
			waiting.push ( -1 );

		}

	}

	crating_put ( state, static_cast < uint64_t > ( places.count ( ) ), 8 );
	crating_put ( state, static_cast < uint64_t > ( places.count ( ) ), 8 );
	crating_wholes ( state, places );
	crating_wholes ( state, words );
	crating_wholes ( state, jumps );

}

void models::crate_write ( const usd_layer& layer, stock::list < uint8_t >& out ) {

	const char* const names [ CRATING_SECTIONS ] = { "PATHS", "FIELDS", "FIELDSETS", "SPECS", "STRINGS", "TOKENS" };
	crating state;
	stock::list < int32_t > places;
	stock::list < int32_t > forms;
	stock::list < uint8_t > plain;

	out.clear ( );
	state.layer = &layer;
	state.out = &out;
	out.add ( reinterpret_cast < const uint8_t* > ( "PXR-USDC" ), 8 );
	crating_put ( state, CRATING_VERSION << 8, 8 );
	out.resize ( CRATE_HEAD );
	crating_token ( state, stock::text ( ) );
	crating_path ( state, stock::text ( "/" ) );

	for ( const stock::text& path : layer.places.keys )
		crating_path ( state, path );

	crating_specs ( state );
	state.starts [ 0 ] = crating_align ( state );
	crating_tree ( state );
	state.starts [ 1 ] = out.count ( );
	crating_put ( state, static_cast < uint64_t > ( state.field_names.count ( ) ), 8 );
	crating_wholes ( state, state.field_names );
	plain.add ( reinterpret_cast < const uint8_t* > ( state.field_values.data ( ) ), state.field_values.count ( ) * 8 );
	crating_squeeze ( state, plain );
	state.starts [ 2 ] = out.count ( );
	crating_put ( state, static_cast < uint64_t > ( state.sets.count ( ) ), 8 );
	crating_wholes ( state, state.sets );
	state.starts [ 3 ] = out.count ( );
	places.resize ( layer.specs.count ( ) );
	forms.resize ( layer.specs.count ( ) );

	for ( int32_t i = 0; i < layer.places.count ( ); i++ )
		places [ layer.places.values [ i ] ] = *state.path_of.find ( layer.places.keys [ i ] );

	for ( int32_t i = 0; i < layer.specs.count ( ); i++ )
		forms [ i ] = static_cast < int32_t > ( layer.specs [ i ].form );

	crating_put ( state, static_cast < uint64_t > ( layer.specs.count ( ) ), 8 );
	crating_wholes ( state, places );
	crating_wholes ( state, state.set_of );
	crating_wholes ( state, forms );
	state.starts [ 4 ] = out.count ( );
	crating_put ( state, static_cast < uint64_t > ( state.strings.count ( ) ), 8 );
	out.add ( reinterpret_cast < const uint8_t* > ( state.strings.data ( ) ), state.strings.count ( ) * 4 );
	state.starts [ 5 ] = out.count ( );
	plain.clear ( );

	for ( const stock::text& one : state.tokens )
		plain.add ( reinterpret_cast < const uint8_t* > ( one.get ( ) ), one.size ( ) + 1 );

	crating_put ( state, static_cast < uint64_t > ( state.tokens.count ( ) ), 8 );
	crating_put ( state, static_cast < uint64_t > ( plain.count ( ) ), 8 );
	crating_squeeze ( state, plain );
	state.starts [ 6 ] = out.count ( );

	int64_t table = out.count ( );

	stock::bytes_copy ( out.data ( ) + 16, &table, 8 );
	crating_put ( state, CRATING_SECTIONS, 8 );

	for ( int32_t i = 0; i < CRATING_SECTIONS; i++ ) {

		uint8_t name [ 16 ] = { };

		stock::bytes_copy ( name, names [ i ], stock::length ( names [ i ] ) );
		out.add ( name, 16 );
		crating_put ( state, static_cast < uint64_t > ( state.starts [ i ] ), 8 );
		crating_put ( state, static_cast < uint64_t > ( state.starts [ i + 1 ] - state.starts [ i ] ), 8 );

	}

}