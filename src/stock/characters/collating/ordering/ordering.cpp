#include "stock/characters/collating/ordering/ordering.h"
#include "stock/characters/collating/groups/groups.h"
#include "stock/characters/collating/weights/weights.h"
#include "stock/characters/composing/composing.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/strings/utf/utf.h"

uint32_t stock::collating_first ( uint32_t weight ) {

	return weight >> 15;

}

uint32_t stock::collating_second ( uint32_t weight ) {

	return ( weight >> 6 ) & 0x1FFu;

}

uint32_t stock::collating_third ( uint32_t weight ) {

	return ( weight >> 1 ) & 0x1Fu;

}

bool stock::collating_is_han ( uint32_t code, bool& common ) {

	bool kept = code == 0xFA0Eu || code == 0xFA0Fu || code == 0xFA11u || code == 0xFA13u || code == 0xFA14u || code == 0xFA1Fu || code == 0xFA21u || code == 0xFA23u || code == 0xFA24u || ( code >= 0xFA27u && code <= 0xFA29u );

	common = kept || ( code >= 0x4E00u && code <= 0x9FFFu );

	if ( common )
		return true;

	if ( code >= 0x3400u && code <= 0x4DBFu )
		return true;

	if ( code >= 0x20000u && code <= 0x2A6DFu )
		return true;

	if ( code >= 0x2A700u && code <= 0x2B739u )
		return true;

	if ( code >= 0x2B740u && code <= 0x2B81Du )
		return true;

	if ( code >= 0x2B820u && code <= 0x2CEA1u )
		return true;

	if ( code >= 0x2CEB0u && code <= 0x2EBE0u )
		return true;

	if ( code >= 0x2EBF0u && code <= 0x2EE5Du )
		return true;

	return ( code >= 0x30000u && code <= 0x3134Au ) || ( code >= 0x31350u && code <= 0x323AFu );

}

void stock::collating_unlisted ( uint32_t code, collating_found& out ) {

	bool assigned = character_kind_of ( code ) != character_kind::UNASSIGNED;
	bool common = false;
	uint32_t lead = 0xFBC0u + ( code >> 15 );
	uint32_t rest = code & 0x7FFFu;

	if ( collating_is_han ( code, common ) ) {

		lead = ( common ? 0xFB40u : 0xFB80u ) + ( code >> 15 );

	} else if ( assigned && ( ( code >= 0x17000u && code <= 0x18AFFu ) || ( code >= 0x18D00u && code <= 0x18D7Fu ) ) ) {

		lead = 0xFB00u;
		rest = code - 0x17000u;

	} else if ( assigned && code >= 0x1B170u && code <= 0x1B2FFu ) {

		lead = 0xFB01u;
		rest = code - 0x1B170u;

	} else if ( assigned && code >= 0x18B00u && code <= 0x18CFFu ) {

		lead = 0xFB02u;
		rest = code - 0x18B00u;

	}

	out.made [ 0 ] = lead << 15 | 0x20u << 6 | 0x2u << 1;
	out.made [ 1 ] = ( rest | 0x8000u ) << 15;
	out.weights = out.made;
	out.count = 2;

}

void stock::collating_single ( uint32_t code, collating_found& out ) {

	int32_t low = 0;
	int32_t high = COLLATING_RUNS - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t run = collating_runs [ middle * 2 ];
		uint32_t first = run & 0x1FFFFFu;
		uint32_t more = ( run >> 21 ) & 0x3FFu;

		if ( code < first ) {

			high = middle - 1;

		} else if ( code > first + more ) {

			low = middle + 1;

		} else {

			uint32_t step = run >> 31;

			out.made [ 0 ] = collating_runs [ middle * 2 + 1 ] + ( ( code - first ) * step << 15 );
			out.weights = out.made;
			out.count = 1;

			return;

		}

	}

	low = 0;
	high = COLLATING_SEVERAL - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t at = collating_several [ middle * 2 ];

		if ( at == code ) {

			uint32_t place = collating_several [ middle * 2 + 1 ];

			out.weights = collating_pool + ( place >> 5 );
			out.count = static_cast < int32_t > ( place & 31u );

			return;

		}

		if ( at < code )
			low = middle + 1;
		else
			high = middle - 1;

	}

	collating_unlisted ( code, out );

}

