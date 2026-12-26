#include "world/types/types.h"
#include "world/layouts/listing/listing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"

int32_t world::field_size ( field_kind kind ) {

	switch ( kind ) {

		case field_kind::BOOLEAN:
		case field_kind::INT8:
		case field_kind::UINT8:
			return 1;

		case field_kind::INT16:
		case field_kind::UINT16:
			return 2;

		case field_kind::INT32:
		case field_kind::UINT32:
		case field_kind::FLOAT32:
		case field_kind::ENUM:
			return 4;

		case field_kind::INT64:
		case field_kind::UINT64:
		case field_kind::FLOAT64:
		case field_kind::ENTITY:
		case field_kind::TEXT:
		case field_kind::BUFFER:
		case field_kind::ASSET:
		case field_kind::LABEL:
			return 8;

		case field_kind::RECORD:
			return 0;

	}

	return 0;

}

int32_t world::field_align ( const type_registry& registry, const field_record& field ) {

	if ( field.kind == field_kind::ENTITY || field.kind == field_kind::TEXT || field.kind == field_kind::BUFFER )
		return 4;

	if ( field.kind != field_kind::RECORD )
		return field_size ( field.kind );

	const type_record* nested = types_at ( registry, field.record );

	return nested ? nested->align : 1;

}

int32_t world::field_bytes ( const type_registry& registry, const field_record& field ) {

	if ( field.kind != field_kind::RECORD )
		return field_size ( field.kind ) * field.count;

	const type_record* nested = types_at ( registry, field.record );

	return nested ? nested->size * field.count : 0;

}

const char* world::field_kind_name ( field_kind kind ) {

	const char* names [ 18 ] = { "boolean", "int8", "int16", "int32", "int64", "uint8", "uint16", "uint32", "uint64", "float32", "float64", "entity", "text", "buffer", "asset", "enum", "record", "label" };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < 18 ? names [ at ] : "unknown";

}

const char* world::type_role_name ( type_role role ) {

	const char* names [ 6 ] = { "component", "tag", "resource", "event", "value", "row" };
	int32_t at = static_cast < int32_t > ( role );

	return at >= 0 && at < 6 ? names [ at ] : "unknown";

}

bool world::types_add ( type_registry& registry, type_record record, int32_t& id, stock::text& why ) {

	id = TYPES_NONE;

	if ( !types_check ( registry, record, why ) )
		return false;

	types_ranges ( registry, record );
	record.layout_hash = types_layout_hash ( registry, record );
	record.holds_handles = false;

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( registry, field.record ) : nullptr;

		if ( field.kind == field_kind::TEXT || field.kind == field_kind::BUFFER || ( nested && nested->holds_handles ) )
			record.holds_handles = true;

	}

	if ( record.defaults.empty ( ) && record.size > 0 ) {

		record.defaults.fill ( record.size, 0 );

		for ( const field_record& field : record.fields ) {

			const type_record* nested = field.kind == field_kind::RECORD ? types_at ( registry, field.record ) : nullptr;

			for ( int32_t i = 0; nested && i < field.count; i++ )
				for ( int32_t b = 0; b < nested->size; b++ )
					record.defaults [ field.offset + i * nested->size + b ] = nested->defaults [ b ];

		}

	}

	stock::text name = record.name;

	registry.types.push ( stock::move ( record ) );
	id = registry.types.count ( ) - 1;
	registry.names.set ( name, id );

	return true;

}

