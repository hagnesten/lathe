#include "play/meeting/meeting.h"
#include "sdk/lathe/lathe.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool play::meeting_plain ( const meeting_rules& of ) {

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ )
		if ( meeting_used ( of, i ) )
			return false;

	return true;

}

bool play::meeting_used ( const meeting_rules& of, int32_t layer ) {

	return !of.names [ layer ].empty ( ) || of.apart [ layer ] != 0;

}

stock::text play::meeting_label ( const meeting_rules& of, int32_t layer ) {

	return of.names [ layer ].empty ( ) ? stock::writer ( ).add ( "Layer " ).number ( layer ).take ( ) : of.names [ layer ];

}

int32_t play::meeting_find ( const meeting_rules& of, const stock::text& layer ) {

	int64_t number = 0;

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ )
		if ( !layer.empty ( ) && of.names [ i ] == layer )
			return i;

	return stock::scan_number ( layer.get ( ), layer.size ( ), number ).fine && number >= 0 && number < SHAPES_LAYERS ? static_cast < int32_t > ( number ) : MEETING_NONE;

}

bool play::meeting_name ( meeting_rules& of, int32_t layer, const stock::text& name, stock::text& why ) {

	int64_t number = 0;

	if ( name.size ( ) > MEETING_NAME_MOST || stock::scan_number ( name.get ( ), name.size ( ), number ).fine ) {

		why = stock::text ( stock::writer ( ).add ( "a layer's name has at most " ).number ( MEETING_NAME_MOST ).add ( " letters and is not a number" ).get ( ) );

		return false;

	}

	int32_t taken = meeting_find ( of, name );

	if ( taken != MEETING_NONE && taken != layer ) {

		why = stock::text ( stock::writer ( ).add ( "layer " ).number ( taken ).add ( " already has this name" ).get ( ) );

		return false;

	}

	of.names [ layer ] = name;

	return true;

}

void play::meeting_part ( meeting_rules& of, int32_t a, int32_t b, bool apart ) {

	of.apart [ a ] = apart ? of.apart [ a ] | ( 1u << b ) : of.apart [ a ] & ~( 1u << b );
	of.apart [ b ] = apart ? of.apart [ b ] | ( 1u << a ) : of.apart [ b ] & ~( 1u << a );

}

void play::meeting_write ( const meeting_rules& of, stock::lines_writer& out ) {

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ ) {

		uint32_t later = of.apart [ i ] >> i;

		if ( of.names [ i ].empty ( ) && later == 0 )
			continue;

		stock::lines_word ( out, "layer" );
		stock::lines_integer ( out, i );
		stock::lines_text ( out, of.names [ i ].get ( ), of.names [ i ].size ( ) );

		if ( later != 0 )
			stock::lines_word ( out, "apart" );

		for ( int32_t other = i; other < SHAPES_LAYERS; other++ )
			if ( ( of.apart [ i ] >> other ) & 1u )
				stock::lines_integer ( out, other );

		stock::lines_end ( out );

	}

}

bool play::meeting_read ( const stock::lines_document& document, int32_t line, meeting_rules& out, stock::text& why ) {

	const stock::lines_token* layer = stock::lines_token_at ( document, line, 1 );
	const stock::lines_token* name = stock::lines_token_at ( document, line, 2 );
	int32_t count = stock::lines_tokens ( document, line );
	bool fine = layer && layer->whole && layer->integer >= 0 && layer->integer < SHAPES_LAYERS && name && name->kind == stock::lines_kind::TEXT;

	fine = fine && ( count == 3 || ( count > 4 && stock::lines_word_is ( document, line, 3, "apart" ) ) );

	for ( int32_t i = 4; fine && i < count; i++ ) {

		const stock::lines_token* other = stock::lines_token_at ( document, line, i );

		fine = other->whole && other->integer >= 0 && other->integer < SHAPES_LAYERS;

		if ( fine )
			meeting_part ( out, static_cast < int32_t > ( layer->integer ), static_cast < int32_t > ( other->integer ), true );

	}

	if ( !fine ) {

		why = stock::text ( "layer takes its number from 0 to 31, its name in quotes, then apart and the numbers of the layers it passes through" );

		return false;

	}

	return meeting_name ( out, static_cast < int32_t > ( layer->integer ), stock::text ( stock::lines_letters ( document, name ), name->text_size ), why );

}

void play::meeting_apply ( const meeting_rules& of, world::world& in ) {

	uint8_t* cell = world::resource_add ( in, in.types.physics_settings );
	uint32_t masks [ SHAPES_LAYERS ];

	if ( !cell )
		return;

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ )
		masks [ i ] = ~of.apart [ i ];

	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::physics_settings, layers ), masks, sizeof ( masks ) );

}