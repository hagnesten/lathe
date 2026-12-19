#include "models/fbx/document/document.h"
#include "stock/memory/bytes/bytes.h"

void models::fbx_document_start ( fbx_document& out ) {

	out.elements.clear ( );
	out.values.clear ( );
	out.letters.clear ( );
	out.wholes.clear ( );
	out.reals.clear ( );
	out.version = 0;
	out.binary = false;
	out.elements.push ( fbx_element ( ) );

}

bool models::fbx_letters_add ( fbx_document& into, const void* from, int64_t size, int32_t& at ) {

	if ( size < 0 || static_cast < int64_t > ( into.letters.count ( ) ) + size > FBX_FILE_MOST * 2 - 1 )
		return false;

	at = into.letters.count ( );
	into.letters.add ( static_cast < const uint8_t* > ( from ), static_cast < int32_t > ( size ) );

	return true;

}

bool models::fbx_element_add ( fbx_document& into, int32_t parent, const char* name, int32_t size, int32_t& made ) {

	if ( into.elements.count ( ) >= FBX_ELEMENTS_MOST || parent < 0 || parent >= into.elements.count ( ) )
		return false;

	fbx_element one;

	if ( !fbx_letters_add ( into, name, size, one.name_from ) )
		return false;

	one.name_size = size;
	one.first_value = into.values.count ( );
	made = into.elements.count ( );
	into.elements.push ( one );

	fbx_element& above = into.elements [ parent ];

	if ( above.last_child < 0 )
		above.first_child = made;
	else
		into.elements [ above.last_child ].next = made;

	above.last_child = made;

	return true;

}

void models::fbx_value_add ( fbx_document& into, int32_t element, const fbx_value& value ) {

	into.values.push ( value );
	into.elements [ element ].value_count++;

}

bool models::fbx_is ( const fbx_document& from, int32_t element, const char* name ) {

	if ( element < 0 || element >= from.elements.count ( ) )
		return false;

	const fbx_element& one = from.elements [ element ];
	int32_t length = stock::length ( name );

	return one.name_size == length && stock::bytes_equal ( from.letters.data ( ) + one.name_from, name, length );

}

int32_t models::fbx_child ( const fbx_document& from, int32_t element, const char* name ) {

	if ( element < 0 || element >= from.elements.count ( ) )
		return -1;

	for ( int32_t at = from.elements [ element ].first_child; at >= 0; at = from.elements [ at ].next )
		if ( fbx_is ( from, at, name ) )
			return at;

	return -1;

}

int32_t models::fbx_sibling ( const fbx_document& from, int32_t element, const char* name ) {

	if ( element < 0 || element >= from.elements.count ( ) )
		return -1;

	for ( int32_t at = from.elements [ element ].next; at >= 0; at = from.elements [ at ].next )
		if ( fbx_is ( from, at, name ) )
			return at;

	return -1;

}

const models::fbx_value* models::fbx_value_of ( const fbx_document& from, int32_t element, int32_t index ) {

	if ( element < 0 || element >= from.elements.count ( ) || index < 0 || index >= from.elements [ element ].value_count )
		return nullptr;

	return &from.values [ from.elements [ element ].first_value + index ];

}

int64_t models::fbx_whole_of ( const fbx_document& from, int32_t element, int32_t index, int64_t fallback ) {

	const fbx_value* one = fbx_value_of ( from, element, index );

	if ( !one )
		return fallback;

	if ( one->kind == fbx_kind::WHOLE )
		return one->whole;

	if ( one->kind == fbx_kind::REAL )
		return static_cast < int64_t > ( one->real );

	return fallback;

}

double models::fbx_real_of ( const fbx_document& from, int32_t element, int32_t index, double fallback ) {

	const fbx_value* one = fbx_value_of ( from, element, index );

	if ( !one )
		return fallback;

	if ( one->kind == fbx_kind::REAL )
		return one->real;

	if ( one->kind == fbx_kind::WHOLE )
		return static_cast < double > ( one->whole );

	return fallback;

}

