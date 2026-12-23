#include "world/resources/resources.h"

uint8_t* world::resource_add ( world& in, int32_t type ) {

	world_resource* found = resource_find ( in, type );

	if ( found )
		return resource_write ( in, type );

	const type_record* record = types_at ( in.types, type );

	if ( !record || record->role != type_role::RESOURCE || record->size <= 0 )
		return nullptr;

	world_resource made;

	made.type = type;
	made.bytes = record->defaults;
	made.written = in.tick;
	in.resources.push ( stock::move ( made ) );
	in.resource_index.set ( type, in.resources.count ( ) - 1 );

	return in.resources.back ( ).bytes.data ( );

}

world::world_resource* world::resource_find ( world& in, int32_t type ) {

	int32_t* at = in.resource_index.find ( type );

	return at ? &in.resources [ *at ] : nullptr;

}

const world::world_resource* world::resource_find ( const world& in, int32_t type ) {

	const int32_t* at = in.resource_index.find ( type );

	return at ? &in.resources [ *at ] : nullptr;

}

const uint8_t* world::resource_read ( const world& in, int32_t type ) {

	const world_resource* found = resource_find ( in, type );

	return found ? found->bytes.data ( ) : nullptr;

}

uint8_t* world::resource_write ( world& in, int32_t type ) {

	world_resource* found = resource_find ( in, type );

	if ( !found )
		return nullptr;

	found->written = in.tick;

	return found->bytes.data ( );

}

void world::resources_replace ( world& into, const stock::list < world_resource >& from ) {

	stock::list < world_resource > made;

	if ( const world_resource* own = resource_find ( into, into.types.cursor ) )
		made.push ( *own );

	for ( const world_resource& one : from )
		if ( one.type != into.types.cursor )
			made.push ( one );

	into.resources = stock::move ( made );
	into.resource_index.clear ( );

	for ( int32_t i = 0; i < into.resources.count ( ); i++ )
		into.resource_index.set ( into.resources [ i ].type, i );

}