bool world::types_check ( const type_registry& registry, const type_record& record, stock::text& why ) {

	stock::writer problem;

	auto fail = [ & ] ( const char* what ) {

		problem.add ( record.name.empty ( ) ? "a type" : record.name.get ( ) ).add ( ": " ).add ( what );
		why = stock::text ( problem.get ( ) );

		return false;

	};

	if ( record.name.empty ( ) )
		return fail ( "has no name" );

	if ( registry.names.has ( record.name ) )
		return fail ( "is already registered" );

	if ( record.align < 1 || record.align > TYPES_ALIGN_MOST || ( record.align & ( record.align - 1 ) ) != 0 )
		return fail ( "has an alignment that is not a power of two up to 64" );

	if ( record.role == type_role::TAG ) {

		if ( record.size != 0 || !record.fields.empty ( ) )
			return fail ( "is a tag and must hold no data" );

		return true;

	}

	if ( record.size <= 0 || record.size > TYPES_SIZE_MOST )
		return fail ( "has a size outside 1 to 8192 bytes" );

	if ( record.size % record.align != 0 )
		return fail ( "has a size that is not a multiple of its alignment" );

	if ( !record.defaults.empty ( ) && record.defaults.count ( ) != record.size )
		return fail ( "has defaults of another size than the type" );

	for ( int32_t i = 0; i < record.fields.count ( ); i++ ) {

		const field_record& field = record.fields [ i ];

		if ( field.name.empty ( ) )
			return fail ( "has a field with no name" );

		for ( int32_t j = 0; j < i; j++ )
			if ( record.fields [ j ].name == field.name )
				return fail ( "has two fields with one name" );

		if ( field.count < 1 )
			return fail ( "has a field with no elements" );

		if ( field.kind == field_kind::RECORD ) {

			const type_record* nested = types_at ( registry, field.record );

			if ( !nested || nested->size <= 0 )
				return fail ( "has a field of a type that is not registered or holds no data" );

		}

		int32_t align = field_align ( registry, field );
		int32_t bytes = field_bytes ( registry, field );

		if ( align > record.align )
			return fail ( "has a field aligned more strictly than the type" );

		if ( field.offset < 0 || field.offset % align != 0 || field.offset + bytes > record.size )
			return fail ( "has a field outside the type or out of alignment" );

		for ( int32_t j = 0; j < i; j++ ) {

			const field_record& other = record.fields [ j ];
			int32_t other_bytes = field_bytes ( registry, other );

			if ( field.offset < other.offset + other_bytes && other.offset < field.offset + bytes )
				return fail ( "has fields that overlap" );

		}

	}

	return true;

}

void world::types_ranges ( const type_registry& registry, type_record& record ) {

	stock::list < type_range > found;

	for ( const field_record& field : record.fields ) {

		if ( field.kind != field_kind::RECORD ) {

			types_add_range ( found, field.offset, field_bytes ( registry, field ) );

			continue;

		}

		const type_record* nested = types_at ( registry, field.record );

		for ( int32_t i = 0; nested && i < field.count; i++ )
			for ( const type_range& inner : nested->ranges )
				types_add_range ( found, field.offset + i * nested->size + inner.from, inner.size );

	}

	stock::sort_stable ( found, [ ] ( const type_range& a, const type_range& b ) {

		return a.from < b.from;

	} );

	record.ranges.clear ( );

	for ( const type_range& one : found ) {

		if ( !record.ranges.empty ( ) && record.ranges.back ( ).from + record.ranges.back ( ).size >= one.from ) {

			type_range& last = record.ranges.back ( );

			last.size = stock::max ( last.from + last.size, one.from + one.size ) - last.from;

			continue;

		}

		record.ranges.push ( one );

	}

}

void world::types_add_range ( stock::list < type_range >& ranges, int32_t from, int32_t size ) {

	if ( size > 0 )
		ranges.push ( type_range { from, size } );

}

uint64_t world::types_layout_hash ( const type_registry& registry, const type_record& record ) {

	stock::writer facts;

	facts.number ( record.size ).letter ( ':' ).number ( record.align ).letter ( '|' );

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( registry, field.record ) : nullptr;

		facts.add ( field.name ).letter ( ':' ).add ( field_kind_name ( field.kind ) ).letter ( ':' ).number ( field.offset ).letter ( ':' ).number ( field.count );

		if ( nested )
			facts.letter ( ':' ).hex ( nested->layout_hash, 16 );

		if ( field.kind == field_kind::BUFFER && field.item != field_kind::BUFFER )
			facts.letter ( field.keyed ? '%' : '*' ).add ( field_kind_name ( field.item ) );

		if ( const type_record* item = field.kind == field_kind::BUFFER ? types_at ( registry, field.item_record ) : nullptr )
			facts.letter ( ':' ).hex ( item->layout_hash, 16 );

		facts.letter ( ';' );

	}

	return stock::hash_bytes ( facts.get ( ), facts.size ( ) );

}

int32_t world::types_find ( const type_registry& registry, const char* name ) {

	if ( !name )
		return TYPES_NONE;

	const int32_t* found = registry.names.find ( stock::text ( name ) );

	return found ? *found : TYPES_NONE;

}

