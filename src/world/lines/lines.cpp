#include "world/lines/lines.h"
#include "world/tags/tags.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/assets/assets.h"
#include "world/binary/binary.h"
#include "world/keyed/keyed.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/codecs/hex/hex.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"

bool world::scene_saved ( const world& in, int32_t type ) {

	const type_record* record = types_at ( in.types, type );

	return record && ( record->role == type_role::COMPONENT || record->role == type_role::TAG ) && record->clock == type_clock::TICK && type != in.types.children && type != in.types.scene_entry && type != in.types.scene_made && type != in.types.resting && type != in.types.net_part;

}

void world::scene_write ( const world& in, stock::lines_writer& out ) {

	scene_write_where ( in, true, SCENE_NONE, out );

}

void world::scene_write_scene ( const world& in, uint32_t scene, stock::lines_writer& out ) {

	scene_write_where ( in, false, scene, out );

}

uint64_t world::scene_key ( const world& in, entity one ) {

	own_scene_entry entry;

	return cells_read ( in, one, in.types.scene_entry, entry ) ? entry.id : one.index;

}

uint32_t world::scene_of ( const world& in, entity one ) {

	own_scene_entry entry;

	return cells_read ( in, one, in.types.scene_entry, entry ) ? entry.scene : SCENE_NONE;

}

bool world::scene_within ( const world& in, entity one, uint32_t scene ) {

	uint32_t home = scene_of ( in, one );

	return scene == SCENE_EVERY ? home != SCENE_NONE : home == scene;

}

bool world::scene_rehome ( world& in, entity one, uint32_t scene ) {

	own_scene_entry entry;

	if ( !cells_read ( in, one, in.types.scene_entry, entry ) )
		return false;

	entry.scene = scene;

	return cells_put ( in, one, in.types.scene_entry, entry );

}

int32_t world::scene_order ( const world& in, entity one ) {

	own_scene_entry entry;

	return cells_read ( in, one, in.types.scene_entry, entry ) ? entry.order : 0;

}

bool world::scene_set_order ( world& in, entity one, int32_t order ) {

	own_scene_entry entry;

	if ( !cells_read ( in, one, in.types.scene_entry, entry ) )
		return false;

	entry.order = order;

	return cells_put ( in, one, in.types.scene_entry, entry );

}

bool world::scene_before ( const world& in, entity a, entity b ) {

	int32_t first = scene_order ( in, a );
	int32_t second = scene_order ( in, b );

	return first != second ? first < second : scene_key ( in, a ) < scene_key ( in, b );

}

void world::scene_tops ( const world& in, uint32_t scene, stock::list < entity >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && scene_of ( in, one ) == scene && !hierarchy_parent ( in, one ).valid ( ) )
			out.push ( one );

	}

	stock::sort_stable ( out, [ & ] ( entity a, entity b ) {

		return scene_before ( in, a, b );

	} );

}

void world::scene_write_head ( const world& in, entity one, stock::lines_writer& out ) {

	int32_t order = scene_order ( in, one );

	stock::lines_reference ( out, scene_key ( in, one ) );
	stock::lines_word ( out, "entity" );

	if ( order > 0 && !hierarchy_parent ( in, one ).valid ( ) )
		stock::lines_integer ( out, order );

	stock::lines_end ( out );

}

void world::scene_index ( const world& in, stock::table < uint64_t, entity >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world_has ( in, one, in.types.scene_entry ) )
			out.set ( scene_key ( in, one ), one );

	}

}

void world::scene_write_where ( const world& in, bool every, uint32_t scene, stock::lines_writer& out ) {

	stock::list < int32_t > saved;
	stock::list < scene_place > placed;

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( scene_saved ( in, type ) )
			saved.push ( type );

	stock::sort_stable ( saved, [ & ] ( int32_t a, int32_t b ) {

		return in.types.types [ a ].name < in.types.types [ b ].name;

	} );

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "scene" );
	stock::lines_integer ( out, SCENE_VERSION );
	stock::lines_end ( out );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && ( every || scene_of ( in, one ) == scene ) )
			placed.push ( scene_place { scene_key ( in, one ), one } );

	}

	stock::sort_stable ( placed, [ ] ( const scene_place& a, const scene_place& b ) {

		return a.key < b.key;

	} );

	if ( !every )
		scene_write_assets ( in, placed, out );

	scene_write_shapes ( in, placed, out );

	for ( const scene_place& place : placed ) {

		scene_write_head ( in, place.one, out );

		for ( int32_t type : saved )
			scene_write_component ( in, place.one, type, out );

		leftovers_write ( in, place.one, nullptr, out );

	}

}

void world::scene_write_values ( const world& in, const type_record& record, const uint8_t* cell, stock::lines_writer& out ) {

	for ( const field_record& field : record.fields )
		scene_write_field ( in, field, cell + field.offset, out );

}

