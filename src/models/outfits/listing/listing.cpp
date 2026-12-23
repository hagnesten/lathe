#include "models/outfits/listing/listing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::outfits_read ( const char* letters, int32_t size, outfit& out, stock::text& why ) {

	stock::json_document json;

	out = outfit ( );

	if ( size > OUTFIT_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > OUTFIT_FILE_MOST ? "an outfit file is at most 4 MB" : "the outfit file is not JSON" );

		return false;

	}

	const char* body = stock::json_text_of ( json, stock::json_member ( json, 0, "body" ) );
	int64_t page = stock::json_integer_of ( json, stock::json_member ( json, 0, "page" ), OUTFIT_PAGE_USUAL );
	int32_t slots = stock::json_member ( json, 0, "slots" );
	int32_t shapes = stock::json_member ( json, 0, "shapes" );
	int32_t tints = stock::json_member ( json, 0, "tints" );

	if ( !body || !body [ 0 ] ) {

		why = stock::text ( "an outfit needs a body, the model all else is worn over" );

		return false;

	}

	if ( page < OUTFIT_PAGE_LEAST || page > OUTFIT_PAGE_MOST || ( page & ( page - 1 ) ) != 0 ) {

		why = stock::text ( "an outfit's page is 64 to 4096 pixels wide, doubling from one size to the next" );

		return false;

	}

	out.body = stock::text ( body );
	out.page = static_cast < int32_t > ( page );

	for ( int32_t i = 0; stock::json_item ( json, slots, i ) >= 0; i++ )
		if ( !outfits_read_slot ( json, stock::json_item ( json, slots, i ), out, why ) )
			return false;

	for ( int32_t i = 0; stock::json_item ( json, shapes, i ) >= 0; i++ )
		if ( !outfits_read_shape ( json, stock::json_item ( json, shapes, i ), out, why ) )
			return false;

	for ( int32_t i = 0; stock::json_item ( json, tints, i ) >= 0; i++ )
		if ( !outfits_read_tint ( json, stock::json_item ( json, tints, i ), out, why ) )
			return false;

	if ( out.slots.count ( ) > OUTFIT_SLOTS_MOST || out.shapes.count ( ) > OUTFIT_SHAPES_MOST || out.tints.count ( ) > OUTFIT_TINTS_MOST ) {

		why = stock::text ( "an outfit has at most 64 slots, 128 shapes and 32 tints" );

		return false;

	}

	return true;

}

bool models::outfits_read_slot ( const stock::json_document& json, int32_t node, outfit& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* usual = stock::json_text_of ( json, stock::json_member ( json, node, "usual" ) );
	int32_t choices = stock::json_member ( json, node, "choices" );
	outfit_slot made;

	if ( !outfits_name_free ( into, name, why ) )
		return false;

	made.name = stock::text ( name );
	made.usual = stock::text ( usual ? usual : "" );

	for ( int32_t i = 0; stock::json_item ( json, choices, i ) >= 0; i++ ) {

		int32_t at = stock::json_item ( json, choices, i );
		const char* called = stock::json_text_of ( json, stock::json_member ( json, at, "name" ) );
		const char* model = stock::json_text_of ( json, stock::json_member ( json, at, "model" ) );
		outfit_choice choice;

		if ( !outfits_name_plain ( called ) || outfits_choice ( made, called ) >= 0 || made.choices.count ( ) >= OUTFIT_CHOICES_MOST ) {

			why = stock::writer ( ).add ( "choice " ).natural ( i + 1 ).add ( " of " ).add ( made.name ).add ( " needs a name of its own, without = & ? or %" ).take ( );

			return false;

		}

		choice.name = stock::text ( called );
		choice.model = stock::text ( model ? model : "" );
		outfits_read_names ( json, stock::json_member ( json, at, "hides" ), choice.hides );
		made.choices.push ( stock::move ( choice ) );

	}

	if ( !made.usual.empty ( ) && outfits_choice ( made, made.usual.get ( ) ) < 0 ) {

		why = stock::writer ( ).add ( made.name ).add ( " usually has " ).add ( made.usual ).add ( ", which is not one of its choices" ).take ( );

		return false;

	}

	into.slots.push ( stock::move ( made ) );

	return true;

}

bool models::outfits_read_shape ( const stock::json_document& json, int32_t node, outfit& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	outfit_shape made;

	if ( !outfits_name_free ( into, name, why ) )
		return false;

	made.name = stock::text ( name );
	made.usual = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "usual" ), 0.0 ) );
	made.low = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "low" ), 0.0 ) );
	made.high = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "high" ), 1.0 ) );
	outfits_read_names ( json, stock::json_member ( json, node, "morphs" ), made.morphs );

	if ( made.morphs.empty ( ) )
		made.morphs.push ( made.name );

	if ( !stock::is_finite ( made.low ) || !stock::is_finite ( made.high ) || !( made.low < made.high ) || !( made.usual >= made.low && made.usual <= made.high ) ) {

		why = stock::writer ( ).add ( "shape " ).add ( made.name ).add ( " needs a low below its high, and a usual between them" ).take ( );

		return false;

	}

	into.shapes.push ( stock::move ( made ) );

	return true;

}

bool models::outfits_read_tint ( const stock::json_document& json, int32_t node, outfit& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* usual = stock::json_text_of ( json, stock::json_member ( json, node, "usual" ) );
	outfit_tint made;

	if ( !outfits_name_free ( into, name, why ) )
		return false;

	made.name = stock::text ( name );
	outfits_read_names ( json, stock::json_member ( json, node, "materials" ), made.materials );

	if ( made.materials.empty ( ) )
		made.materials.push ( made.name );

	if ( usual && !outfits_color ( usual, made.usual ) ) {

		why = stock::writer ( ).add ( "tint " ).add ( made.name ).add ( " needs a usual color of six digits, such as c08a5e" ).take ( );

		return false;

	}

	into.tints.push ( stock::move ( made ) );

	return true;

}