int32_t world::types_known ( const type_registry& registry, const char* name ) {

	int32_t found = types_find ( registry, name );

	for ( int32_t i = registry.builtin; i < registry.types.count ( ) && found == TYPES_NONE; i++ )
		if ( !registry.types [ i ].was.empty ( ) && registry.types [ i ].was == name )
			found = i;

	return found;

}

const world::field_record* world::types_field ( const type_record& record, const char* name ) {

	for ( const field_record& one : record.fields )
		if ( one.name == name )
			return &one;

	for ( const field_record& one : record.fields )
		if ( !one.was.empty ( ) && one.was == name )
			return &one;

	return nullptr;

}

const world::type_record* world::types_at ( const type_registry& registry, int32_t id ) {

	return id >= 0 && id < registry.types.count ( ) ? &registry.types [ id ] : nullptr;

}

const world::field_record* world::types_field ( const type_registry& registry, int32_t type, const stock::text& name, field_record& part ) {

	const type_record* record = types_at ( registry, type );
	int32_t dot = name.find ( "." );
	stock::text head = dot > 0 ? name.part ( 0, dot ) : name;
	const field_record* found = record ? types_field ( *record, head.get ( ) ) : nullptr;
	int32_t at = 0;

	if ( !found || dot < 0 )
		return found;

	if ( dot + 1 >= name.size ( ) )
		return nullptr;

	for ( int32_t i = dot + 1; i < name.size ( ); i++ ) {

		if ( name [ i ] < '0' || name [ i ] > '9' )
			return nullptr;

		at = at * 10 + name [ i ] - '0';

		if ( at >= found->count )
			return nullptr;

	}

	if ( found->count < 2 )
		return nullptr;

	part = types_part ( registry, *found, at );

	return &part;

}

const world::field_record* world::types_listed ( const type_registry& registry, int32_t type, const stock::text& name, int32_t& slot, field_record& item ) {

	const type_record* record = types_at ( registry, type );
	int32_t dot = name.find ( "." );
	const field_record* found = record && dot > 0 ? types_field ( *record, name.part ( 0, dot ).get ( ) ) : nullptr;
	int64_t at = -1;

	if ( !found || !field_lists ( *found ) )
		return nullptr;

	int32_t stop = dot + 1;

	while ( stop < name.size ( ) && name [ stop ] >= '0' && name [ stop ] <= '9' )
		stop++;

	int32_t size = field_item_size ( registry, *found );

	if ( ( stop < name.size ( ) && name [ stop ] != '.' ) || size <= 0 || !stock::scan_number ( name.get ( ) + dot + 1, stop - dot - 1, at ).fine || at > LATHE_INT32_MOST / size )
		return nullptr;

	slot = static_cast < int32_t > ( at );
	item = field_items ( registry, *found, size );

	int32_t base = slot * size;

	while ( stop < name.size ( ) ) {

		int32_t from = stop + 1;
		const type_record* nested = item.kind == field_kind::RECORD && item.count == 1 ? types_at ( registry, item.record ) : nullptr;

		stop = from;

		while ( stop < name.size ( ) && name [ stop ] != '.' )
			stop++;

		const field_record* member = nested ? types_field ( *nested, name.part ( from, stop - from ).get ( ) ) : nullptr;

		if ( !member )
			return nullptr;

		base += member->offset;
		item = *member;

	}

	item.name = name;
	item.offset = base;

	return found;

}

const world::field_record* world::types_listed ( const type_registry& registry, int32_t type, const stock::text& name, int32_t& slot ) {

	field_record item;

	return types_listed ( registry, type, name, slot, item );

}

world::field_record world::types_part ( const type_registry& registry, const field_record& field, int32_t at ) {

	field_record part = field;

	part.name = stock::writer ( ).add ( field.name ).letter ( '.' ).number ( at ).take ( );
	part.count = 1;
	part.offset = field.offset + at * ( field_bytes ( registry, field ) / field.count );

	return part;

}

