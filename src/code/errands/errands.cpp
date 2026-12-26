#include "code/errands/errands.h"
#include "stock/memory/allocator/allocator.h"

constinit code::errand_shelf code::errands_now;

bool code::errands_add ( const lathe::errand_info& info, const void* owner ) {

	bool parted = info.parts && info.part_count > 0;
	bool builds = info.build && parted;

	if ( !info.name || !info.name [ 0 ] || !info.title || !( info.run || builds || info.show || info.aims ) || info.input_count < 0 || ( info.input_count > 0 && !info.inputs ) )
		return false;

	if ( !errands_now.list )
		errands_now.list = stock::create < stock::list < errand > > ( stock::memory_tag::ASSETS );

	for ( const errand& one : *errands_now.list )
		if ( one.owner == owner && one.name == info.name )
			return true;

	errand made;

	made.name = stock::text ( info.name );
	made.title = stock::text ( info.title );
	made.tip = stock::text ( info.tip ? info.tip : "" );
	made.menu = stock::text ( info.menu ? info.menu : "" );
	made.keys = stock::text ( info.keys ? info.keys : "" );
	made.run = builds || info.show || info.aims ? nullptr : info.run;
	made.show = info.show;
	made.aims = info.aims;
	made.build = builds ? info.build : nullptr;
	made.owner = owner;

	for ( int32_t i = 0; parted && i < info.part_count; i++ )
		made.parts.push ( stock::text ( info.parts [ i ] ? info.parts [ i ] : "" ) );

	for ( int32_t i = 0; i < info.input_count; i++ ) {

		const lathe::errand_input& input = info.inputs [ i ];
		errand_ask& ask = made.asks.emplace ( );

		ask.name = stock::text ( input.name ? input.name : "" );
		ask.kind = input.kind;
		ask.fallback = stock::text ( input.fallback ? input.fallback : "" );
		ask.required = input.required;

	}

	errands_now.list->push ( stock::move ( made ) );
	errands_now.changes++;

	return true;

}

void code::errands_drop ( const void* owner ) {

	if ( !errands_now.list || !owner )
		return;

	for ( int32_t i = errands_now.list->count ( ) - 1; i >= 0; i-- ) {

		if ( ( *errands_now.list ) [ i ].owner != owner )
			continue;

		errands_now.list->remove ( i );
		errands_now.changes++;

	}

	if ( !errands_now.list->empty ( ) )
		return;

	stock::destroy ( errands_now.list );
	errands_now.list = nullptr;

}

const code::errand* code::errands_find ( const stock::text& name ) {

	for ( int32_t i = errands_count ( ) - 1; i >= 0; i-- )
		if ( ( *errands_now.list ) [ i ].name == name )
			return &( *errands_now.list ) [ i ];

	return nullptr;

}

int32_t code::errands_count ( ) {

	return errands_now.list ? errands_now.list->count ( ) : 0;

}

const code::errand* code::errands_at ( int32_t index ) {

	return index >= 0 && index < errands_count ( ) ? &( *errands_now.list ) [ index ] : nullptr;

}

int64_t code::errands_changes ( ) {

	return errands_now.changes;

}