void world::scene_write_field ( const world& in, const field_record& field, const uint8_t* at, stock::lines_writer& out ) {

	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( in.types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : field_size ( field.kind );

	for ( int32_t i = 0; i < field.count; i++ ) {

		if ( nested )
			scene_write_values ( in, *nested, at + i * step, out );
		else
			scene_write_value ( in, field.kind, at + i * step, out );

	}

}

void world::scene_write_held ( const world& in, const field_record& field, const uint8_t* at, stock::lines_writer& out ) {

	if ( !field_lists ( field ) ) {

		scene_write_field ( in, field, at, out );

		return;

	}

	store_handle handle;
	field_record item;

	stock::bytes_copy ( &handle, at, 8 );
	item.kind = field.item;
	item.record = field.item_record;

	int32_t size = field_item_size ( in.types, field );
	int32_t count = size > 0 ? store_size ( in.data, handle ) / size : 0;

	for ( int32_t i = 0; i < count; i++ )
		scene_write_field ( in, item, store_bytes ( in.data, handle ) + i * size, out );

}

void world::scene_write_value ( const world& in, field_kind kind, const uint8_t* one, stock::lines_writer& out ) {

	switch ( kind ) {

		case field_kind::BOOLEAN: stock::lines_word ( out, one [ 0 ] ? "true" : "false" ); break;
		case field_kind::ENTITY: scene_write_link ( in, one, out ); break;

		case field_kind::FLOAT32: {

			float value = 0.0f;

			stock::bytes_copy ( &value, one, 4 );
			stock::lines_number ( out, value );

			break;

		}

		case field_kind::FLOAT64: {

			double value = 0.0;

			stock::bytes_copy ( &value, one, 8 );
			stock::lines_number ( out, value );

			break;

		}

		case field_kind::ASSET: {

			uint64_t key = 0;

			stock::bytes_copy ( &key, one, 8 );

			stock::text path = assets_write ( in, key );

			stock::lines_text ( out, path.get ( ), path.size ( ) );

			break;

		}

		case field_kind::TEXT:
		case field_kind::BUFFER: {

			store_handle handle;

			stock::bytes_copy ( &handle, one, 8 );

			if ( kind == field_kind::TEXT ) {

				stock::lines_text ( out, store_text ( in.data, handle ) );

			} else {

				stock::text hex = stock::hex_write ( store_bytes ( in.data, handle ), store_size ( in.data, handle ) );

				stock::lines_text ( out, hex.get ( ), hex.size ( ) );

			}

			break;

		}

		case field_kind::LABEL:
		case field_kind::RECORD: break;
		default: stock::lines_integer ( out, scene_whole ( kind, one ) ); break;

	}

}

void world::scene_write_link ( const world& in, const uint8_t* one, stock::lines_writer& out ) {

	entity link;

	stock::bytes_copy ( &link, one, 8 );

	if ( entities_alive ( in.entities, link ) )
		stock::lines_reference ( out, scene_key ( in, link ) );
	else
		stock::lines_word ( out, "none" );

}

int64_t world::scene_whole ( field_kind kind, const uint8_t* one ) {

	bool negatives = kind == field_kind::INT8 || kind == field_kind::INT16 || kind == field_kind::INT32 || kind == field_kind::ENUM;
	int32_t size = field_size ( kind );
	uint64_t value = 0;

	stock::bytes_copy ( &value, one, size );

	if ( negatives ) {

		uint64_t top = 1ull << ( size * 8 - 1 );

		value = ( value ^ top ) - top;

	}

	return static_cast < int64_t > ( value );

}

void world::scene_write_assets ( const world& in, const stock::list < scene_place >& placed, stock::lines_writer& out ) {

	stock::list < asset_place > places;
	stock::group < stock::text > used;

	assets_places ( in.types, places );

	for ( const scene_place& one : placed ) {

		for ( const asset_place& place : places ) {

			stock::text value = assets_value ( in, one.one, place );

			if ( in.asset_ids.has ( value ) )
				used.add ( value );

		}

	}

	stock::list < stock::text > sorted = used.members ( );

	stock::sort_stable ( sorted, [ ] ( const stock::text& a, const stock::text& b ) {

		return a < b;

	} );

	for ( const stock::text& value : sorted ) {

		const stock::text& id = *in.asset_ids.find ( value );

		stock::lines_word ( out, "asset" );
		stock::lines_text ( out, value.get ( ), value.size ( ) );
		stock::lines_text ( out, id.get ( ), id.size ( ) );
		stock::lines_end ( out );

	}

}

void world::scene_mark ( const world& in, int32_t type, bool nested, stock::list < uint8_t >& marked ) {

	uint8_t mark = nested ? SCENE_MARK_NESTED : SCENE_MARK_HELD;

	if ( type < in.types.builtin || ( marked [ type ] & mark ) != 0 )
		return;

	marked [ type ] |= mark;

	for ( const field_record& field : in.types.types [ type ].fields ) {

		const type_record* entry = field.keyed ? types_at ( in.types, field.item_record ) : nullptr;

		if ( entry && entry->fields.back ( ).kind == field_kind::RECORD )
			scene_mark ( in, entry->fields.back ( ).record, true, marked );

		if ( !field.keyed && ( field.kind == field_kind::RECORD || field.item == field_kind::RECORD ) )
			scene_mark ( in, field.kind == field_kind::RECORD ? field.record : field.item_record, true, marked );

	}

}

void world::scene_write_shapes ( const world& in, const stock::list < scene_place >& placed, stock::lines_writer& out ) {

	stock::list < uint8_t > marked;
	stock::list < int32_t > written;

	marked.fill ( in.types.types.count ( ), 0 );

	for ( int32_t type = in.types.builtin; type < in.types.types.count ( ); type++ )
		for ( int32_t i = 0; scene_saved ( in, type ) && !marked [ type ] && i < placed.count ( ); i++ )
			if ( world_has ( in, placed [ i ].one, type ) )
				scene_mark ( in, type, false, marked );

	for ( int32_t type = 0; type < marked.count ( ); type++ )
		if ( ( marked [ type ] & SCENE_MARK_NESTED ) != 0 || ( marked [ type ] != 0 && in.types.types [ type ].version > 1 ) )
			written.push ( type );

	stock::sort_stable ( written, [ & ] ( int32_t a, int32_t b ) {

		return in.types.types [ a ].name < in.types.types [ b ].name;

	} );

	for ( int32_t type : written )
		scene_write_shape ( in, in.types.types [ type ], ( marked [ type ] & SCENE_MARK_NESTED ) != 0, out );

	if ( !in.leftovers.sets.empty ( ) )
		leftovers_shapes ( in, out );

}

void world::scene_write_shape ( const world& in, const type_record& record, bool nested, stock::lines_writer& out ) {

	stock::lines_word ( out, "shape" );
	stock::lines_word ( out, record.name.get ( ) );
	stock::lines_integer ( out, record.version );

	for ( const field_record& field : record.fields ) {

		if ( !nested )
			break;

		stock::lines_word ( out, field.name.get ( ) );
		stock::lines_integer ( out, scene_values ( in, field ) );

	}

	stock::lines_end ( out );

}

int32_t world::scene_values ( const world& in, const field_record& field ) {

	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( in.types, field.record ) : nullptr;
	int32_t each = nested ? 0 : field.kind == field_kind::LABEL ? 0 : 1;

	for ( int32_t i = 0; nested && i < nested->fields.count ( ); i++ )
		each += scene_values ( in, nested->fields [ i ] );

	return each * field.count;

}

bool world::scene_read ( world& into, const char* letters, int32_t size, stock::text& why ) {

	return scene_read_with ( into, letters, size, SCENE_NONE, false, true, why );

}

bool world::scene_read_scene ( world& into, const char* letters, int32_t size, uint32_t scene, stock::text& why ) {

	return scene_read_with ( into, letters, size, scene, false, false, why );

}

bool world::scene_apply ( world& into, uint32_t scene, const char* letters, int32_t size, stock::text& why ) {

	stock::writer whole;

	whole.add ( "lathe scene 1\n" ).add ( letters, size );

	return scene_read_with ( into, whole.get ( ), whole.size ( ), scene, true, false, why );

}

bool world::scene_set_line ( world& into, uint32_t scene, const char* letters, int32_t size, stock::text& why ) {

	stock::writer whole;

	whole.add ( "lathe scene 1\n" ).add ( letters, size );

	return scene_read_with ( into, whole.get ( ), whole.size ( ), scene, true, true, why );

}

void world::scene_write_component ( const world& in, entity one, int32_t type, stock::lines_writer& out ) {

	const type_record* record = types_at ( in.types, type );

	if ( !record || !world_has ( in, one, type ) )
		return;

	uint64_t key = scene_key ( in, one );
	const uint8_t* cell = world_read ( in, one, type );

	if ( !cell || record->fields.empty ( ) ) {

		stock::lines_reference ( out, key );
		stock::lines_word ( out, record->name.get ( ) );
		stock::lines_end ( out );

		return;

	}

	for ( const field_record& field : record->fields ) {

		if ( field.keyed ) {

			scene_write_keys ( in, key, *record, field, cell + field.offset, out );

			continue;

		}

		stock::writer path;

		path.add ( record->name ).letter ( '.' ).add ( field.name );
		stock::lines_reference ( out, key );
		stock::lines_word ( out, path.get ( ) );
		scene_write_held ( in, field, cell + field.offset, out );
		stock::lines_end ( out );

	}

}

void world::scene_write_keys ( const world& in, uint64_t key, const type_record& record, const field_record& field, const uint8_t* at, stock::lines_writer& out ) {

	stock::text path = stock::writer ( ).add ( record.name ).letter ( '.' ).add ( field.name ).take ( );
	const type_record* entry = types_at ( in.types, field.item_record );
	stock::list < int32_t > order;
	store_handle handle;
	field_record item;

	stock::bytes_copy ( &handle, at, 8 );
	item.kind = field.item;
	item.record = field.item_record;

	const uint8_t* bytes = store_bytes ( in.data, handle );
	int32_t size = field_item_size ( in.types, field );
	int32_t count = size > 0 ? store_size ( in.data, handle ) / size : 0;

	for ( int32_t i = 0; i < count; i++ )
		if ( keyed_names ( in, field, bytes + i * size ) )
			order.push ( i );

	count = order.count ( );

	if ( entry && !entry->fields.empty ( ) && entry->fields [ 0 ].kind == field_kind::ENTITY )
		stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

			entity one;
			entity other;

			stock::bytes_copy ( &one, bytes + a * size, 8 );
			stock::bytes_copy ( &other, bytes + b * size, 8 );

			return scene_key ( in, one ) < scene_key ( in, other );

		} );

	for ( int32_t i = 0; i < stock::max ( count, 1 ); i++ ) {

		stock::lines_reference ( out, key );
		stock::lines_word ( out, path.get ( ) );

		if ( i < count )
			scene_write_field ( in, item, bytes + order [ i ] * size, out );

		stock::lines_end ( out );

	}

}

