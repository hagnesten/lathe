#include "world/rosters/rosters.h"
#include "world/binary/binary.h"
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

void world::rosters_mark ( roster& of ) {

	of.marks.clear ( );

	for ( int32_t i = 0; i < of.keys.count ( ); i++ ) {

		uint32_t key = lathe::event_key ( of.keys [ i ].get ( ) );

		if ( !of.marks.find ( key ) )
			of.marks.set ( key, i );

	}

}

int32_t world::rosters_marked ( const world& in, uint32_t key, int32_t& type ) {

	int32_t best = -1;
	int32_t index = -1;

	for ( int32_t i = 0; i < in.roster_places.count ( ); i++ ) {

		int32_t place = in.roster_places [ i ];

		if ( place < 0 || ( best >= 0 && !( in.rosters [ place ]->type < in.rosters [ best ]->type ) ) )
			continue;

		const int32_t* found = in.rosters [ place ]->marks.find ( key );

		if ( !found )
			continue;

		best = place;
		index = *found;
		type = i;

	}

	return index;

}

bool world::rosters_read ( const world& in, int32_t type, int32_t index, const stock::text& path, lathe::row_value& out ) {

	const roster* found = rosters_at ( in, type );

	if ( !found || index < 0 || index >= found->count )
		return false;

	const uint8_t* at = found->first + static_cast < int64_t > ( index ) * found->size;
	const type_record* record = &in.types.types [ type ];
	const field_record* field = nullptr;
	bool many = false;
	int32_t from = 0;

	while ( from <= path.size ( ) ) {

		int32_t end = from;
		int32_t place = 0;

		while ( end < path.size ( ) && path.get ( ) [ end ] != '.' )
			end++;

		stock::text part = path.part ( from, end - from );

		from = end + 1;

		if ( many ) {

			for ( int32_t i = 0; i < part.size ( ); i++ )
				place = part.get ( ) [ i ] >= '0' && part.get ( ) [ i ] <= '9' && place < 100000 ? place * 10 + ( part.get ( ) [ i ] - '0' ) : field->count;

			if ( part.empty ( ) || place >= field->count )
				return false;

			at += static_cast < int64_t > ( place ) * ( field->kind == field_kind::RECORD ? in.types.types [ field->record ].size : field_size ( field->kind ) );
			record = field->kind == field_kind::RECORD ? &in.types.types [ field->record ] : nullptr;
			many = false;

			continue;

		}

		if ( !record )
			return false;

		field = nullptr;

		for ( const field_record& one : record->fields )
			field = one.name == part ? &one : field;

		if ( !field )
			return false;

		at += field->offset;
		many = field->count > 1;
		record = !many && field->kind == field_kind::RECORD ? &in.types.types [ field->record ] : nullptr;

	}

	if ( !field || many || field->kind == field_kind::RECORD )
		return false;

	out = lathe::row_value ( );

	if ( field->kind == field_kind::LABEL ) {

		const char* words = nullptr;

		stock::bytes_copy ( &words, at, sizeof ( words ) );
		out.words = words ? words : "";

		return true;

	}

	if ( field->kind == field_kind::ASSET ) {

		stock::bytes_copy ( &out.file.key, at, 8 );

		return true;

	}

	out.number = binary_number ( at, field->kind );

	if ( out.number >= 0.0 && out.number < static_cast < double > ( field->names.count ( ) ) )
		out.words = field->names [ static_cast < int32_t > ( out.number ) ].get ( );

	return true;

}