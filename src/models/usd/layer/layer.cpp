#include "models/usd/layer/layer.h"
#include "models/usd/crate/crate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

models::usd_shape models::usd_shape_of ( usd_type type ) {

	const usd_type bases [ 4 ] = { usd_type::DOUBLE, usd_type::FLOAT, usd_type::HALF, usd_type::INT };
	const int32_t sizes [ 4 ] = { 8, 4, 2, 4 };
	int32_t at = static_cast < int32_t > ( type );

	if ( type == usd_type::BOOL || type == usd_type::UCHAR )
		return { type, 1, 1 };

	if ( type == usd_type::INT || type == usd_type::UINT || type == usd_type::FLOAT )
		return { type, 1, 4 };

	if ( type == usd_type::INT64 || type == usd_type::UINT64 || type == usd_type::DOUBLE )
		return { type, 1, 8 };

	if ( type == usd_type::HALF )
		return { type, 1, 2 };

	if ( type == usd_type::TIMECODE )
		return { usd_type::DOUBLE, 1, 8 };

	if ( type == usd_type::STRING || type == usd_type::TOKEN || type == usd_type::ASSET )
		return { type, 1, 4 };

	if ( at >= static_cast < int32_t > ( usd_type::MATRIX2 ) && at <= static_cast < int32_t > ( usd_type::MATRIX4 ) ) {

		int32_t side = at - static_cast < int32_t > ( usd_type::MATRIX2 ) + 2;

		return { usd_type::DOUBLE, side * side, 8 };

	}

	if ( at >= static_cast < int32_t > ( usd_type::QUATERNION_DOUBLE ) && at <= static_cast < int32_t > ( usd_type::QUATERNION_HALF ) ) {

		int32_t kind = at - static_cast < int32_t > ( usd_type::QUATERNION_DOUBLE );

		return { bases [ kind ], 4, sizes [ kind ] };

	}

	if ( at >= static_cast < int32_t > ( usd_type::DOUBLE2 ) && at <= static_cast < int32_t > ( usd_type::INT4 ) ) {

		int32_t kind = ( at - static_cast < int32_t > ( usd_type::DOUBLE2 ) ) % 4;

		return { bases [ kind ], ( at - static_cast < int32_t > ( usd_type::DOUBLE2 ) ) / 4 + 2, sizes [ kind ] };

	}

	return { };

}

bool models::usd_type_named ( const stock::text& name, usd_type& type, bool& array ) {

	const char* const plain [ ] = { "bool", "uchar", "int", "uint", "int64", "uint64", "half", "float", "double", "string", "token", "asset", "matrix2d", "matrix3d", "matrix4d", "quatd", "quatf", "quath", "double2", "float2", "half2", "int2", "double3", "float3", "half3", "int3", "double4", "float4", "half4", "int4" };
	const char* const spoken [ ] = { "point3", "normal3", "vector3", "color3", "color4", "texCoord2", "texCoord3" };
	const int32_t widths [ ] = { 3, 3, 3, 3, 4, 2, 3 };
	stock::text word = name;

	array = name.ends ( "[]" );

	if ( array )
		word = name.part ( 0, name.size ( ) - 2 );

	for ( int32_t i = 0; i < 30; i++ ) {

		if ( !( word == plain [ i ] ) )
			continue;

		type = static_cast < usd_type > ( i + 1 );

		return true;

	}

	for ( int32_t i = 0; i < 7; i++ ) {

		if ( !word.starts ( spoken [ i ] ) || word.size ( ) != stock::length ( spoken [ i ] ) + 1 )
			continue;

		char kind = word [ word.size ( ) - 1 ];
		int32_t base = kind == 'd' ? 0 : kind == 'f' ? 1 : kind == 'h' ? 2 : -1;

		if ( base < 0 )
			return false;

		type = static_cast < usd_type > ( static_cast < int32_t > ( usd_type::DOUBLE2 ) + ( widths [ i ] - 2 ) * 4 + base );

		return true;

	}

	type = word == "frame4d" ? usd_type::MATRIX4 : word == "timecode" ? usd_type::TIMECODE : word == "dictionary" ? usd_type::DICTIONARY : usd_type::NONE;

	return type != usd_type::NONE;

}

const models::usd_spec* models::usd_spec_at ( const usd_layer& layer, const stock::text& path ) {

	const int32_t* at = layer.places.find ( path );

	return at ? &layer.specs [ *at ] : nullptr;

}