void world::scene_write_entity ( const world& in, entity one, stock::lines_writer& out ) {

	stock::list < int32_t > saved;

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( scene_saved ( in, type ) && world_has ( in, one, type ) )
			saved.push ( type );

	stock::sort_stable ( saved, [ & ] ( int32_t a, int32_t b ) {

		return in.types.types [ a ].name < in.types.types [ b ].name;

	} );

	scene_write_head ( in, one, out );

	for ( int32_t type : saved )
		scene_write_component ( in, one, type, out );

	leftovers_write ( in, one, nullptr, out );

}

bool world::scene_read_with ( world& into, const char* letters, int32_t size, uint32_t scene, bool existing, bool strict, stock::text& why, bool apart ) {

	stock::lines_document document;

	if ( !stock::lines_read ( letters, size, document ) ) {

		stock::writer problem;

		problem.add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem );
		why = stock::text ( problem.get ( ) );

		return false;

	}

	scene_reader reader;

	reader.document = &document;
	reader.into = &into;
	reader.scene = scene;
	reader.existing = existing;
	reader.strict = strict;

	if ( existing )
		scene_index ( into, reader.ids );
	else if ( scene != SCENE_NONE && !apart )
		scene_index ( into, reader.loaded );

	if ( !stock::lines_heads ( document, "scene" ) || stock::lines_version ( document ) != SCENE_VERSION ) {

		why = stock::text ( "a scene starts with the line: lathe scene 1" );

		return false;

	}

	if ( !scene_read_lines ( reader ) ) {

		why = reader.problem;

		return false;

	}

	const stock::list < entity >& children = existing ? reader.touched : reader.ids.values;

	if ( !scene_join ( reader, why ) )
		return false;

	for ( const older_lines& one : reader.olds )
		older_mend ( into.types.types [ one.type ], one.version, older_ask_lines, &one, world_write ( into, one.holder, one.type ) );

	if ( !scene_loop_free ( into, children, why ) )
		return false;

	for ( entity child : children ) {

		entity parent = hierarchy_parent ( into, child );

		if ( !parent.valid ( ) )
			continue;

		if ( existing )
			hierarchy_unlist ( into, parent, child );

		hierarchy_list ( into, parent, child, hierarchy_order ( into, child ) );

	}

	return true;

}