void world::types_builtin ( type_registry& registry ) {

	for ( int32_t i = 0; i < listing_count; i++ )
		types_add_row ( registry, listing_rows [ i ] );

	registry.builtin = registry.types.count ( );

}
void world::types_add_row ( type_registry& registry, const type_row& row ) {

	type_record record;
	stock::text why;

	record.name = stock::text ( row.name );
	record.size = row.size;
	record.align = row.align;
	record.role = row.options.role;
	record.clock = row.options.clock;
	record.replicated = row.options.replicated;
	record.waits = row.options.waits;
	record.flow = row.options.flow;
	record.defaults.fill ( row.size, 0 );

	for ( int32_t i = 0; i < row.count; i++ ) {

		const field_row& field = row.fields [ i ];

		if ( field.options.spare )
			continue;

		field_record made = field_make ( field.name, field.shape.kind, field.offset, field.shape.count, field.shape.record ? registry.*field.shape.record : TYPES_NONE );

		made.item = field.shape.item;
		made.item_record = field.shape.item_record ? registry.*field.shape.item_record : TYPES_NONE;
		made.color = field.options.color;
		made.asset = field.options.asset;
		made.layers = field.options.layers;
		made.replicate = field.options.replicate;
		made.step = field.options.step;
		made.least = field.options.least;
		made.most = field.options.most;
		made.tip = stock::text ( field.options.tip );
		made.shown_for = field.options.shown_for;
		made.hidden = field.options.hidden;
		made.boxes = field.options.boxes;

		for ( int32_t n = 0; n < field.options.names.count; n++ )
			made.names.push ( stock::text ( field.options.names.words [ n ] ) );

		stock::bytes_copy ( record.defaults.data ( ) + field.offset, static_cast < const uint8_t* > ( row.fresh ) + field.offset, field.size );
		record.fields.push ( stock::move ( made ) );

	}

	types_add ( registry, stock::move ( record ), registry.*row.slot, why );

}
void world::types_put_float ( stock::list < uint8_t >& bytes, int32_t offset, float value ) {

	const uint8_t* from = reinterpret_cast < const uint8_t* > ( &value );

	for ( int32_t i = 0; i < 4; i++ )
		bytes [ offset + i ] = from [ i ];

}

bool world::field_lists ( const field_record& field ) {

	return field.kind == field_kind::BUFFER && field.count == 1 && field.item != field_kind::BUFFER && field.item != field_kind::UINT8 && field.item != field_kind::UINT16;

}

int32_t world::field_item_size ( const type_registry& registry, const field_record& field ) {

	const type_record* nested = field.item == field_kind::RECORD ? types_at ( registry, field.item_record ) : nullptr;

	return field.kind != field_kind::BUFFER || field.item == field_kind::BUFFER ? 0 : nested ? nested->size : field_size ( field.item );

}

world::field_record world::field_items ( const type_registry& registry, const field_record& field, int32_t bytes ) {

	field_record made;
	int32_t size = field_lists ( field ) ? field_item_size ( registry, field ) : 0;

	made.kind = field.item;
	made.record = field.item_record;
	made.count = size > 0 ? bytes / size : 0;

	return made;

}

world::field_record world::field_make ( const char* name, field_kind kind, int32_t offset, int32_t count, int32_t record ) {

	field_record made;

	made.name = stock::text ( name );
	made.kind = kind;
	made.offset = offset;
	made.count = count;
	made.record = record;

	return made;

}

int32_t world::field_names_asset ( const char* name ) {

	stock::text named ( name ? name : "" );
	const char* words [ 10 ] = { "picture", "model", "sound", "font", "map", "color_table", "material", "profile", "take", "film" };
	const int32_t kinds [ 10 ] = { TYPES_ASSET_PICTURE, TYPES_ASSET_MODEL, TYPES_ASSET_SOUND, TYPES_ASSET_FONT, TYPES_ASSET_MAP, TYPES_ASSET_GRADE, TYPES_ASSET_MATERIAL, TYPES_ASSET_PROFILE, TYPES_ASSET_TAKE, TYPES_ASSET_FILM };

	for ( int32_t i = 0; i < 10; i++ ) {

		stock::text tail ( stock::writer ( ).letter ( '_' ).add ( words [ i ] ).get ( ) );

		if ( named == words [ i ] || named.ends ( tail.get ( ) ) )
			return kinds [ i ];

	}

	return TYPES_ASSET_NONE;

}

bool world::field_names_color ( const char* name ) {

	stock::text named ( name ? name : "" );

	return named == "color" || named.ends ( "_color" );

}