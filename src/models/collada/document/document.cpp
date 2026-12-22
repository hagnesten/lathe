#include "models/collada/document/document.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool models::collada_parse ( const uint8_t* bytes, int64_t size, collada_file& out, stock::text& why ) {

	if ( !bytes || size <= 0 || size > GATHER_FILE_MOST ) {

		why = stock::text ( "the file is empty" );

		return false;

	}

	if ( !stock::xml_read ( reinterpret_cast < const char* > ( bytes ), static_cast < int32_t > ( size ), out.document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( out.document.line ).add ( ": " ).add ( out.document.problem ).take ( );

		return false;

	}

	if ( !collada_is ( out, 0, "COLLADA" ) ) {

		why = stock::text ( "the file is not a COLLADA file" );

		return false;

	}

	for ( int32_t i = 0; i < out.document.nodes.count ( ) && out.ids.count ( ) < COLLADA_IDS_MOST; i++ ) {

		const char* id = out.document.nodes [ i ].kind == stock::xml_kind::ELEMENT ? stock::xml_attribute_of ( out.document, i, "id" ) : nullptr;

		if ( id && id [ 0 ] )
			out.ids.push ( collada_id { stock::hash_bytes ( id, stock::length ( id ) ), i } );

	}

	stock::sort_stable ( out.ids, [ ] ( const collada_id& a, const collada_id& b ) {

		return a.hash < b.hash;

	} );

	int32_t about = collada_child ( out, 0, "asset" );
	int32_t measure = collada_child ( out, about, "unit" );
	const char* meters = measure >= 0 ? stock::xml_attribute_of ( out.document, measure, "meter" ) : nullptr;
	stock::text up = collada_words ( out, collada_child ( out, about, "up_axis" ) );
	float unit = 1.0f;

	if ( meters )
		stock::scan_real ( meters, stock::length ( meters ), unit );

	out.unit = stock::is_finite ( unit ) && unit > 0.0f && unit < 1.0e9f ? unit : 1.0f;

	if ( up.find ( "Z_UP" ) >= 0 ) {

		out.turn.columns [ 1 ] = { 0.0f, 0.0f, -1.0f, 0.0f };
		out.turn.columns [ 2 ] = { 0.0f, 1.0f, 0.0f, 0.0f };

	} else if ( up.find ( "X_UP" ) >= 0 ) {

		out.turn.columns [ 0 ] = { 0.0f, 1.0f, 0.0f, 0.0f };
		out.turn.columns [ 1 ] = { -1.0f, 0.0f, 0.0f, 0.0f };

	}

	out.turn = out.turn * stock::scaling ( { out.unit, out.unit, out.unit } );

	if ( !stock::invert ( out.turn, out.turn_back ) )
		out.turn_back = stock::matrix4 ( );

	return true;

}

int32_t models::collada_library ( const collada_file& file, const char* name, int32_t after ) {

	return after == XML_NO_NODE ? collada_child ( file, 0, name ) : collada_next ( file, after );

}

int32_t models::collada_child ( const collada_file& file, int32_t node, const char* name ) {

	return node < 0 || file.document.nodes.empty ( ) ? XML_NO_NODE : stock::xml_child ( file.document, node, name );

}

int32_t models::collada_next ( const collada_file& file, int32_t node ) {

	return node < 0 ? XML_NO_NODE : stock::xml_next_named ( file.document, node );

}

bool models::collada_is ( const collada_file& file, int32_t node, const char* name ) {

	if ( node < 0 || node >= file.document.nodes.count ( ) || file.document.nodes [ node ].kind != stock::xml_kind::ELEMENT )
		return false;

	return stock::xml_same ( file.document, file.document.nodes [ node ].name_from, file.document.nodes [ node ].name_size, name );

}

stock::text models::collada_word ( const collada_file& file, int32_t node, const char* attribute ) {

	const char* found = node >= 0 ? stock::xml_attribute_of ( file.document, node, attribute ) : nullptr;

	return found ? stock::text ( found ) : stock::text ( );

}

stock::text models::collada_words ( const collada_file& file, int32_t node ) {

	stock::writer out;

	stock::xml_inner_text ( file.document, node, out );

	stock::text all = out.take ( );
	int32_t from = 0;
	int32_t end = all.size ( );

	while ( from < end && stock::xml_blank ( all [ from ] ) )
		from++;

	while ( end > from && stock::xml_blank ( all [ end - 1 ] ) )
		end--;

	return all.part ( from, end - from );

}

int32_t models::collada_whole ( const collada_file& file, int32_t node, const char* attribute, int32_t fallback ) {

	const char* found = node >= 0 ? stock::xml_attribute_of ( file.document, node, attribute ) : nullptr;
	int32_t value = 0;

	return found && stock::scan_number ( found, stock::length ( found ), value ).fine ? value : fallback;

}

float models::collada_real ( const collada_file& file, int32_t node, float fallback ) {

	stock::text words = collada_words ( file, node );
	float value = 0.0f;

	return stock::scan_real ( words.get ( ), words.size ( ), value ).fine && stock::is_finite ( value ) ? value : fallback;

}

int32_t models::collada_find ( const collada_file& file, const stock::text& named ) {

	int32_t skip = named.size ( ) > 0 && named [ 0 ] == '#' ? 1 : 0;
	uint64_t hash = stock::hash_bytes ( named.get ( ) + skip, named.size ( ) - skip );
	int32_t low = 0;
	int32_t high = file.ids.count ( );

	while ( low < high ) {

		int32_t half = ( low + high ) / 2;

		if ( file.ids [ half ].hash < hash )
			low = half + 1;
		else
			high = half;

	}

	for ( ; named.size ( ) > skip && low < file.ids.count ( ) && file.ids [ low ].hash == hash; low++ )
		if ( stock::equal ( stock::xml_attribute_of ( file.document, file.ids [ low ].node, "id" ), named.get ( ) + skip ) )
			return file.ids [ low ].node;

	return XML_NO_NODE;

}