bool stock::collating_together ( const uint32_t* codes, int32_t count, collating_found& out ) {

	uint32_t wanted [ COLLATING_CODES_MOST ] = { };
	int32_t low = 0;
	int32_t high = COLLATING_JOINED - 1;

	for ( int32_t i = 0; i < count; i++ )
		wanted [ i ] = codes [ i ];

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const uint32_t* one = collating_joined + middle * COLLATING_JOINED_FIELDS;
		int32_t differs = 0;

		while ( differs < COLLATING_CODES_MOST && one [ differs ] == wanted [ differs ] )
			differs++;

		if ( differs == COLLATING_CODES_MOST ) {

			out.weights = collating_pool + ( one [ COLLATING_CODES_MOST ] >> 5 );
			out.count = static_cast < int32_t > ( one [ COLLATING_CODES_MOST ] & 31u );

			return true;

		}

		if ( one [ differs ] < wanted [ differs ] )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return false;

}

const stock::collating_tailor* stock::collating_language ( const char* code ) {

	text wanted ( code );
	int32_t dash = wanted.find ( "-" );

	if ( dash >= 0 )
		wanted = wanted.part ( 0, dash );

	if ( wanted == "nb" || wanted == "nn" )
		wanted = text ( "no" );

	for ( int32_t i = 0; i < COLLATING_TAILORS; i++ )
		if ( wanted == collating_tailors [ i ].code )
			return &collating_tailors [ i ];

	return nullptr;

}

bool stock::collating_own ( const collating_tailor* tailor, const uint32_t* codes, int32_t count, collating_found& out ) {

	if ( !tailor || count > COLLATING_LETTER_CODES )
		return false;

	uint32_t wanted [ COLLATING_LETTER_CODES ] = { };
	int32_t low = tailor->first;
	int32_t high = tailor->first + tailor->letters - 1;

	for ( int32_t i = 0; i < count; i++ )
		wanted [ i ] = codes [ i ];

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const uint32_t* one = collating_letters + middle * COLLATING_LETTER_FIELDS;
		int32_t differs = 0;

		while ( differs < COLLATING_LETTER_CODES && one [ differs ] == wanted [ differs ] )
			differs++;

		if ( differs == COLLATING_LETTER_CODES ) {

			out.weights = collating_moved + ( one [ COLLATING_LETTER_CODES ] >> 5 );
			out.count = static_cast < int32_t > ( one [ COLLATING_LETTER_CODES ] & 31u );

			return true;

		}

		if ( one [ differs ] < wanted [ differs ] )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return false;

}

bool stock::collating_any ( const collating_tailor* tailor, const uint32_t* codes, int32_t count, collating_found& out ) {

	if ( collating_own ( tailor, codes, count, out ) )
		return true;

	return count <= COLLATING_CODES_MOST && collating_together ( codes, count, out );

}

uint32_t stock::collating_reordered ( const collating_tailor* tailor, uint32_t weight ) {

	uint32_t first = collating_first ( weight );

	if ( !tailor || first < COLLATING_LETTERS_FROM )
		return weight;

	uint32_t before = 0;
	uint32_t above = 0;

	for ( int32_t i = 0; i < tailor->scripts; i++ ) {

		const uint32_t* span = collating_orders + ( tailor->order + i ) * 2;
		uint32_t size = span [ 1 ] - span [ 0 ] + 1;

		if ( first >= span [ 0 ] && first <= span [ 1 ] )
			return ( ( COLLATING_LETTERS_FROM + before + first - span [ 0 ] ) << 15 ) | ( weight & 0x7FFFu );

		before += size;

		if ( span [ 0 ] > first )
			above += size;

	}

	return ( ( first + above ) << 15 ) | ( weight & 0x7FFFu );

}

