#include "code/compile/front/reached/reached.h"
#include "code/compile/front/scopes/scopes.h"

int32_t code::reached_common ( const translation& t, int32_t from, int32_t scope ) {

	for ( int32_t walk = from; walk >= 0; walk = t.scopes [ walk ].parent )
		for ( int32_t outer = t.scopes [ walk ].kind == scope_kind::NAMESPACE ? scope : -1; outer >= 0; outer = t.scopes [ outer ].parent )
			if ( outer == walk )
				return walk;

	return ENTITIES_GLOBAL_SCOPE;

}

void code::reached_open ( const translation& t, int32_t from, int32_t scope, stock::list < reached_space >& out ) {

	for ( const reached_space& known : out )
		if ( known.scope == scope )
			return;

	out.push ( { scope, reached_common ( t, from, scope ) } );

	for ( int32_t used : t.scopes [ scope ].used )
		reached_open ( t, from, used, out );

}

void code::reached_inside ( const translation& t, int32_t scope, int32_t name, stock::list < int32_t >& passed, stock::list < int32_t >& out ) {

	if ( passed.has ( scope ) )
		return;

	passed.push ( scope );

	int32_t before = out.count ( );
	int32_t own = scopes_visible ( t, scopes_head ( t, scope, name ) );

	if ( own >= 0 )
		out.push ( own );

	for ( int32_t used : t.scopes [ scope ].used )
		if ( t.scopes [ used ].inline_namespace )
			reached_inside ( t, used, name, passed, out );

	if ( out.count ( ) > before )
		return;

	for ( int32_t used : t.scopes [ scope ].used )
		reached_inside ( t, used, name, passed, out );

}

void code::reached_around ( const translation& t, int32_t from, int32_t name, stock::list < int32_t >& out ) {

	stock::list < reached_space > spaces;

	for ( int32_t walk = from; walk >= 0; walk = t.scopes [ walk ].parent )
		if ( t.scopes [ walk ].kind != scope_kind::RECORD )
			for ( int32_t used : t.scopes [ walk ].used )
				reached_open ( t, walk, used, spaces );

	for ( int32_t walk = spaces.empty ( ) ? -1 : from; walk >= 0 && out.empty ( ); walk = t.scopes [ walk ].parent ) {

		int32_t own = t.scopes [ walk ].kind == scope_kind::RECORD ? -1 : scopes_visible ( t, scopes_head ( t, walk, name ) );

		if ( own >= 0 )
			out.push ( own );

		for ( const reached_space& one : spaces ) {

			int32_t head = one.seen_from == walk ? scopes_visible ( t, scopes_head ( t, one.scope, name ) ) : -1;

			if ( head >= 0 )
				out.push ( head );

		}

	}

}

stock::list < int32_t > code::reached_heads ( const translation& t, const operand& overloads ) {

	stock::list < int32_t > heads;
	stock::list < int32_t > passed;

	if ( overloads.symbol < 0 )
		return heads;

	const symbol& first = t.symbols [ overloads.symbol ];

	if ( overloads.seat >= 0 && first.scope >= 0 && t.scopes [ first.scope ].kind == scope_kind::NAMESPACE ) {

		if ( overloads.condition )
			reached_inside ( t, overloads.seat, first.name, passed, heads );
		else
			reached_around ( t, overloads.seat, first.name, heads );

	}

	if ( heads.empty ( ) )
		heads.push ( overloads.symbol );

	return heads;

}