bool world::scene_join ( scene_reader& reader, stock::text& why ) {

	bool alone = reader.scene == SCENE_NONE;

	scene_store_maps ( reader );

	for ( const scene_link& link : reader.links ) {

		const entity* target = reader.ids.find ( link.target );

		if ( !target && !alone )
			target = reader.loaded.find ( link.target );

		if ( !target ) {

			why = stock::text ( alone ? "a link names an entity that is not in the scene" : "a link names an entity that is not in the scene or any loaded scene" );

			return false;

		}

		uint8_t* cell = world_write ( *reader.into, link.holder, link.type );

		if ( cell && link.listed != SCENE_UNLISTED ) {

			store_handle handle;

			stock::bytes_copy ( &handle, cell + link.listed, 8 );
			cell = link.offset + 8 <= store_size ( reader.into->data, handle ) ? store_bytes ( reader.into->data, handle ) : nullptr;

		}

		if ( cell )
			stock::bytes_copy ( cell + link.offset, target, 8 );

	}

	return scene_settle ( reader, why );

}

void world::scene_store_maps ( scene_reader& reader ) {

	for ( scene_map& one : reader.maps ) {

		uint8_t* cell = world_write ( *reader.into, one.holder, one.type );
		store_handle handle;

		if ( !cell || one.placed )
			continue;

		stock::bytes_copy ( &handle, cell + one.offset, 8 );
		store_put ( reader.into->data, handle, one.bytes.data ( ), one.bytes.count ( ) );
		stock::bytes_copy ( cell + one.offset, &handle, 8 );

	}

}

void world::scene_restore_maps ( scene_reader& reader ) {

	for ( const scene_map& one : reader.maps ) {

		uint8_t* cell = world_write ( *reader.into, one.holder, one.type );
		store_handle handle;

		if ( !cell )
			continue;

		stock::bytes_copy ( &handle, cell + one.offset, 8 );
		store_put ( reader.into->data, handle, one.before.data ( ), one.before.count ( ) );
		stock::bytes_copy ( cell + one.offset, &handle, 8 );

	}

}