int32_t models::collada_named ( const collada_file& file, int32_t node, const char* attribute ) {

	return collada_find ( file, collada_word ( file, node, attribute ) );

}

void models::collada_reals ( const collada_file& file, int32_t node, stock::list < float >& out ) {

	stock::writer all;

	out.clear ( );
	stock::xml_inner_text ( file.document, node, all );

	const char* letters = all.get ( );
	int32_t size = all.size ( );

	for ( int32_t at = 0; at < size && out.count ( ) < COLLADA_NUMBERS_MOST; ) {

		if ( stock::xml_blank ( letters [ at ] ) ) {

			at++;

			continue;

		}

		int32_t end = at;
		float value = 0.0f;

		while ( end < size && !stock::xml_blank ( letters [ end ] ) )
			end++;

		stock::scan_real ( letters + at, end - at, value );
		out.push ( stock::is_finite ( value ) ? value : 0.0f );
		at = end;

	}

}

void models::collada_wholes ( const collada_file& file, int32_t node, stock::list < int32_t >& out ) {

	stock::writer all;

	out.clear ( );
	stock::xml_inner_text ( file.document, node, all );

	const char* letters = all.get ( );
	int32_t size = all.size ( );

	for ( int32_t at = 0; at < size && out.count ( ) < COLLADA_NUMBERS_MOST; ) {

		if ( stock::xml_blank ( letters [ at ] ) ) {

			at++;

			continue;

		}

		int32_t value = -1;
		stock::scanned read = stock::scan_number ( letters + at, size - at, value );

		out.push ( read.fine ? value : -1 );
		at += stock::max ( read.used, 1 );

	}

}

void models::collada_names ( const collada_file& file, int32_t node, stock::list < stock::text >& out ) {

	stock::text all = collada_words ( file, node );

	out.clear ( );

	for ( int32_t at = 0; at < all.size ( ); ) {

		int32_t end = at;

		while ( end < all.size ( ) && !stock::xml_blank ( all [ end ] ) )
			end++;

		if ( end > at )
			out.push ( all.part ( at, end - at ) );

		at = end + 1;

	}

}

bool models::collada_numbers ( const collada_file& file, int32_t source, collada_source& out ) {

	int32_t reader = collada_child ( file, collada_child ( file, source, "technique_common" ), "accessor" );
	int32_t array = collada_named ( file, reader, "source" );
	stock::list < float > all;

	out = collada_source ( );
	out.node = source;

	if ( !collada_is ( file, array, "float_array" ) )
		array = collada_child ( file, source, "float_array" );

	if ( array < 0 || reader < 0 )
		return false;

	collada_reals ( file, array, all );

	int64_t stride = stock::max ( collada_whole ( file, reader, "stride", 1 ), 1 );
	int64_t offset = stock::max ( collada_whole ( file, reader, "offset", 0 ), 0 );
	int64_t count = collada_whole ( file, reader, "count", 0 );
	stock::list < int32_t > kept;
	int32_t place = 0;

	for ( int32_t at = collada_child ( file, reader, "param" ); at >= 0; at = collada_next ( file, at ), place++ ) {

		bool matrix = collada_word ( file, at, "type" ) == "float4x4";

		if ( matrix || !collada_word ( file, at, "name" ).empty ( ) || !collada_child_named ( file, reader ) )
			for ( int32_t k = 0; k < ( matrix ? 16 : 1 ); k++ )
				kept.push ( place + k );

	}

	if ( place == 0 )
		for ( int32_t k = 0; k < stride && k < 16; k++ )
			kept.push ( k );

	count = stock::min ( count, ( all.count ( ) - offset + stride - 1 ) / stride );
	out.width = kept.count ( );

	if ( count <= 0 || count * out.width > COLLADA_NUMBERS_MOST )
		return false;

	for ( int64_t i = 0; i < count; i++ )
		for ( int32_t k : kept )
			out.numbers.push ( k < stride && offset + i * stride + k < all.count ( ) ? all [ static_cast < int32_t > ( offset + i * stride + k ) ] : 0.0f );

	return true;

}

bool models::collada_child_named ( const collada_file& file, int32_t reader ) {

	for ( int32_t at = collada_child ( file, reader, "param" ); at >= 0; at = collada_next ( file, at ) )
		if ( !collada_word ( file, at, "name" ).empty ( ) )
			return true;

	return false;

}

bool models::collada_source_names ( const collada_file& file, int32_t source, stock::list < stock::text >& out ) {

	int32_t array = collada_child ( file, source, "Name_array" );

	collada_names ( file, array >= 0 ? array : collada_child ( file, source, "IDREF_array" ), out );

	return !out.empty ( );

}

int32_t models::collada_input ( const collada_file& file, int32_t holder, const char* meaning ) {

	for ( int32_t at = collada_child ( file, holder, "input" ); at >= 0; at = collada_next ( file, at ) )
		if ( collada_word ( file, at, "semantic" ) == meaning )
			return collada_named ( file, at, "source" );

	return XML_NO_NODE;

}

stock::matrix4 models::collada_matrix ( const float* rows ) {

	stock::matrix4 made;

	for ( int32_t c = 0; c < 4; c++ )
		made.columns [ c ] = { rows [ c ], rows [ 4 + c ], rows [ 8 + c ], rows [ 12 + c ] };

	return made;

}

stock::matrix4 models::collada_to_lathe ( const collada_file& file, const stock::matrix4& local ) {

	return file.turn * local * file.turn_back;

}