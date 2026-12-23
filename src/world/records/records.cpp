#include "world/records/records.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "world/keyed/keyed.h"
#include "stock/codecs/hex/hex.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void world::record_write ( const world& in, const type_record& record, const uint8_t* cell, stock::json_writer& out ) {

	stock::json_begin_object ( out );

	for ( const field_record& field : record.fields ) {

		stock::json_key ( out, field.name.get ( ), field.name.size ( ) );
		record_write_field ( in, field, cell + field.offset, out );

	}

	stock::json_end ( out );

}

void world::record_write_field ( const world& in, const field_record& field, const uint8_t* at, stock::json_writer& out ) {

	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( in.types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : field_size ( field.kind );

	if ( field.count == 1 ) {

		record_write_one ( in, field, at, out );

		return;

	}

	stock::json_begin_list ( out );

	for ( int32_t i = 0; i < field.count; i++ )
		record_write_one ( in, field, at + i * step, out );

	stock::json_end ( out );

}

void world::record_write_one ( const world& in, const field_record& field, const uint8_t* one, stock::json_writer& out ) {

	switch ( field.kind ) {

		case field_kind::BOOLEAN: stock::json_write_truth ( out, one [ 0 ] != 0 ); break;

		case field_kind::FLOAT32: {

			float value = 0.0f;

			stock::bytes_copy ( &value, one, 4 );
			record_write_real ( value, true, out );

			break;

		}

		case field_kind::FLOAT64: {

			double value = 0.0;

			stock::bytes_copy ( &value, one, 8 );
			record_write_real ( value, false, out );

			break;

		}

		case field_kind::ENTITY: {

			entity link;

			stock::bytes_copy ( &link, one, 8 );

			if ( entities_alive ( in.entities, link ) )
				record_write_whole ( scene_key ( in, link ), true, out );
			else
				stock::json_write_nothing ( out );

			break;

		}

		case field_kind::TEXT: {

			store_handle handle;

			stock::bytes_copy ( &handle, one, 8 );
			stock::json_write_text ( out, store_text ( in.data, handle ) );

			break;

		}

		case field_kind::BUFFER: {

			store_handle handle;

			stock::bytes_copy ( &handle, one, 8 );

			if ( field_lists ( field ) ) {

				field_record items = field_items ( in.types, field, store_size ( in.data, handle ) );
				int32_t size = field_item_size ( in.types, field );
				const uint8_t* bytes = store_bytes ( in.data, handle );

				stock::json_begin_list ( out );

				for ( int32_t i = 0; i < items.count; i++ )
					if ( !field.keyed || keyed_names ( in, field, bytes + i * size ) )
						record_write_one ( in, items, bytes + i * size, out );

				stock::json_end ( out );

				break;

			}

			stock::text hex = stock::hex_write ( store_bytes ( in.data, handle ), store_size ( in.data, handle ) );

			stock::json_write_text ( out, hex.get ( ), hex.size ( ) );

			break;

		}

		case field_kind::RECORD: {

			const type_record* nested = types_at ( in.types, field.record );

			if ( nested )
				record_write ( in, *nested, one, out );
			else
				stock::json_write_nothing ( out );

			break;

		}

		default: {

			int32_t size = field_size ( field.kind );
			bool natural = field.kind == field_kind::UINT8 || field.kind == field_kind::UINT16 || field.kind == field_kind::UINT32 || field.kind == field_kind::UINT64 || field.kind == field_kind::ASSET;
			uint64_t value = 0;

			stock::bytes_copy ( &value, one, size );

			if ( !natural && size < 8 && ( value >> ( size * 8 - 1 ) & 1u ) != 0 )
				value |= ~0ull << ( size * 8 );

			if ( value < static_cast < uint64_t > ( field.names.count ( ) ) )
				stock::json_write_text ( out, field.names [ static_cast < int32_t > ( value ) ].get ( ) );
			else
				record_write_whole ( value, natural, out );

		}

	}

}

void world::record_write_whole ( uint64_t value, bool natural, stock::json_writer& out ) {

	int64_t number = static_cast < int64_t > ( value );
	bool exact = natural ? value <= static_cast < uint64_t > ( RECORDS_EXACT_MOST ) : number >= -RECORDS_EXACT_MOST && number <= RECORDS_EXACT_MOST;

	if ( exact ) {

		stock::json_write_integer ( out, number );

		return;

	}

	stock::writer digits;

	if ( natural )
		digits.natural ( value );
	else
		digits.number ( number );

	stock::json_write_text ( out, digits.get ( ), digits.size ( ) );

}

void world::record_write_real ( double value, bool single, stock::json_writer& out ) {

	if ( stock::is_nan ( value ) || stock::is_infinite ( value ) ) {

		stock::json_write_text ( out, stock::is_nan ( value ) ? "nan" : value < 0.0 ? "-inf" : "inf" );

		return;

	}

	stock::json_separate ( out );

	if ( single )
		out.out.real ( static_cast < float > ( value ) );
	else
		out.out.real ( value );

}

bool world::record_read ( world& into, const type_record& record, uint8_t* cell, const stock::json_document& document, int32_t node, stock::text& why, bool extras ) {

	record_reader reader;

	reader.into = &into;
	reader.document = &document;
	reader.extras = extras;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		reader.placing = pass == 1;

		if ( record_read_values ( reader, record, cell, node ) )
			continue;

		record_within ( reader, record.name.get ( ), -1 );
		why = stock::text ( reader.problem.get ( ) + 1 );

		return false;

	}

	return true;

}