world::scene_map& world::scene_mapped ( scene_reader& reader, entity holder, int32_t type, int32_t offset ) {

	uint64_t key = static_cast < uint64_t > ( holder.index ) << 32 | static_cast < uint64_t > ( static_cast < uint16_t > ( type ) ) << 16 | static_cast < uint16_t > ( offset );

	if ( const int32_t* index = reader.mapped.find ( key ) )
		return reader.maps [ *index ];

	scene_map made;

	made.holder = holder;
	made.type = type;
	made.offset = offset;
	made.line = reader.line;

	if ( const uint8_t* cell = world_read ( *reader.into, holder, type ) ) {

		store_handle handle;

		stock::bytes_copy ( &handle, cell + offset, 8 );

		if ( store_size ( reader.into->data, handle ) > 0 )
			made.before.add ( store_bytes ( reader.into->data, handle ), store_size ( reader.into->data, handle ) );

	}

	reader.mapped.set ( key, reader.maps.count ( ) );
	reader.maps.push ( stock::move ( made ) );

	return reader.maps.back ( );

}

bool world::scene_settle ( scene_reader& reader, stock::text& why ) {

	for ( const scene_map& one : reader.maps ) {

		const type_record* record = types_at ( reader.into->types, one.type );
		uint8_t* cell = world_write ( *reader.into, one.holder, one.type );

		for ( int32_t i = 0; record && cell && i < record->fields.count ( ); i++ ) {

			const field_record& field = record->fields [ i ];
			store_handle handle;

			if ( !field.keyed || field.offset != one.offset )
				continue;

			stock::bytes_copy ( &handle, cell + field.offset, 8 );

			if ( keyed_settle ( *reader.into, field, handle, true ) )
				continue;

			why = stock::writer ( ).add ( "line " ).number ( one.line + 1 ).add ( ": the map " ).add ( record->name ).letter ( '.' ).add ( field.name ).add ( " of @" ).natural ( scene_key ( *reader.into, one.holder ) ).add ( " has a key twice" ).take ( );
			scene_restore_maps ( reader );

			return false;

		}

	}

	return true;

}

bool world::scene_loop_free ( const world& in, const stock::list < entity >& children, stock::text& why ) {

	for ( entity child : children ) {

		entity parent = hierarchy_parent ( in, child );

		if ( !parent.valid ( ) || !( parent == child || hierarchy_descends ( in, parent, child ) ) )
			continue;

		why = stock::text ( stock::writer ( ).add ( "a parent link makes a loop: @" ).natural ( scene_key ( in, child ) ).add ( " would be under itself" ).get ( ) );

		return false;

	}

	return true;

}

bool world::scene_read_lines ( scene_reader& reader ) {

	const stock::lines_document& document = *reader.document;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		if ( stock::lines_word_is ( document, reader.line, 0, "asset" ) ) {

			if ( !scene_read_asset ( reader ) )
				return false;

			continue;

		}

		if ( stock::lines_word_is ( document, reader.line, 0, "shape" ) ) {

			if ( !scene_read_shape ( reader ) )
				return scene_fail ( reader, "a shape line holds a type, its version and the number of values in each of its fields" );

			continue;

		}

		const stock::lines_token* id = stock::lines_token_at ( document, reader.line, 0 );
		const stock::lines_token* name = stock::lines_token_at ( document, reader.line, 1 );

		if ( !id || id->kind != stock::lines_kind::REFERENCE || !name || name->kind != stock::lines_kind::WORD )
			return scene_fail ( reader, "a line starts with an entity and a name" );

		entity holder = scene_entity ( reader, id->reference );
		const char* words = stock::lines_letters ( document, name );

		if ( !holder.valid ( ) )
			return scene_fail ( reader, reader.scene != SCENE_NONE ? "an entity could not be made: its id is 0 or already loaded" : "an entity could not be made" );

		if ( !( stock::equal ( words, "entity" ) ? scene_read_head ( reader, holder ) : scene_read_component ( reader, holder, stock::text ( words ) ) ) )
			return false;

	}

	return true;

}

bool world::scene_read_asset ( scene_reader& reader ) {

	const stock::lines_document& document = *reader.document;
	const stock::lines_token* name = stock::lines_token_at ( document, reader.line, 1 );
	const stock::lines_token* key = stock::lines_token_at ( document, reader.line, 2 );

	if ( !name || name->kind != stock::lines_kind::TEXT || !key || key->kind != stock::lines_kind::TEXT || stock::lines_tokens ( document, reader.line ) != 3 )
		return scene_fail ( reader, "an asset line holds a file and its id" );

	reader.into->asset_ids.set ( stock::text ( stock::lines_letters ( document, name ) ), stock::text ( stock::lines_letters ( document, key ) ) );

	return true;

}

bool world::scene_read_head ( scene_reader& reader, entity holder ) {

	int32_t tokens = stock::lines_tokens ( *reader.document, reader.line );
	const stock::lines_token* order = tokens == 3 ? stock::lines_token_at ( *reader.document, reader.line, 2 ) : nullptr;

	if ( tokens > 2 && ( !order || order->kind != stock::lines_kind::NUMBER || !order->whole || order->integer < 1 || order->integer > SCENE_ORDER_MOST ) )
		return scene_fail ( reader, "an entity line holds nothing more than its place among the others" );

	scene_set_order ( *reader.into, holder, order ? static_cast < int32_t > ( order->integer ) : 0 );

	return true;

}

