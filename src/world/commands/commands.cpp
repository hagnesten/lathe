#include "world/commands/commands.h"
#include "world/beside/beside.h"
#include "world/events/events.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/store/store.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"

void world::commands_at ( command_list& into, uint32_t system, uint32_t chunk, uint32_t row ) {

	into.system = system;
	into.chunk = chunk;
	into.row = row;

}

world::command& world::commands_push ( command_list& into, command_kind kind, entity target, int32_t type ) {

	command made;

	made.kind = kind;
	made.target = target;
	made.type = type;
	made.system = into.system;
	made.chunk = into.chunk;
	made.row = into.row;
	made.sequence = into.commands.count ( );
	into.commands.push ( made );

	return into.commands.back ( );

}

void world::commands_bytes ( command_list& into, command& made, const void* bytes, int32_t size ) {

	if ( !bytes || size <= 0 )
		return;

	made.data_from = into.data.count ( );
	made.data_size = size;
	into.data.add ( static_cast < const uint8_t* > ( bytes ), size );

}

world::entity world::commands_create ( command_list& into, const int32_t* types, int32_t count ) {

	entity fresh = { into.fresh++, COMMANDS_FRESH };
	command& made = commands_push ( into, command_kind::CREATE, fresh, TYPES_NONE );

	made.types_from = into.types.count ( );
	made.types_count = count > 0 && types ? count : 0;
	into.types.add ( types, made.types_count );

	return fresh;

}

world::entity world::commands_place ( command_list& into, uint64_t pattern ) {

	entity fresh = { into.fresh++, COMMANDS_FRESH };
	command& made = commands_push ( into, command_kind::PLACE, fresh, TYPES_NONE );

	commands_bytes ( into, made, &pattern, sizeof ( pattern ) );

	return fresh;

}

void world::commands_open ( command_list& into, int32_t scene ) {

	command& made = commands_push ( into, command_kind::OPEN, entity ( ), TYPES_NONE );

	commands_bytes ( into, made, &scene, sizeof ( scene ) );

}

void world::commands_beside ( command_list& into, int32_t scene, int32_t pace ) {

	command& made = commands_push ( into, command_kind::BESIDE, entity ( ), TYPES_NONE );
	const int32_t asked [ 2 ] = { scene, pace };

	commands_bytes ( into, made, asked, sizeof ( asked ) );

}

void world::commands_shut ( command_list& into, uint64_t scene ) {

	command& made = commands_push ( into, command_kind::SHUT, entity ( ), TYPES_NONE );

	commands_bytes ( into, made, &scene, sizeof ( scene ) );

}

void world::commands_attach ( command_list& into, entity child, entity parent, bool stay ) {

	command& made = commands_push ( into, command_kind::ATTACH, child, TYPES_NONE );

	made.other = parent;
	made.stay = stay;

}

void world::commands_belong ( command_list& into, entity which, entity with ) {

	commands_push ( into, command_kind::BELONG, which, TYPES_NONE ).other = with;

}

void world::commands_destroy ( command_list& into, entity which ) {

	commands_push ( into, command_kind::DESTROY, which, TYPES_NONE );

}

void world::commands_add ( command_list& into, entity which, int32_t type, const void* bytes, int32_t size ) {

	command& made = commands_push ( into, command_kind::ADD, which, type );

	commands_bytes ( into, made, bytes, size );

}

void world::commands_remove ( command_list& into, entity which, int32_t type ) {

	commands_push ( into, command_kind::REMOVE, which, type );

}

void world::commands_set ( command_list& into, entity which, int32_t type, const void* bytes, int32_t size ) {

	command& made = commands_push ( into, command_kind::SET, which, type );

	commands_bytes ( into, made, bytes, size );

}

void world::commands_fill ( command_list& into, entity which, int32_t type, int32_t field_offset, const void* bytes, int32_t size ) {

	command& made = commands_push ( into, command_kind::FILL, which, type );

	made.field_offset = field_offset;
	commands_bytes ( into, made, bytes, size );

}

void world::commands_emit ( command_list& into, int32_t type, const void* bytes, int32_t size, int64_t ticks, entity who ) {

	command& made = commands_push ( into, command_kind::EMIT, who, type );

	made.ticks = ticks;
	commands_bytes ( into, made, bytes, size );

}

void world::commands_forget ( command_list& into, int32_t type, entity who ) {

	commands_push ( into, command_kind::FORGET, who, type );

}

bool world::commands_fresh ( entity which ) {

	return which.generation == COMMANDS_FRESH;

}

world::entity world::commands_made ( const stock::list < entity >& created, entity which ) {

	if ( !commands_fresh ( which ) )
		return which;

	return which.index < static_cast < uint32_t > ( created.count ( ) ) ? created [ static_cast < int32_t > ( which.index ) ] : entity ( );

}

void world::commands_fill_apply ( world& in, entity target, const command& one, const uint8_t* bytes ) {

	const type_record* record = types_at ( in.types, one.type );

	if ( !record )
		return;

	for ( const field_record& field : record->fields ) {

		if ( field.kind != field_kind::BUFFER || field.offset != one.field_offset )
			continue;

		uint8_t* place = world_write ( in, target, one.type );
		store_handle handle;

		if ( !place )
			return;

		stock::bytes_copy ( &handle, place + field.offset, sizeof ( handle ) );
		store_put ( in.data, handle, bytes, one.data_size );
		stock::bytes_copy ( place + field.offset, &handle, sizeof ( handle ) );

		return;

	}

}