models::usd_spec* models::usd_spec_make ( usd_layer& layer, const stock::text& path, usd_form form ) {

	const int32_t* at = layer.places.find ( path );

	if ( at )
		return &layer.specs [ *at ];

	if ( layer.specs.count ( ) >= USD_SPECS_MOST )
		return nullptr;

	layer.places.set ( path, layer.specs.count ( ) );
	layer.specs.push ( usd_spec ( ) );
	layer.specs.back ( ).form = form;

	return &layer.specs.back ( );

}

int32_t models::usd_token ( usd_layer& layer, const stock::text& word ) {

	const int32_t* known = layer.words.find ( word );

	if ( known )
		return *known;

	layer.words.set ( word, layer.tokens.count ( ) );
	layer.tokens.push ( word );

	return layer.tokens.count ( ) - 1;

}

const models::usd_field* models::usd_field_of ( const usd_layer& layer, const usd_spec& spec, const char* name ) {

	for ( const usd_field& one : spec.fields )
		if ( layer.tokens [ one.name ] == name )
			return &one;

	return nullptr;

}

stock::text models::usd_child ( const stock::text& path, const stock::text& name ) {

	stock::writer out;

	out.add ( path );

	if ( !path.ends ( "/" ) && !path.ends ( "}" ) )
		out.letter ( '/' );

	return out.add ( name ).take ( );

}

bool models::usd_value_of ( const usd_layer& layer, const usd_field& field, usd_value& out ) {

	out = usd_value ( );

	if ( field.held < 0 )
		return crate_value ( layer, field.packed, out );

	out = layer.held [ field.held ].value;

	return true;

}

bool models::usd_times_of ( const usd_layer& layer, const usd_field& field, stock::list < double >& times, stock::list < usd_field >& samples ) {

	times.clear ( );
	samples.clear ( );

	if ( field.held < 0 )
		return crate_times ( layer, field.packed, times, samples );

	times = layer.held [ field.held ].times;

	for ( int32_t at : layer.held [ field.held ].samples ) {

		usd_field one;

		one.held = at;
		samples.push ( one );

	}

	return times.count ( ) == samples.count ( );

}

bool models::usd_listing_of ( const usd_layer& layer, const usd_field& field, usd_listing& out ) {

	out = usd_listing ( );

	if ( field.held < 0 )
		return crate_listing ( layer, field.packed, out );

	int32_t at = layer.held [ field.held ].listing;

	if ( at < 0 )
		return false;

	out = layer.listings [ at ];

	return true;

}

bool models::usd_same ( const usd_item& a, const usd_item& b ) {

	return a.path == b.path && a.asset == b.asset;

}

int32_t models::usd_item_at ( const stock::list < usd_item >& items, const usd_item& one ) {

	for ( int32_t i = 0; i < items.count ( ); i++ )
		if ( usd_same ( items [ i ], one ) )
			return i;

	return -1;

}

void models::usd_listing_apply ( const usd_listing& change, stock::list < usd_item >& items ) {

	const stock::list < usd_item >& front = change.items [ static_cast < int32_t > ( usd_items::FRONT ) ];
	const stock::list < usd_item >& back = change.items [ static_cast < int32_t > ( usd_items::BACK ) ];

	if ( change.whole ) {

		items = change.items [ static_cast < int32_t > ( usd_items::WHOLE ) ];

		return;

	}

	for ( const usd_item& one : change.items [ static_cast < int32_t > ( usd_items::GONE ) ] )
		if ( usd_item_at ( items, one ) >= 0 )
			items.remove ( usd_item_at ( items, one ) );

	for ( const usd_item& one : change.items [ static_cast < int32_t > ( usd_items::ADDED ) ] )
		if ( usd_item_at ( items, one ) < 0 )
			items.push ( one );

	for ( int32_t i = front.count ( ) - 1; i >= 0; i-- ) {

		if ( usd_item_at ( items, front [ i ] ) >= 0 )
			items.remove ( usd_item_at ( items, front [ i ] ) );

		items.insert ( 0, front [ i ] );

	}

	for ( const usd_item& one : back ) {

		if ( usd_item_at ( items, one ) >= 0 )
			items.remove ( usd_item_at ( items, one ) );

		items.push ( one );

	}

}

stock::text models::usd_word ( const usd_layer& layer, const usd_spec& spec, const char* name ) {

	const usd_field* field = usd_field_of ( layer, spec, name );
	usd_value value;

	return field && usd_value_of ( layer, *field, value ) && value.words.count ( ) == 1 ? value.words [ 0 ] : stock::text ( );

}