bool world::scene_read_component ( scene_reader& reader, entity holder, const stock::text& path ) {

	world& into = *reader.into;
	int32_t dot = path.find ( "." );
	int32_t tokens = stock::lines_tokens ( *reader.document, reader.line );
	stock::text type_name = dot >= 0 ? path.part ( 0, dot ) : path;
	stock::text field_name = dot >= 0 ? path.part ( dot + 1, path.size ( ) - dot - 1 ) : stock::text ( );
	int32_t type = types_known ( into.types, type_name.get ( ) );

	if ( type == TYPES_NONE )
		type = tags_learn ( into.types, path );

	reader.loose = !reader.strict && ( type == TYPES_NONE || type >= into.types.builtin );

	if ( type == TYPES_NONE || !scene_saved ( into, type ) ) {

		if ( !reader.loose || ( dot < 0 && tokens != 2 ) )
			return scene_fail ( reader, "a type that is not registered for scenes" );

		leftovers_put ( into, holder, leftovers_line ( *reader.document, reader.line ) );

		return true;

	}

	if ( reader.existing && type == into.types.parent )
		scene_unlist ( reader, holder );

	const type_record& record = into.types.types [ type ];
	uint8_t* cell = world_has ( into, holder, type ) ? world_write ( into, holder, type ) : world_add ( into, holder, type );
	bool older = scene_note ( reader, holder, type, type_name, field_name, tokens );

	if ( dot < 0 )
		return tokens == 2 || reader.loose || scene_fail ( reader, "a line naming only a type holds nothing more" );

	field_record part;
	const field_record* field = types_field ( into.types, type, field_name, part );

	int32_t slot = 0;
	field_record item;
	const field_record* listed = field ? nullptr : types_listed ( into.types, type, field_name, slot, item );

	if ( ( ( !field && !listed ) || !cell ) && !reader.loose )
		return scene_fail ( reader, "a field that the type does not have" );

	reader.token = 2;

	bool read = listed && cell ? scene_read_item ( reader, *listed, item, holder, type, slot, cell + listed->offset ) : field && cell && ( field_lists ( *field ) ? scene_read_items ( reader, *field, holder, type, cell + field->offset ) : scene_read_field ( reader, *field, holder, type, field->offset, cell + field->offset ) );

	if ( !read && !reader.loose )
		return false;

	if ( !read && !older )
		leftovers_put ( into, holder, { record.name, field_name, leftovers_values ( *reader.document, reader.line, 2 ) } );

	return reader.token == tokens || reader.loose || scene_fail ( reader, "a line holds more values than its field" );

}

void world::scene_unlist ( scene_reader& reader, entity holder ) {

	if ( reader.unlisted.has ( entity_bits ( holder ) ) )
		return;

	entity before = hierarchy_parent ( *reader.into, holder );

	if ( before.valid ( ) )
		hierarchy_unlist ( *reader.into, before, holder );

	reader.unlisted.add ( entity_bits ( holder ) );

}

bool world::scene_read_shape ( scene_reader& reader ) {

	stock::text type;
	older_shape made;

	if ( !leftovers_shape ( *reader.document, reader.line, type, made ) )
		return false;

	reader.shapes.set ( type, made );

	if ( types_known ( reader.into->types, type.get ( ) ) == TYPES_NONE )
		reader.into->leftovers.shapes.set ( type, made );

	return true;

}

bool world::scene_note ( scene_reader& reader, entity holder, int32_t type, const stock::text& type_name, const stock::text& field_name, int32_t tokens ) {

	const older_shape* shape = reader.shapes.find ( type_name );
	const type_record& record = reader.into->types.types [ type ];
	int32_t version = shape ? shape->version : 1;

	if ( ( reader.existing && !shape ) || !record.upgrade || version >= record.version )
		return false;

	if ( reader.olds.empty ( ) || reader.olds.back ( ).holder != holder || reader.olds.back ( ).type != type ) {

		older_lines made;

		made.document = reader.document;
		made.holder = holder;
		made.type = type;
		made.version = version;
		reader.olds.push ( stock::move ( made ) );

	}

	if ( !field_name.empty ( ) )
		reader.olds.back ( ).lines.push ( older_line { field_name, reader.line, 2, tokens - 2 } );

	return true;

}

bool world::scene_fail ( scene_reader& reader, const char* what ) {

	stock::writer problem;

	problem.add ( "line " ).number ( reader.document && reader.line < reader.document->lines.count ( ) ? reader.document->lines [ reader.line ].number : 0 ).add ( ": " ).add ( what );
	reader.problem = stock::text ( problem.get ( ) );

	return false;

}

world::entity world::scene_entity ( scene_reader& reader, uint64_t id ) {

	const entity* known = reader.ids.find ( id );

	if ( known ) {

		if ( reader.existing && reader.touching.add ( entity_bits ( *known ) ) )
			reader.touched.push ( *known );

		return *known;

	}

	if ( reader.scene != SCENE_NONE && ( id == 0 || reader.loaded.find ( id ) ) )
		return entity ( );

	entity made = world_create ( *reader.into );

	reader.ids.set ( id, made );

	if ( reader.existing && reader.touching.add ( entity_bits ( made ) ) )
		reader.touched.push ( made );

	if ( reader.scene != SCENE_NONE )
		cells_put ( *reader.into, made, reader.into->types.scene_entry, own_scene_entry { id, reader.scene } );

	return made;

}

