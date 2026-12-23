#include "models/outfits/wearing/wearing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text models::outfits_bare ( const stock::text& path ) {

	int32_t mark = path.find ( "?" );

	return mark < 0 ? path : path.part ( 0, mark );

}

stock::text models::outfits_words ( const stock::text& path ) {

	int32_t mark = path.find ( "?" );

	return mark < 0 ? stock::text ( ) : path.part ( mark + 1, path.size ( ) - mark - 1 );

}

bool models::outfits_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( outfits_bare ( path ) ).get ( ), OUTFIT_ENDING );

}

void models::outfits_usual ( const outfit& of, outfit_worn& out ) {

	out = outfit_worn ( );

	for ( const outfit_slot& slot : of.slots )
		out.choices.push ( outfits_choice ( slot, slot.usual.get ( ) ) );

	for ( const outfit_shape& shape : of.shapes )
		out.shapes.push ( shape.usual );

	for ( const outfit_tint& tint : of.tints )
		out.tints.push ( tint.usual );

}

bool models::outfits_wear ( const outfit& of, const stock::text& name, const stock::text& value, outfit_worn& into, stock::text& why ) {

	int32_t slot = outfits_slot ( of, name.get ( ) );
	int32_t shape = outfits_shape ( of, name.get ( ) );
	int32_t tint = outfits_tint ( of, name.get ( ) );

	if ( slot >= 0 ) {

		int32_t choice = outfits_choice ( of.slots [ slot ], value.get ( ) );

		if ( choice < 0 && !value.empty ( ) ) {

			why = stock::writer ( ).add ( value ).add ( " is not a choice of " ).add ( name ).take ( );

			return false;

		}

		into.choices [ slot ] = choice;

		return true;

	}

	if ( shape >= 0 ) {

		stock::json_document json;
		const outfit_shape& one = of.shapes [ shape ];

		if ( !stock::json_read ( value.get ( ), value.size ( ), json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::NUMBER ) {

			why = stock::writer ( ).add ( name ).add ( " takes a number from " ).fixed ( one.low, 2 ).add ( " to " ).fixed ( one.high, 2 ).take ( );

			return false;

		}

		into.shapes [ shape ] = stock::clamp ( static_cast < float > ( stock::json_number_of ( json, 0, 0.0 ) ), one.low, one.high );

		return true;

	}

	if ( tint >= 0 ) {

		if ( outfits_color ( value.get ( ), into.tints [ tint ] ) )
			return true;

		why = stock::writer ( ).add ( name ).add ( " takes a color of six digits, such as c08a5e" ).take ( );

		return false;

	}

	why = stock::writer ( ).add ( "the outfit has no slot, shape or tint called " ).add ( name ).take ( );

	return false;

}

bool models::outfits_worn ( const outfit& of, const stock::text& words, outfit_worn& out, stock::text& why ) {

	int32_t from = 0;
	bool fine = true;

	outfits_usual ( of, out );

	while ( from < words.size ( ) ) {

		int32_t end = words.find ( "&", from );
		int32_t size = ( end < 0 ? words.size ( ) : end ) - from;
		stock::text one = words.part ( from, size );
		int32_t mark = one.find ( "=" );
		stock::text wrong;

		from += size + 1;

		if ( one.empty ( ) || outfits_wear ( of, mark < 0 ? one : one.part ( 0, mark ), mark < 0 ? stock::text ( ) : one.part ( mark + 1, one.size ( ) - mark - 1 ), out, wrong ) )
			continue;

		if ( fine )
			why = wrong;

		fine = false;

	}

	return fine;

}

stock::text models::outfits_path ( const stock::text& bare, const outfit& of, const outfit_worn& worn ) {

	outfit_worn usual;
	stock::writer out;
	char before = '?';

	outfits_usual ( of, usual );
	out.add ( bare );

	for ( int32_t i = 0; i < of.slots.count ( ); i++ ) {

		if ( worn.choices [ i ] == usual.choices [ i ] )
			continue;

		out.letter ( before ).add ( of.slots [ i ].name ).letter ( '=' );
		before = '&';

		if ( worn.choices [ i ] >= 0 )
			out.add ( of.slots [ i ].choices [ worn.choices [ i ] ].name );

	}

	for ( int32_t i = 0; i < of.shapes.count ( ); i++ ) {

		if ( stock::abs ( worn.shapes [ i ] - usual.shapes [ i ] ) < 0.0005f )
			continue;

		out.letter ( before ).add ( of.shapes [ i ].name ).letter ( '=' ).fixed ( worn.shapes [ i ], 3 );
		before = '&';

	}

	for ( int32_t i = 0; i < of.tints.count ( ); i++ ) {

		if ( worn.tints [ i ] == usual.tints [ i ] )
			continue;

		out.letter ( before ).add ( of.tints [ i ].name ).letter ( '=' ).add ( outfits_color_words ( worn.tints [ i ] ) );
		before = '&';

	}

	return out.take ( );

}