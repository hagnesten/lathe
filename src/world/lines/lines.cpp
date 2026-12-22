#include "world/lines/lines.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/assets/assets.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/codecs/hex/hex.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"

bool world::scene_saved ( const world& in, int32_t type ) {

	const type_record* record = types_at ( in.types, type );

	return record && ( record->role == type_role::COMPONENT || record->role == type_role::TAG ) && record->clock == type_clock::TICK && type != in.types.children && type != in.types.scene_entry;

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

	for ( const scene_place& place : placed ) {

		entity one = place.one;
		uint64_t key = place.key;

		scene_write_head ( in, one, out );

		for ( int32_t type : saved ) {

			if ( !world_has ( in, one, type ) )
				continue;

			const type_record& record = in.types.types [ type ];
			const uint8_t* cell = world_read ( in, one, type );

			if ( !cell || record.fields.empty ( ) ) {

				stock::lines_reference ( out, key );
				stock::lines_word ( out, record.name.get ( ) );
				stock::lines_end ( out );

				continue;

			}

			for ( const field_record& field : record.fields ) {

				stock::writer path;

				path.add ( record.name ).letter ( '.' ).add ( field.name );
				stock::lines_reference ( out, key );
				stock::lines_word ( out, path.get ( ) );
				scene_write_field ( in, field, cell + field.offset, out );
				stock::lines_end ( out );

			}

		}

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

		const uint8_t* one = at + i * step;

		switch ( field.kind ) {

			case field_kind::BOOLEAN: stock::lines_word ( out, one [ 0 ] ? "true" : "false" ); break;
			case field_kind::INT8: stock::lines_integer ( out, static_cast < int8_t > ( one [ 0 ] ) ); break;
			case field_kind::UINT8: stock::lines_integer ( out, one [ 0 ] ); break;

			case field_kind::INT16:
			case field_kind::UINT16: {

				uint16_t value = 0;

				stock::bytes_copy ( &value, one, 2 );
				stock::lines_integer ( out, field.kind == field_kind::INT16 ? static_cast < int64_t > ( static_cast < int16_t > ( value ) ) : static_cast < int64_t > ( value ) );

				break;

			}

			case field_kind::INT32:
			case field_kind::UINT32:
			case field_kind::ENUM: {

				uint32_t value = 0;

				stock::bytes_copy ( &value, one, 4 );
				stock::lines_integer ( out, field.kind == field_kind::UINT32 ? static_cast < int64_t > ( value ) : static_cast < int64_t > ( static_cast < int32_t > ( value ) ) );

				break;

			}

			case field_kind::ASSET: {

				uint64_t key = 0;

				stock::bytes_copy ( &key, one, 8 );

				stock::text path = assets_write ( in, key );

				stock::lines_text ( out, path.get ( ), path.size ( ) );

				break;

			}

			case field_kind::INT64:
			case field_kind::UINT64: {

				int64_t value = 0;

				stock::bytes_copy ( &value, one, 8 );
				stock::lines_integer ( out, value );

				break;

			}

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

			case field_kind::ENTITY: {

				entity link;

				stock::bytes_copy ( &link, one, 8 );

				if ( entities_alive ( in.entities, link ) )
					stock::lines_reference ( out, scene_key ( in, link ) );
				else
					stock::lines_word ( out, "none" );

				break;

			}

			case field_kind::TEXT: {

				store_handle handle;

				stock::bytes_copy ( &handle, one, 8 );
				stock::lines_text ( out, store_text ( in.data, handle ) );

				break;

			}

			case field_kind::BUFFER: {

				store_handle handle;

				stock::bytes_copy ( &handle, one, 8 );

				stock::text hex = stock::hex_write ( store_bytes ( in.data, handle ), store_size ( in.data, handle ) );

				stock::lines_text ( out, hex.get ( ), hex.size ( ) );

				break;

			}

			case field_kind::RECORD:

				if ( nested )
					scene_write_values ( in, *nested, one, out );

				break;

		}

	}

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

bool world::scene_read ( world& into, const char* letters, int32_t size, stock::text& why ) {

	return scene_read_scene ( into, letters, size, SCENE_NONE, why );

}

bool world::scene_read_scene ( world& into, const char* letters, int32_t size, uint32_t scene, stock::text& why ) {

	return scene_read_with ( into, letters, size, scene, false, why );

}

bool world::scene_apply ( world& into, uint32_t scene, const char* letters, int32_t size, stock::text& why ) {

	stock::writer whole;

	whole.add ( "lathe scene 1\n" ).add ( letters, size );

	return scene_read_with ( into, whole.get ( ), whole.size ( ), scene, true, why );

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

		stock::writer path;

		path.add ( record->name ).letter ( '.' ).add ( field.name );
		stock::lines_reference ( out, key );
		stock::lines_word ( out, path.get ( ) );
		scene_write_field ( in, field, cell + field.offset, out );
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

}

bool world::scene_read_with ( world& into, const char* letters, int32_t size, uint32_t scene, bool existing, stock::text& why ) {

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

	if ( existing )
		scene_index ( into, reader.ids );
	else if ( scene != SCENE_NONE )
		scene_index ( into, reader.loaded );

	if ( !stock::lines_heads ( document, "scene" ) || stock::lines_version ( document ) != SCENE_VERSION ) {

		why = stock::text ( "a scene starts with the line: lathe scene 1" );

		return false;

	}

	if ( !scene_read_lines ( reader ) ) {

		why = reader.problem;

		return false;

	}

	for ( const scene_link& link : reader.links ) {

		const entity* target = reader.ids.find ( link.target );

		if ( !target && scene != SCENE_NONE )
			target = reader.loaded.find ( link.target );

		if ( !target ) {

			why = stock::text ( scene != SCENE_NONE ? "a link names an entity that is not in the scene or any loaded scene" : "a link names an entity that is not in the scene" );

			return false;

		}

		uint8_t* cell = world_write ( into, link.holder, link.type );

		if ( cell )
			stock::bytes_copy ( cell + link.offset, target, 8 );

	}

	if ( !scene_loop_free ( into, existing ? reader.touched : reader.ids.values, why ) )
		return false;

	if ( existing ) {

		for ( entity child : reader.touched ) {

			entity parent = hierarchy_parent ( into, child );

			if ( !parent.valid ( ) )
				continue;

			hierarchy_unlist ( into, parent, child );
			hierarchy_list ( into, parent, child, hierarchy_order ( into, child ) );

		}

		return true;

	}

	for ( int32_t i = 0; i < reader.ids.count ( ); i++ ) {

		entity child = reader.ids.values [ i ];
		entity parent = hierarchy_parent ( into, child );

		if ( parent.valid ( ) )
			hierarchy_list ( into, parent, child, hierarchy_order ( into, child ) );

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
	world& into = *reader.into;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		const stock::lines_token* id = stock::lines_token_at ( document, reader.line, 0 );
		const stock::lines_token* name = stock::lines_token_at ( document, reader.line, 1 );

		if ( stock::lines_word_is ( document, reader.line, 0, "asset" ) ) {

			const stock::lines_token* key = stock::lines_token_at ( document, reader.line, 2 );

			if ( !name || name->kind != stock::lines_kind::TEXT || !key || key->kind != stock::lines_kind::TEXT || stock::lines_tokens ( document, reader.line ) != 3 )
				return scene_fail ( reader, "an asset line holds a file and its id" );

			into.asset_ids.set ( stock::text ( stock::lines_letters ( document, name ) ), stock::text ( stock::lines_letters ( document, key ) ) );

			continue;

		}

		if ( !id || id->kind != stock::lines_kind::REFERENCE || !name || name->kind != stock::lines_kind::WORD )
			return scene_fail ( reader, "a line starts with an entity and a name" );

		entity holder = scene_entity ( reader, id->reference );
		const char* words = stock::lines_letters ( document, name );
		int32_t tokens = stock::lines_tokens ( document, reader.line );

		if ( !holder.valid ( ) )
			return scene_fail ( reader, reader.scene != SCENE_NONE ? "an entity could not be made: its id is 0 or already loaded" : "an entity could not be made" );

		if ( stock::equal ( words, "entity" ) ) {

			const stock::lines_token* order = tokens == 3 ? stock::lines_token_at ( document, reader.line, 2 ) : nullptr;

			if ( tokens > 2 && ( !order || order->kind != stock::lines_kind::NUMBER || !order->whole || order->integer < 1 || order->integer > SCENE_ORDER_MOST ) )
				return scene_fail ( reader, "an entity line holds nothing more than its place among the others" );

			scene_set_order ( into, holder, order ? static_cast < int32_t > ( order->integer ) : 0 );
			continue;

		}

		stock::text path ( words );
		int32_t dot = path.find ( "." );
		stock::text type_name = dot >= 0 ? path.part ( 0, dot ) : path;
		int32_t type = types_find ( into.types, type_name.get ( ) );

		if ( type == TYPES_NONE || !scene_saved ( into, type ) )
			return scene_fail ( reader, "a type that is not registered for scenes" );

		const type_record& record = into.types.types [ type ];

		if ( reader.existing && type == into.types.parent && !reader.unlisted.has ( holder ) ) {

			entity before = hierarchy_parent ( into, holder );

			if ( before.valid ( ) )
				hierarchy_unlist ( into, before, holder );

			reader.unlisted.push ( holder );

		}

		uint8_t* cell = world_has ( into, holder, type ) ? world_write ( into, holder, type ) : world_add ( into, holder, type );

		if ( dot < 0 ) {

			if ( tokens != 2 )
				return scene_fail ( reader, "a line naming only a type holds nothing more" );

			continue;

		}

		stock::text field_name = path.part ( dot + 1, path.size ( ) - dot - 1 );
		const field_record* field = nullptr;

		for ( const field_record& one : record.fields )
			if ( one.name == field_name )
				field = &one;

		if ( !field || !cell )
			return scene_fail ( reader, "a field that the type does not have" );

		reader.token = 2;

		if ( !scene_read_field ( reader, *field, holder, type, field->offset, cell + field->offset ) )
			return false;

		if ( reader.token != tokens )
			return scene_fail ( reader, "a line holds more values than its field" );

	}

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

		if ( reader.existing && !reader.touched.has ( *known ) )
			reader.touched.push ( *known );

		return *known;

	}

	if ( reader.scene != SCENE_NONE && ( id == 0 || reader.loaded.find ( id ) ) )
		return entity ( );

	entity made = world_create ( *reader.into );

	reader.ids.set ( id, made );

	if ( reader.existing )
		reader.touched.push ( made );

	if ( reader.scene != SCENE_NONE )
		cells_put ( *reader.into, made, reader.into->types.scene_entry, own_scene_entry { id, reader.scene } );

	return made;

}