void models::outfits_read_names ( const stock::json_document& json, int32_t node, stock::list < stock::text >& out ) {

	for ( int32_t i = 0; stock::json_item ( json, node, i ) >= 0; i++ ) {

		const char* name = stock::json_text_of ( json, stock::json_item ( json, node, i ) );

		if ( name && name [ 0 ] )
			out.push ( stock::text ( name ) );

	}

}

bool models::outfits_name_plain ( const char* name ) {

	if ( !name || !name [ 0 ] )
		return false;

	for ( int32_t i = 0; name [ i ]; i++ )
		if ( name [ i ] == '=' || name [ i ] == '&' || name [ i ] == '?' || name [ i ] == '%' || name [ i ] == '"' || name [ i ] == '/' || name [ i ] == '\\' || name [ i ] == '#' || static_cast < uint8_t > ( name [ i ] ) < 32 )
			return false;

	return true;

}

bool models::outfits_name_free ( const outfit& in, const char* name, stock::text& why ) {

	if ( !outfits_name_plain ( name ) ) {

		why = stock::text ( "every slot, shape and tint needs a name, without = & ? or %" );

		return false;

	}

	if ( outfits_slot ( in, name ) >= 0 || outfits_shape ( in, name ) >= 0 || outfits_tint ( in, name ) >= 0 ) {

		why = stock::writer ( ).add ( name ).add ( " names two things of the outfit" ).take ( );

		return false;

	}

	return true;

}

int32_t models::outfits_slot ( const outfit& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.slots.count ( ); i++ )
		if ( in.slots [ i ].name == name )
			return i;

	return -1;

}

int32_t models::outfits_choice ( const outfit_slot& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.choices.count ( ); i++ )
		if ( in.choices [ i ].name == name )
			return i;

	return -1;

}

int32_t models::outfits_shape ( const outfit& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.shapes.count ( ); i++ )
		if ( in.shapes [ i ].name == name )
			return i;

	return -1;

}

int32_t models::outfits_tint ( const outfit& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.tints.count ( ); i++ )
		if ( in.tints [ i ].name == name )
			return i;

	return -1;

}

bool models::outfits_color ( const char* words, uint32_t& out ) {

	uint32_t made = 0;
	int32_t from = words && words [ 0 ] == '#' ? 1 : 0;

	for ( int32_t i = 0; i < 6; i++ ) {

		char letter = words ? words [ from + i ] : 0;
		int32_t digit = letter >= '0' && letter <= '9' ? letter - '0' : letter >= 'a' && letter <= 'f' ? letter - 'a' + 10 : letter >= 'A' && letter <= 'F' ? letter - 'A' + 10 : -1;

		if ( digit < 0 )
			return false;

		made = made * 16u + static_cast < uint32_t > ( digit );

	}

	if ( words [ from + 6 ] )
		return false;

	out = made;

	return true;

}

stock::text models::outfits_color_words ( uint32_t color ) {

	const char* digits = "0123456789abcdef";
	stock::writer out;

	for ( int32_t i = 5; i >= 0; i-- )
		out.letter ( digits [ ( color >> ( i * 4 ) ) & 15u ] );

	return out.take ( );

}

void models::outfits_write ( const outfit& from, stock::text& out ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "body" );
	stock::json_write_text ( to, from.body.get ( ) );
	stock::json_key ( to, "page" );
	stock::json_write_integer ( to, from.page );
	stock::json_key ( to, "slots" );
	stock::json_begin_list ( to );

	for ( const outfit_slot& slot : from.slots ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, slot.name.get ( ) );

		if ( !slot.usual.empty ( ) ) {

			stock::json_key ( to, "usual" );
			stock::json_write_text ( to, slot.usual.get ( ) );

		}

		stock::json_key ( to, "choices" );
		stock::json_begin_list ( to );

		for ( const outfit_choice& choice : slot.choices ) {

			stock::json_begin_object ( to );
			stock::json_key ( to, "name" );
			stock::json_write_text ( to, choice.name.get ( ) );

			if ( !choice.model.empty ( ) ) {

				stock::json_key ( to, "model" );
				stock::json_write_text ( to, choice.model.get ( ) );

			}

			outfits_write_names ( to, "hides", choice.hides );
			stock::json_end ( to );

		}

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "shapes" );
	stock::json_begin_list ( to );

	for ( const outfit_shape& shape : from.shapes ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, shape.name.get ( ) );
		outfits_write_names ( to, "morphs", shape.morphs );
		stock::json_key ( to, "usual" );
		stock::json_write_number ( to, static_cast < double > ( shape.usual ) );
		stock::json_key ( to, "low" );
		stock::json_write_number ( to, static_cast < double > ( shape.low ) );
		stock::json_key ( to, "high" );
		stock::json_write_number ( to, static_cast < double > ( shape.high ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "tints" );
	stock::json_begin_list ( to );

	for ( const outfit_tint& tint : from.tints ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, tint.name.get ( ) );
		outfits_write_names ( to, "materials", tint.materials );
		stock::json_key ( to, "usual" );
		stock::json_write_text ( to, outfits_color_words ( tint.usual ).get ( ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

void models::outfits_write_names ( stock::json_writer& to, const char* key, const stock::list < stock::text >& names ) {

	if ( names.empty ( ) )
		return;

	stock::json_key ( to, key );
	stock::json_begin_list ( to );

	for ( const stock::text& name : names )
		stock::json_write_text ( to, name.get ( ) );

	stock::json_end ( to );

}