bool world::scene_read_values ( scene_reader& reader, const type_record& record, entity holder, int32_t type, int32_t base, uint8_t* cell ) {

	const older_shape* shape = reader.shapes.find ( record.name );

	if ( !shape && !record.was.empty ( ) )
		shape = reader.shapes.find ( record.was );

	if ( shape && !shape->parts.empty ( ) )
		return scene_read_shaped ( reader, *shape, record, holder, type, base, cell );

	for ( const field_record& field : record.fields )
		if ( !scene_read_field ( reader, field, holder, type, base + field.offset, cell + field.offset ) )
			return false;

	return true;

}

bool world::scene_read_shaped ( scene_reader& reader, const older_shape& shape, const type_record& record, entity holder, int32_t type, int32_t base, uint8_t* cell ) {

	int32_t stop = reader.stop;
	older_lines from;

	from.document = reader.document;
	from.version = shape.version;

	for ( const older_part& part : shape.parts ) {

		const field_record* field = types_field ( record, part.name.get ( ) );
		int32_t start = reader.token;

		if ( start + part.count > stop )
			return scene_fail ( reader, "a field is missing values" );

		from.lines.push ( older_line { part.name, reader.line, start, part.count } );
		reader.stop = start + part.count;

		if ( field && !scene_read_field ( reader, *field, holder, type, base + field->offset, cell + field->offset ) && !reader.loose )
			return false;

		reader.token = start + part.count;
		reader.stop = stop;

	}

	older_mend ( record, shape.version, older_ask_lines, &from, cell );

	return true;

}