bool world::scene_read_values ( scene_reader& reader, const type_record& record, entity holder, int32_t type, int32_t base, uint8_t* cell ) {

	for ( const field_record& field : record.fields )
		if ( !scene_read_field ( reader, field, holder, type, base + field.offset, cell + field.offset ) )
			return false;

	return true;

}

bool world::scene_read_field ( scene_reader& reader, const field_record& field, entity holder, int32_t type, int32_t base, uint8_t* at ) {

	world& into = *reader.into;
	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( into.types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : field_size ( field.kind );

	for ( int32_t i = 0; i < field.count; i++ ) {

		uint8_t* one = at + i * step;

		if ( nested ) {

			if ( !scene_read_values ( reader, *nested, holder, type, base + i * step, one ) )
				return false;

			continue;

		}

		const stock::lines_token* token = scene_next ( reader );

		if ( !token )
			return scene_fail ( reader, "a field is missing values" );

		switch ( field.kind ) {

			case field_kind::BOOLEAN: {

				const char* word = token->kind == stock::lines_kind::WORD ? stock::lines_letters ( *reader.document, token ) : nullptr;

				if ( !word || ( !stock::equal ( word, "true" ) && !stock::equal ( word, "false" ) ) )
					return scene_fail ( reader, "a truth is true or false" );

				one [ 0 ] = stock::equal ( word, "true" ) ? 1 : 0;

				break;

			}

			case field_kind::FLOAT32:
			case field_kind::FLOAT64: {

				if ( token->kind != stock::lines_kind::NUMBER )
					return scene_fail ( reader, "a number is expected" );

				if ( field.kind == field_kind::FLOAT32 ) {

					float value = static_cast < float > ( token->number );

					stock::bytes_copy ( one, &value, 4 );

				} else {

					stock::bytes_copy ( one, &token->number, 8 );

				}

				break;

			}

			case field_kind::ENTITY: {

				if ( token->kind == stock::lines_kind::REFERENCE ) {

					reader.links.push ( scene_link { holder, type, base + i * step, token->reference } );

				} else if ( token->kind == stock::lines_kind::WORD && stock::equal ( stock::lines_letters ( *reader.document, token ), "none" ) ) {

					stock::bytes_zero ( one, 8 );

				} else {

					return scene_fail ( reader, "a link is a reference or none" );

				}

				break;

			}

			case field_kind::ASSET: {

				if ( token->kind != stock::lines_kind::TEXT )
					return scene_fail ( reader, "a file is written as text" );

				uint64_t key = assets_read ( into, stock::text ( stock::lines_letters ( *reader.document, token ), token->text_size ) );

				stock::bytes_copy ( one, &key, 8 );

				break;

			}

			case field_kind::TEXT:
			case field_kind::BUFFER: {

				if ( token->kind != stock::lines_kind::TEXT )
					return scene_fail ( reader, "text is expected" );

				store_handle handle;

				stock::bytes_copy ( &handle, one, 8 );

				if ( field.kind == field_kind::TEXT ) {

					store_text_set ( into.data, handle, stock::lines_letters ( *reader.document, token ) );

				} else {

					stock::list < uint8_t > bytes;

					if ( !stock::hex_read ( stock::lines_letters ( *reader.document, token ), token->text_size, bytes ) )
						return scene_fail ( reader, "a buffer is written in hex" );

					store_free ( into.data, handle );
					handle = store_make ( into.data, bytes.count ( ) );
					stock::bytes_copy ( store_bytes ( into.data, handle ), bytes.data ( ), bytes.count ( ) );

				}

				stock::bytes_copy ( one, &handle, 8 );

				break;

			}

			default: {

				if ( token->kind != stock::lines_kind::NUMBER || !token->whole )
					return scene_fail ( reader, "a whole number is expected" );

				int64_t value = token->integer;
				int32_t size = field_size ( field.kind );
				bool fits = true;

				switch ( field.kind ) {

					case field_kind::INT8: fits = value >= -128 && value <= 127; break;
					case field_kind::UINT8: fits = value >= 0 && value <= 255; break;
					case field_kind::INT16: fits = value >= -32768 && value <= 32767; break;
					case field_kind::UINT16: fits = value >= 0 && value <= 65535; break;
					case field_kind::INT32:
					case field_kind::ENUM: fits = value >= -2147483647ll - 1 && value <= 2147483647ll; break;
					case field_kind::UINT32: fits = value >= 0 && value <= 4294967295ll; break;
					default: break;

				}

				if ( !fits )
					return scene_fail ( reader, "a whole number does not fit its field" );

				stock::bytes_copy ( one, &value, size );

			}

		}

	}

	return true;

}

const stock::lines_token* world::scene_next ( scene_reader& reader ) {

	return stock::lines_token_at ( *reader.document, reader.line, reader.token++ );

}