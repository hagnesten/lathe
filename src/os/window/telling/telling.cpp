#include "os/window/telling/telling.h"
#include "os/windows/telling/telling.h"
#include "stock/memory/allocator/allocator.h"

#if !defined ( _WIN32 )

void os::telling_focus_moved ( telling_desk* desk, uint64_t id ) {

}

void os::telling_shape_changed ( telling_desk* desk ) {

}

void os::telling_leave ( telling_desk* desk ) {

}

#endif

os::telling_desk* os::telling_open ( void* window ) {

	telling_desk* made = stock::create < telling_desk > ( );

	if ( !made )
		return nullptr;

	made->window = window;
	made->holds.store ( 1 );

	return made;

}

void os::telling_close ( telling_desk*& desk ) {

	if ( !desk )
		return;

	desk->guard.lock ( );
	desk->window = nullptr;
	desk->tree.clear ( );
	desk->acts.clear ( );
	desk->guard.unlock ( );
	telling_drop ( desk );
	desk = nullptr;

}

void os::telling_hold ( telling_desk* desk ) {

	desk->holds.add ( 1 );

}

void os::telling_drop ( telling_desk* desk ) {

	if ( desk->holds.subtract ( 1 ) == 0 )
		stock::destroy ( desk );

}

bool os::telling_wanted ( const telling_desk* desk ) {

	return desk && desk->asked.load ( ) != 0;

}

void os::telling_set ( telling_desk* desk, const stock::list < told >& tree ) {

	uint64_t focus = 0;

	if ( !desk )
		return;

	for ( const told& one : tree )
		if ( one.focused )
			focus = one.id;

	desk->guard.lock ( );

	bool moved = focus != desk->focus && focus != 0;
	bool shaped = tree.count ( ) != desk->tree.count ( );

	for ( int32_t i = 0; i < tree.count ( ) && !shaped; i++ )
		shaped = tree [ i ].id != desk->tree [ i ].id || tree [ i ].parent != desk->tree [ i ].parent;

	desk->tree = tree;
	desk->focus = focus;
	desk->guard.unlock ( );

	if ( shaped && telling_wanted ( desk ) )
		telling_shape_changed ( desk );

	if ( moved && telling_wanted ( desk ) )
		telling_focus_moved ( desk, focus );

}

bool os::telling_find ( telling_desk* desk, uint64_t id, told& out, int32_t& at ) {

	at = TELLING_NONE;
	desk->guard.lock ( );

	for ( int32_t i = 0; i < desk->tree.count ( ) && at == TELLING_NONE; i++ )
		if ( desk->tree [ i ].id == id )
			at = i;

	if ( at != TELLING_NONE )
		out = desk->tree [ at ];

	desk->guard.unlock ( );

	return at != TELLING_NONE;

}

bool os::telling_step ( telling_desk* desk, uint64_t from, int32_t way, uint64_t& out ) {

	int32_t at = TELLING_NONE;
	int32_t found = TELLING_NONE;

	out = 0;
	desk->guard.lock ( );

	const stock::list < told >& tree = desk->tree;

	for ( int32_t i = 0; i < tree.count ( ) && from != 0; i++ )
		if ( tree [ i ].id == from )
			at = i;

	bool known = from == 0 || at != TELLING_NONE;

	if ( known && way == TELLING_PARENT && at != TELLING_NONE )
		found = tree [ at ].parent;

	int32_t parent = way == TELLING_FIRST || way == TELLING_LAST ? at : at != TELLING_NONE ? tree [ at ].parent : TELLING_NONE;

	for ( int32_t i = 0; i < tree.count ( ) && known && way != TELLING_PARENT; i++ ) {

		if ( tree [ i ].parent != parent )
			continue;

		bool first = way == TELLING_FIRST && found == TELLING_NONE;
		bool next = way == TELLING_NEXT && i > at && found == TELLING_NONE;
		bool before = way == TELLING_BEFORE && i < at;

		if ( first || next || before || way == TELLING_LAST )
			found = i;

	}

	if ( found != TELLING_NONE )
		out = tree [ found ].id;

	desk->guard.unlock ( );

	return known;

}

uint64_t os::telling_hit ( telling_desk* desk, float x, float y ) {

	uint64_t found = 0;

	desk->guard.lock ( );

	for ( const told& one : desk->tree )
		if ( x >= one.x && y >= one.y && x < one.x + one.width && y < one.y + one.height )
			found = one.id;

	desk->guard.unlock ( );

	return found;

}

bool os::telling_ask ( telling_desk* desk, const told_act& act ) {

	desk->guard.lock ( );

	bool fits = desk->window && desk->acts.count ( ) < TELLING_ACTS_MOST;

	if ( fits )
		desk->acts.push ( act );

	desk->guard.unlock ( );

	return fits;

}

bool os::telling_take ( telling_desk* desk, told_act& out ) {

	if ( !desk )
		return false;

	desk->guard.lock ( );

	bool some = !desk->acts.empty ( );

	if ( some ) {

		out = desk->acts [ 0 ];
		desk->acts.remove ( 0 );

	}

	desk->guard.unlock ( );

	return some;

}