bool world::scene_read_field ( scene_reader& reader, const field_record& field, entity holder, int32_t type, int32_t base, uint8_t* at ) {

	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( reader.into->types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : field_size ( field.kind );

	for ( int32_t i = 0; i < field.count; i++ ) {

		if ( nested ) {

			if ( !scene_read_values ( reader, *nested, holder, type, base + i * step, at + i * step ) )
				return false;

			continue;

		}

		const stock::lines_token* token = scene_next ( reader );

		if ( !token )
			return reader.loose || scene_fail ( reader, "a field is missing values" );

		if ( !scene_read_value ( reader, field.kind, *token, scene_link { holder, type, base + i * step, token->reference, reader.listed }, at + i * step ) )
			return false;

	}

	return true;

}

bool world::scene_read_value ( scene_reader& reader, field_kind kind, const stock::lines_token& token, const scene_link& link, uint8_t* one ) {

	const char* letters = stock::lines_letters ( *reader.document, &token );

	if ( binary_numeric ( kind ) )
		return scene_read_number ( reader, token, kind, one );

	switch ( kind ) {

		case field_kind::ENTITY:

			if ( token.kind == stock::lines_kind::REFERENCE )
				reader.links.push ( link );
			else if ( token.kind == stock::lines_kind::WORD && stock::equal ( letters, "none" ) )
				stock::bytes_zero ( one, 8 );
			else
				return scene_fail ( reader, "a link is a reference or none" );

			return true;

		case field_kind::ASSET: {

			if ( token.kind != stock::lines_kind::TEXT )
				return scene_fail ( reader, "a file is written as text" );

			uint64_t key = assets_read ( *reader.into, stock::text ( letters, token.text_size ) );

			stock::bytes_copy ( one, &key, 8 );

			return true;

		}

		case field_kind::TEXT:
		case field_kind::BUFFER: return scene_read_held ( reader, kind, token, one );
		default: return true;

	}

}

bool world::scene_read_held ( scene_reader& reader, field_kind kind, const stock::lines_token& token, uint8_t* one ) {

	store& data = reader.into->data;
	const char* letters = stock::lines_letters ( *reader.document, &token );
	store_handle handle;

	if ( token.kind != stock::lines_kind::TEXT )
		return scene_fail ( reader, "text is expected" );

	stock::bytes_copy ( &handle, one, 8 );

	if ( kind == field_kind::TEXT ) {

		store_text_set ( data, handle, letters );

	} else {

		stock::list < uint8_t > bytes;

		if ( !stock::hex_read ( letters, token.text_size, bytes ) )
			return scene_fail ( reader, "a buffer is written in hex" );

		store_free ( data, handle );
		handle = store_make ( data, bytes.count ( ) );
		stock::bytes_copy ( store_bytes ( data, handle ), bytes.data ( ), bytes.count ( ) );

	}

	stock::bytes_copy ( one, &handle, 8 );

	return true;

}

bool world::scene_read_items ( scene_reader& reader, const field_record& field, entity holder, int32_t type, uint8_t* at ) {

	int32_t tokens = stock::lines_tokens ( *reader.document, reader.line );
	const stock::lines_token* first = reader.token + 1 == tokens ? stock::lines_token_at ( *reader.document, reader.line, reader.token ) : nullptr;

	if ( first && first->kind == stock::lines_kind::TEXT && field.item != field_kind::ASSET && !field.keyed )
		return scene_read_field ( reader, field, holder, type, field.offset, at );

	const type_record* nested = types_at ( reader.into->types, field.item_record );
	int32_t size = field_item_size ( reader.into->types, field );
	int32_t links = reader.links.count ( );
	stock::list < uint8_t > bytes;
	store_handle handle;
	field_record item;
	bool fine = size > 0;

	item.kind = field.item;
	item.record = field.item_record;
	reader.listed = field.offset;

	int32_t base = field.keyed ? scene_mapped ( reader, holder, type, field.offset ).bytes.count ( ) : 0;


	while ( fine && reader.token < tokens ) {

		int32_t from = bytes.count ( );
		int32_t token = reader.token;

		bytes.resize ( from + size );

		if ( nested )
			stock::bytes_copy ( bytes.data ( ) + from, nested->defaults.data ( ), size );

		fine = scene_read_field ( reader, item, holder, type, base + from, bytes.data ( ) + from ) && reader.token > token;

	}

	reader.listed = SCENE_UNLISTED;

	if ( !fine ) {

		while ( reader.links.count ( ) > links )
			reader.links.pop ( );

		return false;

	}

	if ( field.keyed ) {

		scene_map& mapped = scene_mapped ( reader, holder, type, field.offset );

		mapped.line = reader.line;
		mapped.bytes.add ( bytes.data ( ), bytes.count ( ) );

		return true;

	}

	stock::bytes_copy ( &handle, at, 8 );
	store_put ( reader.into->data, handle, bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( at, &handle, 8 );

	return true;

}

bool world::scene_read_item ( scene_reader& reader, const field_record& field, const field_record& item, entity holder, int32_t type, int32_t slot, const uint8_t* at ) {

	store& data = reader.into->data;
	int32_t each = field_item_size ( reader.into->types, field );
	int32_t size = field_bytes ( reader.into->types, item );
	stock::list < uint8_t > bytes;
	store_handle handle;

	stock::bytes_copy ( &handle, at, 8 );

	if ( each <= 0 || size <= 0 || slot >= store_size ( data, handle ) / each )
		return scene_fail ( reader, "the list has no item with that number" );

	bytes.resize ( size );
	stock::bytes_copy ( bytes.data ( ), store_bytes ( data, handle ) + item.offset, size );
	reader.listed = field.offset;

	int32_t links = reader.links.count ( );
	bool fine = scene_read_field ( reader, item, holder, type, item.offset, bytes.data ( ) );

	reader.listed = SCENE_UNLISTED;

	if ( fine && field.keyed ) {

		scene_map& mapped = scene_mapped ( reader, holder, type, field.offset );

		mapped.line = reader.line;
		mapped.placed = mapped.bytes.empty ( );

	}

	if ( fine ) {

		stock::bytes_copy ( store_bytes ( data, handle ) + item.offset, bytes.data ( ), size );

		return true;

	}

	while ( reader.links.count ( ) > links )
		reader.links.pop ( );

	return false;

}

bool world::scene_write_named ( const world& in, entity one, int32_t type, const stock::text& name, stock::lines_writer& out ) {

	const uint8_t* cell = world_read ( in, one, type );
	field_record part;
	int32_t slot = 0;
	const field_record* field = types_field ( in.types, type, name, part );
	field_record item;
	const field_record* listed = field ? nullptr : types_listed ( in.types, type, name, slot, item );

	if ( cell && field )
		scene_write_held ( in, *field, cell + field->offset, out );

	if ( !cell || !listed )
		return cell && field;

	store_handle handle;
	int32_t size = field_item_size ( in.types, *listed );

	stock::bytes_copy ( &handle, cell + listed->offset, 8 );

	if ( size <= 0 || slot >= store_size ( in.data, handle ) / size )
		return false;

	scene_write_field ( in, item, store_bytes ( in.data, handle ) + item.offset, out );

	return true;

}

bool world::scene_read_number ( scene_reader& reader, const stock::lines_token& token, field_kind kind, uint8_t* one ) {

	double value = 0.0;
	bool read = older_number ( *reader.document, &token, value );
	const char* wrong = scene_misfit ( token, kind, read );

	if ( wrong && !( reader.loose && read ) )
		return scene_fail ( reader, wrong );

	if ( !wrong && token.kind == stock::lines_kind::NUMBER && token.whole && kind != field_kind::FLOAT32 && kind != field_kind::FLOAT64 )
		stock::bytes_copy ( one, &token.integer, field_size ( kind ) );
	else if ( kind == field_kind::FLOAT64 && token.kind == stock::lines_kind::NUMBER )
		stock::bytes_copy ( one, &token.number, 8 );
	else
		binary_put_number ( one, kind, value );

	return true;

}

const char* world::scene_misfit ( const stock::lines_token& token, field_kind kind, bool read ) {

	bool number = token.kind == stock::lines_kind::NUMBER;

	if ( kind == field_kind::BOOLEAN )
		return !number && read ? nullptr : "a truth is true or false";

	if ( kind == field_kind::FLOAT32 || kind == field_kind::FLOAT64 )
		return number ? nullptr : "a number is expected";

	if ( !number || !token.whole )
		return "a whole number is expected";

	return scene_whole ( kind, reinterpret_cast < const uint8_t* > ( &token.integer ) ) == token.integer ? nullptr : "a whole number does not fit its field";

}

const stock::lines_token* world::scene_next ( scene_reader& reader ) {

	if ( reader.token >= reader.stop )
		return nullptr;

	return stock::lines_token_at ( *reader.document, reader.line, reader.token++ );

}