stock::text models::fbx_text_of ( const fbx_document& from, int32_t element, int32_t index ) {

	const fbx_value* one = fbx_value_of ( from, element, index );

	if ( !one || ( one->kind != fbx_kind::TEXT && one->kind != fbx_kind::BYTES ) )
		return stock::text ( );

	return stock::text ( reinterpret_cast < const char* > ( from.letters.data ( ) + one->from ), one->count );

}

bool models::fbx_value_is ( const fbx_document& from, const fbx_value* value, const char* wanted ) {

	if ( !value || value->kind != fbx_kind::TEXT )
		return false;

	int32_t length = stock::length ( wanted );

	return value->count == length && stock::bytes_equal ( from.letters.data ( ) + value->from, wanted, length );

}

bool models::fbx_value_folded ( const fbx_document& from, const fbx_value* value, const char* wanted ) {

	if ( !value || value->kind != fbx_kind::TEXT || value->count != stock::length ( wanted ) )
		return false;

	for ( int32_t i = 0; i < value->count; i++ )
		if ( stock::lower ( static_cast < char > ( from.letters [ value->from + i ] ) ) != stock::lower ( wanted [ i ] ) )
			return false;

	return true;

}

const models::fbx_value* models::fbx_array_of ( const fbx_document& from, int32_t element, const char* name ) {

	const fbx_value* one = fbx_value_of ( from, fbx_child ( from, element, name ), 0 );

	return one && ( one->kind == fbx_kind::WHOLES || one->kind == fbx_kind::REALS ) ? one : nullptr;

}

int32_t models::fbx_array_count ( const fbx_value* array ) {

	return array && ( array->kind == fbx_kind::WHOLES || array->kind == fbx_kind::REALS ) ? array->count : 0;

}

double models::fbx_real_at ( const fbx_document& from, const fbx_value* array, int32_t at ) {

	if ( !array || at < 0 || at >= array->count )
		return 0.0;

	if ( array->kind == fbx_kind::REALS )
		return from.reals [ array->from + at ];

	if ( array->kind == fbx_kind::WHOLES )
		return static_cast < double > ( from.wholes [ array->from + at ] );

	return 0.0;

}

int64_t models::fbx_whole_at ( const fbx_document& from, const fbx_value* array, int32_t at ) {

	if ( !array || at < 0 || at >= array->count )
		return 0;

	if ( array->kind == fbx_kind::WHOLES )
		return from.wholes [ array->from + at ];

	if ( array->kind == fbx_kind::REALS ) {

		double value = from.reals [ array->from + at ];

		return value != value || value > 9.0e18 || value < -9.0e18 ? 0 : static_cast < int64_t > ( value );

	}

	return 0;

}

int32_t models::fbx_property_in ( const fbx_document& from, int32_t properties, const char* name ) {

	if ( properties < 0 )
		return -1;

	for ( int32_t at = fbx_child ( from, properties, "P" ); at >= 0; at = fbx_sibling ( from, at, "P" ) )
		if ( fbx_value_is ( from, fbx_value_of ( from, at, 0 ), name ) )
			return at;

	return -1;

}

stock::text models::fbx_object_named ( const fbx_document& from, int32_t element ) {

	stock::text whole = fbx_text_of ( from, element, 1 );

	for ( int32_t i = 0; i + 1 < whole.size ( ); i++ ) {

		if ( from.binary && whole [ i ] == 0 && whole [ i + 1 ] == 1 )
			return whole.part ( 0, i );

		if ( !from.binary && whole [ i ] == ':' && whole [ i + 1 ] == ':' )
			return whole.part ( i + 2, whole.size ( ) - i - 2 );

	}

	return whole;

}

int32_t models::fbx_version_of ( const fbx_document& from ) {

	int32_t header = fbx_child ( from, 0, "FBXHeaderExtension" );
	int64_t version = fbx_whole_of ( from, fbx_child ( from, header, "FBXVersion" ), 0, 0 );

	return version > 0 && version < 1000000 ? static_cast < int32_t > ( version ) : 0;

}