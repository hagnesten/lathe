#include "world/rosters/rosters.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

world::roster::~roster ( ) {

	stock::release ( block );

}

bool world::rosters_make ( const type_record& record, int32_t count, roster& out ) {

	int64_t bytes = static_cast < int64_t > ( record.size ) * count;

	out.type = record.name;
	out.path = record.roster;
	out.layout = record.layout_hash;
	out.size = record.size;
	out.count = 0;

	if ( bytes <= 0 )
		return true;

	out.block = stock::allocate_zeroed ( bytes + record.align, stock::memory_tag::WORLD );

	if ( !out.block )
		return false;

	uint64_t from = reinterpret_cast < uint64_t > ( out.block );
	uint64_t align = static_cast < uint64_t > ( record.align );

	out.first = static_cast < uint8_t* > ( out.block ) + ( ( from + align - 1 ) / align * align - from );
	out.count = count;

	for ( int32_t i = 0; i < count && record.defaults.count ( ) == record.size; i++ )
		stock::bytes_copy ( out.first + static_cast < int64_t > ( i ) * record.size, record.defaults.data ( ), record.size );

	return true;

}

void world::rosters_put ( world& into, roster* one ) {

	int32_t place = into.rosters.count ( );

	for ( int32_t i = 0; i < into.rosters.count ( ); i++ )
		if ( into.rosters [ i ]->type == one->type )
			place = i;

	one->holders.add ( 1 );

	if ( place == into.rosters.count ( ) ) {

		into.rosters.push ( one );

	} else {

		roster* before = into.rosters [ place ];

		into.rosters [ place ] = one;

		if ( before->holders.subtract ( 1 ) == 0 )
			stock::destroy ( before );

	}

	rosters_link ( into, types_find ( into.types, one->type.get ( ) ) );

}

void world::rosters_link ( world& into, int32_t type ) {

	const type_record* record = types_at ( into.types, type );

	if ( !record || record->role != type_role::ROW )
		return;

	while ( into.roster_places.count ( ) <= type )
		into.roster_places.push ( -1 );

	into.roster_places [ type ] = -1;

	for ( int32_t i = 0; i < into.rosters.count ( ); i++ )
		if ( into.rosters [ i ]->type == record->name && into.rosters [ i ]->layout == record->layout_hash )
			into.roster_places [ type ] = i;

}

void world::rosters_drop ( world& of ) {

	for ( roster* one : of.rosters )
		if ( one->holders.subtract ( 1 ) == 0 )
			stock::destroy ( one );

	of.rosters.clear ( );
	of.roster_places.clear ( );

}

void world::rosters_share ( const world& from, world& into ) {

	for ( roster* one : from.rosters )
		rosters_put ( into, one );

}

const world::roster* world::rosters_at ( const world& in, int32_t type ) {

	int32_t place = type >= 0 && type < in.roster_places.count ( ) ? in.roster_places [ type ] : -1;

	return place >= 0 ? in.rosters [ place ] : nullptr;

}

int32_t world::rosters_find ( const roster& of, const char* key ) {

	const int32_t* found = key ? of.places.find ( stock::text ( key ) ) : nullptr;

	return found ? *found : -1;

}

int32_t world::rosters_held ( const roster& of, const stock::text& path ) {

	const char* ending = ".json";
	int32_t around = of.path.size ( ) + 5;

	if ( !of.path.ends ( "/" ) || !path.starts ( of.path.get ( ) ) || !path.ends ( ending ) || path.size ( ) <= around )
		return -1;

	return rosters_find ( of, path.part ( of.path.size ( ), path.size ( ) - around ).get ( ) );

}