void world::commands_apply ( world& in, command_list* const* lists, int32_t count, stock::list < entity >* made ) {

	int32_t waiting = 0;

	for ( int32_t l = 0; l < count; l++ )
		waiting += lists [ l ]->commands.count ( );

	if ( waiting == 0 )
		return;

	stock::list < command_order > order;
	stock::list < stock::list < entity > > created;
	bool any = false;

	for ( int32_t l = 0; l < count; l++ )
		any = any || lists [ l ]->commands.count ( ) > 0;

	if ( !any )
		return;

	for ( int32_t l = 0; l < count; l++ ) {

		stock::list < entity > fresh;

		fresh.fill ( static_cast < int32_t > ( lists [ l ]->fresh ), entity ( ) );
		created.push ( stock::move ( fresh ) );

		for ( int32_t c = 0; c < lists [ l ]->commands.count ( ); c++ )
			order.push ( command_order { l, c } );

	}

	stock::sort_stable ( order, [ & ] ( const command_order& a, const command_order& b ) {

		const command& x = lists [ a.list ]->commands [ a.at ];
		const command& y = lists [ b.list ]->commands [ b.at ];

		if ( x.system != y.system )
			return x.system < y.system;

		if ( x.chunk != y.chunk )
			return x.chunk < y.chunk;

		if ( x.row != y.row )
			return x.row < y.row;

		if ( a.list != b.list )
			return a.list < b.list;

		return x.sequence < y.sequence;

	} );

	for ( const command_order& at : order ) {

		command_list& list = *lists [ at.list ];
		const command& one = list.commands [ at.at ];
		entity target = one.target;
		const uint8_t* bytes = one.data_size > 0 ? list.data.data ( ) + one.data_from : nullptr;

		if ( one.kind != command_kind::CREATE && one.kind != command_kind::PLACE )
			target = commands_made ( created [ at.list ], target );

		switch ( one.kind ) {

			case command_kind::CREATE:

				created [ at.list ] [ static_cast < int32_t > ( target.index ) ] = world_create_with ( in, list.types.data ( ) + one.types_from, one.types_count );
				beside_belong ( in, created [ at.list ] [ static_cast < int32_t > ( target.index ) ], list.scene );

				break;

			case command_kind::PLACE: {

				uint64_t pattern = 0;

				stock::bytes_copy ( &pattern, bytes, sizeof ( pattern ) );
				created [ at.list ] [ static_cast < int32_t > ( target.index ) ] = patterns_spawn ( in, pattern );
				beside_belong ( in, created [ at.list ] [ static_cast < int32_t > ( target.index ) ], list.scene );

				break;

			}

			case command_kind::OPEN: {

				int32_t scene = 0;

				stock::bytes_copy ( &scene, bytes, sizeof ( scene ) );
				passage_open ( in, scene );

				break;

			}

			case command_kind::BESIDE: {

				int32_t asked [ 2 ] = { };

				stock::bytes_copy ( asked, bytes, sizeof ( asked ) );
				beside_open ( in, asked [ 0 ], asked [ 1 ] );

				break;

			}

			case command_kind::SHUT: {

				uint64_t scene = 0;

				stock::bytes_copy ( &scene, bytes, sizeof ( scene ) );
				beside_shut ( in, scene );

				break;

			}

			case command_kind::DESTROY:

				hierarchy_destroy_tree ( in, target );

				break;

			case command_kind::BELONG:

				beside_mark ( in, target, beside_of ( in, commands_made ( created [ at.list ], one.other ) ) );

				break;

			case command_kind::ATTACH: {

				entity parent = commands_made ( created [ at.list ], one.other );

				if ( parent.valid ( ) || !one.other.valid ( ) )
					transforms_attach ( in, target, parent, one.stay );

				break;

			}

			case command_kind::ADD:
			case command_kind::SET: {

				uint8_t* place = one.kind == command_kind::ADD ? world_add ( in, target, one.type ) : world_write ( in, target, one.type );
				const type_record* record = types_at ( in.types, one.type );

				if ( place && bytes && record && one.data_size == record->size )
					stock::bytes_copy ( place, bytes, one.data_size );

				break;

			}

			case command_kind::REMOVE:

				world_remove ( in, target, one.type );

				break;

			case command_kind::FILL:

				commands_fill_apply ( in, target, one, bytes );

				break;

			case command_kind::EMIT:

				if ( target.valid ( ) || !one.target.valid ( ) )
					events_post_later ( in, one.type, bytes, one.data_size, one.ticks, target );

				break;

			case command_kind::FORGET:

				if ( target.valid ( ) || !one.target.valid ( ) )
					events_forget ( in, one.type, target );

				break;

		}

	}

	for ( int32_t l = 0; l < count; l++ )
		commands_clear ( *lists [ l ] );

	if ( made )
		*made = stock::move ( created [ 0 ] );

}

void world::commands_join ( command_list& into, command_list& from ) {

	int32_t data = into.data.count ( );
	int32_t types = into.types.count ( );

	for ( const command& one : from.commands ) {

		command moved = one;

		moved.data_from += data;
		moved.types_from += types;
		moved.sequence = into.commands.count ( );

		if ( commands_fresh ( moved.target ) )
			moved.target.index += into.fresh;

		if ( commands_fresh ( moved.other ) )
			moved.other.index += into.fresh;

		into.commands.push ( moved );

	}

	into.data.add ( from.data.data ( ), from.data.count ( ) );
	into.types.add ( from.types.data ( ), from.types.count ( ) );
	into.fresh += from.fresh;
	commands_clear ( from );

}

void world::commands_clear ( command_list& list ) {

	list.commands.clear ( );
	list.data.clear ( );
	list.types.clear ( );
	list.fresh = 0;
	list.system = 0;
	list.chunk = 0;
	list.row = 0;

}