bool world::record_read_values ( record_reader& reader, const type_record& record, uint8_t* cell, int32_t node ) {

	const stock::json_document& document = *reader.document;
	const stock::json_node* holder = stock::json_at ( document, node );

	if ( !holder || holder->kind != stock::json_kind::OBJECT )
		return record_fail ( reader, "an object is expected" );

	for ( int32_t child = holder->first; child != JSON_NO_NODE; child = document.nodes [ child ].next ) {

		stock::text name ( stock::json_key_of ( document, child ), document.nodes [ child ].key_size );
		const field_record* found = nullptr;

		for ( const field_record& field : record.fields )
			if ( field.name == name || ( !found && !field.was.empty ( ) && field.was == name ) )
				found = &field;

		if ( !found && reader.extras )
			continue;

		if ( !found )
			record_fail ( reader, "there is no such field" );

		if ( !found || !record_read_field ( reader, *found, cell + found->offset, child ) )
			return record_within ( reader, name.get ( ), -1 );

	}

	return true;

}

bool world::record_read_field ( record_reader& reader, const field_record& field, uint8_t* at, int32_t node ) {

	const stock::json_document& document = *reader.document;
	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( reader.into->types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : field_size ( field.kind );

	if ( field_lists ( field ) )
		return record_read_items ( reader, field, at, node );

	if ( field.count == 1 )
		return record_read_one ( reader, field, at, node );

	const stock::json_node* holder = stock::json_at ( document, node );

	if ( !holder || holder->kind != stock::json_kind::LIST || holder->count != field.count ) {

		stock::writer what;

		what.add ( "a list of " ).number ( field.count ).add ( " values is expected" );

		return record_fail ( reader, what.get ( ) );

	}

	int32_t child = holder->first;

	for ( int32_t i = 0; i < field.count; i++ ) {

		if ( !record_read_one ( reader, field, at + i * step, child ) )
			return record_within ( reader, nullptr, i );

		child = document.nodes [ child ].next;

	}

	return true;

}

bool world::record_read_items ( record_reader& reader, const field_record& field, uint8_t* at, int32_t node ) {

	const stock::json_document& document = *reader.document;
	const stock::json_node* holder = stock::json_at ( document, node );
	int32_t size = field_item_size ( reader.into->types, field );

	if ( !holder || holder->kind != stock::json_kind::LIST )
		return record_fail ( reader, "a list is expected" );

	if ( size <= 0 )
		return record_fail ( reader, "its type is not known" );

	field_record items = field_items ( reader.into->types, field, 0 );
	stock::list < uint8_t > bytes;
	int32_t child = holder->first;

	if ( holder->count > LATHE_INT32_MOST / size )
		return record_fail ( reader, "there is no room to keep it" );

	bytes.resize ( holder->count * size );
	items.count = 1;

	for ( int32_t i = 0; i < holder->count; i++ ) {

		if ( !record_read_one ( reader, items, bytes.data ( ) + i * size, child ) )
			return record_within ( reader, nullptr, i );

		child = document.nodes [ child ].next;

	}

	if ( !keyed_sort ( reader.into->types, field, bytes.data ( ), bytes.count ( ) ) )
		return record_fail ( reader, "it has a key twice" );

	if ( !reader.placing )
		return true;

	store_handle handle;

	stock::bytes_copy ( &handle, at, 8 );

	bool stored = store_put ( reader.into->data, handle, bytes.data ( ), bytes.count ( ) );

	stock::bytes_copy ( at, &handle, 8 );

	return stored || record_fail ( reader, "there is no room to keep it" );

}

bool world::record_read_one ( record_reader& reader, const field_record& field, uint8_t* one, int32_t node ) {

	const stock::json_document& document = *reader.document;
	store& data = reader.into->data;
	stock::json_kind kind = stock::json_kind_of ( document, node );

	switch ( field.kind ) {

		case field_kind::BOOLEAN:

			if ( kind != stock::json_kind::TRUTH )
				return record_fail ( reader, "true or false is expected" );

			if ( reader.placing )
				one [ 0 ] = stock::json_truth_of ( document, node, false ) ? 1 : 0;

			return true;

		case field_kind::FLOAT32:
		case field_kind::FLOAT64: {

			double value = 0.0;

			if ( !record_read_real ( reader, field.kind == field_kind::FLOAT32, node, value ) )
				return false;

			float narrow = static_cast < float > ( value );

			if ( reader.placing && field.kind == field_kind::FLOAT32 )
				stock::bytes_copy ( one, &narrow, 4 );
			else if ( reader.placing )
				stock::bytes_copy ( one, &value, 8 );

			return true;

		}

		case field_kind::ENTITY: {

			entity link;

			if ( !record_read_link ( reader, node, link ) )
				return false;

			if ( reader.placing )
				stock::bytes_copy ( one, &link, 8 );

			return true;

		}

		case field_kind::TEXT:
		case field_kind::BUFFER: {

			const char* letters = stock::json_text_of ( document, node );
			int32_t size = letters ? document.nodes [ node ].text_size : 0;
			stock::list < uint8_t > bytes;
			store_handle handle;

			if ( !letters )
				return record_fail ( reader, "text is expected" );

			if ( field.kind == field_kind::TEXT && stock::length ( letters ) != size )
				return record_fail ( reader, "text cannot hold a zero character" );

			if ( field.kind == field_kind::BUFFER && !stock::hex_read ( letters, size, bytes ) )
				return record_fail ( reader, "a buffer is written in hex" );

			if ( !reader.placing )
				return true;

			stock::bytes_copy ( &handle, one, 8 );

			bool stored = field.kind == field_kind::TEXT ? store_text_set ( data, handle, letters ) : store_put ( data, handle, bytes.data ( ), bytes.count ( ) );

			stock::bytes_copy ( one, &handle, 8 );

			return stored || record_fail ( reader, "there is no room to keep it" );

		}

		case field_kind::RECORD: {

			const type_record* nested = types_at ( reader.into->types, field.record );

			return nested ? record_read_values ( reader, *nested, one, node ) : record_fail ( reader, "its type is not known" );

		}

		default: {

			uint64_t value = 0;

			if ( !record_read_whole ( reader, field, node, value ) )
				return false;

			if ( reader.placing )
				stock::bytes_copy ( one, &value, field_size ( field.kind ) );

			return true;

		}

	}

}

bool world::record_read_whole ( record_reader& reader, const field_record& field, int32_t node, uint64_t& out ) {

	const stock::json_document& document = *reader.document;
	const stock::json_node* at = stock::json_at ( document, node );
	const char* letters = stock::json_text_of ( document, node );
	int32_t bits = field_size ( field.kind ) * 8;
	bool natural = field.kind == field_kind::UINT8 || field.kind == field_kind::UINT16 || field.kind == field_kind::UINT32 || field.kind == field_kind::UINT64 || field.kind == field_kind::ASSET;
	bool below = false;

	if ( letters ) {

		for ( int32_t i = 0; i < field.names.count ( ); i++ ) {

			if ( field.names [ i ] != letters )
				continue;

			out = static_cast < uint64_t > ( i );

			return true;

		}

		int32_t size = at->text_size;
		int64_t number = 0;
		stock::scanned read = natural ? stock::scan_natural ( letters, size, out ) : stock::scan_number ( letters, size, number );

		if ( !read.fine || read.range || read.used != size || size == 0 )
			return record_fail ( reader, field.names.empty ( ) ? "a whole number is expected" : "it is not one of the field's names" );

		if ( !natural )
			out = static_cast < uint64_t > ( number );

		below = !natural && number < 0;

	} else {

		if ( !at || at->kind != stock::json_kind::NUMBER || !at->whole )
			return record_fail ( reader, "a whole number is expected" );

		out = static_cast < uint64_t > ( at->integer );
		below = at->integer < 0;

	}

	uint64_t most = natural ? ~0ull >> ( 64 - bits ) : ~0ull >> ( 65 - bits );
	uint64_t reach = below ? ~out : out;

	return ( below && natural ) || reach > most ? record_fail ( reader, "the number does not fit the field" ) : true;

}

bool world::record_read_real ( record_reader& reader, bool single, int32_t node, double& out ) {

	const stock::json_document& document = *reader.document;
	const char* letters = stock::json_text_of ( document, node );

	if ( letters && ( stock::equal ( letters, "nan" ) || stock::equal ( letters, "inf" ) || stock::equal ( letters, "-inf" ) ) )
		return stock::scan_real ( letters, stock::length ( letters ), out ).fine;

	if ( stock::json_kind_of ( document, node ) != stock::json_kind::NUMBER )
		return record_fail ( reader, "a number is expected" );

	out = stock::json_number_of ( document, node, 0.0 );

	return !single || !stock::is_infinite ( static_cast < float > ( out ) ) ? true : record_fail ( reader, "the number does not fit the field" );

}

bool world::record_read_link ( record_reader& reader, int32_t node, entity& out ) {

	const stock::json_document& document = *reader.document;
	field_record key;
	uint64_t wanted = 0;

	out = entity ( );

	if ( stock::json_kind_of ( document, node ) == stock::json_kind::NOTHING )
		return true;

	key.kind = field_kind::UINT64;

	if ( !record_read_whole ( reader, key, node, wanted ) )
		return false;

	record_index ( reader );

	const entity* found = reader.keys.find ( wanted );

	if ( !found )
		return record_fail ( reader, "no entity has that id" );

	out = *found;

	return true;

}

void world::record_index ( record_reader& reader ) {

	const world& in = *reader.into;
	stock::table < uint64_t, entity > saved;

	if ( reader.indexed )
		return;

	reader.indexed = true;
	scene_index ( in, saved );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && ( world_has ( in, one, in.types.scene_entry ) || !saved.has ( scene_key ( in, one ) ) ) )
			reader.keys.set ( scene_key ( in, one ), one );

	}

}

bool world::record_fail ( record_reader& reader, const char* what ) {

	stock::writer made;

	made.add ( ": " ).add ( what );
	reader.problem = made.take ( );

	return false;

}

bool world::record_within ( record_reader& reader, const char* name, int32_t index ) {

	stock::writer made;

	if ( name )
		made.letter ( '.' ).add ( name );
	else
		made.letter ( '[' ).number ( index ).letter ( ']' );

	made.add ( reader.problem );
	reader.problem = made.take ( );

	return false;

}