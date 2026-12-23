#include "code/compile/front/pragmas/pragmas.h"

void code::pragmas_layers ( expander& into, const piece& at, const piece* words, int32_t count, bool packs ) {

	expand_layers& layers = packs ? into.packing : into.hiding;
	int32_t plain = packs ? 0 : PRAGMAS_HIDE_OVERRIDDEN;
	expand_pack now;
	bool push = false;
	bool pop = false;

	now.value = plain;

	if ( !layers.changes.empty ( ) )
		now = layers.changes.back ( );

	int32_t before = now.value;

	if ( count == 2 )
		now.value = plain;

	for ( int32_t i = 1; i < count - 1; i += 2 ) {

		const piece& one = words [ i ];
		int32_t value = pragmas_value ( one, packs );

		if ( piece_is ( one, "push" ) ) {

			push = true;

		} else if ( piece_is ( one, "pop" ) ) {

			pop = true;

			int32_t name = i + 2 < count - 1 && words [ i + 2 ].kind == token_kind::NAME ? words [ i + 2 ].name : -1;
			int32_t found = layers.pushed.count ( ) - 1;

			while ( name >= 0 && found >= 0 && layers.pushed [ found ].name != name )
				found--;

			if ( found >= 0 ) {

				now.value = layers.pushed [ found ].value;
				layers.pushed.resize ( found );

			} else {

				expand_warning ( into, at, stock::writer ( ).add ( packs ? "#pragma pack ( pop ) with nothing pushed" : "#pragma vtordisp ( pop ) with nothing pushed" ) );

			}

		} else if ( value >= 0 ) {

			now.value = value;

		} else if ( one.kind == token_kind::NUMBER ) {

			expand_problem ( into, one, packs ? "#pragma pack takes 1, 2, 4, 8 or 16" : "#pragma vtordisp takes 0, 1, 2, on or off" );

			return;

		} else if ( push && one.kind == token_kind::NAME ) {

			now.name = one.name;

		} else if ( !pop ) {

			return;

		}

	}

	if ( push ) {

		expand_pack& kept = layers.pushed.emplace ( );

		kept.name = now.name;
		kept.value = before;

	}

	now.at = into.out.count ( );
	now.name = -1;
	layers.changes.push ( now );

}

int32_t code::pragmas_value ( const piece& one, bool packs ) {

	if ( !packs && piece_is ( one, "off" ) )
		return PRAGMAS_HIDE_NEVER;

	if ( !packs && piece_is ( one, "on" ) )
		return PRAGMAS_HIDE_OVERRIDDEN;

	if ( one.kind != token_kind::NUMBER )
		return -1;

	if ( packs && one.size == 2 && one.letters [ 0 ] == '1' && one.letters [ 1 ] == '6' )
		return 16;

	int32_t value = one.size == 1 ? one.letters [ 0 ] - '0' : -1;

	if ( packs )
		return value == 1 || value == 2 || value == 4 || value == 8 ? value : -1;

	return value <= PRAGMAS_HIDE_ALWAYS ? value : -1;

}

int32_t code::pragmas_at ( const expand_layers& layers, int32_t token, int32_t plain ) {

	int32_t found = plain;

	for ( const expand_pack& one : layers.changes )
		if ( one.at <= token )
			found = one.value;

	return found;

}