void stock::collating_weights ( const collating_tailor* tailor, const uint32_t* codes, int32_t count, list < uint32_t >& out ) {

	list < uint32_t > apart;

	composing_apart ( codes, count, apart );
	out.clear ( );

	for ( int32_t at = 0; at < apart.count ( ); ) {

		uint32_t taken [ COLLATING_LETTER_CODES ] = { apart [ at ] };
		collating_found found;
		int32_t size = 1;

		for ( int32_t longer = COLLATING_LETTER_CODES; longer > 1 && size == 1; longer-- )
			if ( at + longer <= apart.count ( ) && collating_any ( tailor, apart.data ( ) + at, longer, found ) )
				size = longer;

		if ( size == 1 && !collating_own ( tailor, apart.data ( ) + at, 1, found ) )
			collating_single ( apart [ at ], found );

		for ( int32_t i = 0; i < size; i++ )
			taken [ i ] = apart [ at + i ];

		at += size;

		uint8_t before = 0;

		for ( int32_t i = at; i < apart.count ( ) && size < COLLATING_LETTER_CODES; i++ ) {

			uint8_t stacking = character_of ( apart [ i ] ).stacking;

			if ( stacking == 0 )
				break;

			taken [ size ] = apart [ i ];

			if ( stacking != before && collating_any ( tailor, taken, size + 1, found ) ) {

				apart.remove ( i-- );
				size++;

				continue;

			}

			before = stacking;

		}

		for ( int32_t i = 0; i < found.count; i++ )
			out.push ( collating_reordered ( tailor, found.weights [ i ] ) );

	}

}

int32_t stock::collating_level ( const list < uint32_t >& a, const list < uint32_t >& b, uint32_t ( *level ) ( uint32_t weight ) ) {

	int32_t at = 0;
	int32_t to = 0;

	while ( true ) {

		while ( at < a.count ( ) && level ( a [ at ] ) == 0 )
			at++;

		while ( to < b.count ( ) && level ( b [ to ] ) == 0 )
			to++;

		uint32_t one = at < a.count ( ) ? level ( a [ at++ ] ) : 0;
		uint32_t other = to < b.count ( ) ? level ( b [ to++ ] ) : 0;

		if ( one != other )
			return one < other ? -1 : 1;

		if ( one == 0 )
			return 0;

	}

}

int32_t stock::collating_compare ( const collating_tailor* tailor, const uint32_t* a, int32_t a_count, const uint32_t* b, int32_t b_count ) {

	list < uint32_t > first;
	list < uint32_t > second;

	collating_weights ( tailor, a, a_count, first );
	collating_weights ( tailor, b, b_count, second );

	int32_t order = collating_level ( first, second, collating_first );

	if ( order == 0 )
		order = collating_level ( first, second, collating_second );

	if ( order == 0 )
		order = collating_level ( first, second, collating_third );

	return order;

}

int32_t stock::text_order ( const text& a, const text& b, const char* language ) {

	list < uint32_t > codes [ 2 ];
	const text* words [ 2 ] = { &a, &b };

	for ( int32_t i = 0; i < 2; i++ ) {

		for ( int32_t at = 0; at < words [ i ]->size ( ); ) {

			uint32_t code = 0;
			int32_t used = utf8_read ( words [ i ]->get ( ) + at, words [ i ]->size ( ) - at, code );

			at += used > 0 ? used : 1;
			codes [ i ].push ( code );

		}

	}

	int32_t order = collating_compare ( collating_language ( language ), codes [ 0 ].data ( ), codes [ 0 ].count ( ), codes [ 1 ].data ( ), codes [ 1 ].count ( ) );

	if ( order != 0 || a == b )
		return order;

	return a < b ? -1 : 1;

}