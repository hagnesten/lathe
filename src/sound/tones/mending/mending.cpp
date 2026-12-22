#include "sound/tones/mending/mending.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool sound::mending_leads ( const tone& in, const char* from, const char* to ) {

	int32_t node = tone_find ( in, to );

	if ( node < 0 )
		return false;

	if ( in.nodes [ node ].name == from )
		return true;

	for ( const tone_input& each : in.nodes [ node ].inputs )
		if ( !each.source.empty ( ) && mending_leads ( in, from, each.source.get ( ) ) )
			return true;

	return false;

}

void sound::mending_order ( tone& in ) {

	stock::list < tone_node > sorted;

	while ( !in.nodes.empty ( ) ) {

		int32_t next = 0;

		for ( int32_t n = in.nodes.count ( ) - 1; n >= 0; n-- ) {

			bool ready = true;

			for ( const tone_input& each : in.nodes [ n ].inputs )
				ready = ready && ( each.source.empty ( ) || tone_find ( in, each.source.get ( ) ) < 0 );

			next = ready ? n : next;

		}

		sorted.push ( stock::move ( in.nodes [ next ] ) );
		in.nodes.remove ( next );

	}

	in.nodes = stock::move ( sorted );

}

void sound::mending_rename ( tone& in, const stock::text& was, const stock::text& name ) {

	for ( tone_knob& each : in.knobs )
		if ( each.name == was )
			each.name = name;

	for ( tone_wave& each : in.waves )
		if ( each.name == was )
			each.name = name;

	for ( tone_node& each : in.nodes ) {

		if ( each.name == was )
			each.name = name;

		if ( each.kind == tone_kind::WAVE && each.from == was )
			each.from = name;

		for ( tone_input& input : each.inputs )
			if ( input.source == was )
				input.source = name;

	}

	for ( stock::text& each : in.out )
		if ( each == was )
			each = name;

}

bool sound::mending_remove ( tone& in, const stock::text& name, stock::text& why ) {

	int32_t node = tone_find ( in, name.get ( ) );
	int32_t knob = tone_find_knob ( in, name.get ( ) );
	int32_t wave = tone_find_wave ( in, name.get ( ) );

	if ( node < 0 && knob < 0 && wave < 0 ) {

		why = stock::writer ( ).add ( "the tone has no " ).add ( name ).take ( );

		return false;

	}

	for ( tone_node& each : in.nodes ) {

		const tone_about& about = tone_abouts [ static_cast < int32_t > ( each.kind ) ];

		if ( wave >= 0 && each.kind == tone_kind::WAVE && each.from == name ) {

			why = stock::writer ( ).add ( each.name ).add ( " plays the wave " ).add ( name ).take ( );

			return false;

		}

		for ( int32_t i = 0; i < about.count; i++ ) {

			if ( each.inputs [ i ].source != name )
				continue;

			each.inputs [ i ] = tone_input ( );
			each.inputs [ i ].plus = knob >= 0 ? stock::clamp ( in.knobs [ knob ].usual, about.inputs [ i ].least, about.inputs [ i ].most ) : about.inputs [ i ].usual;

		}

	}

	if ( node >= 0 )
		in.nodes.remove ( node );
	else if ( knob >= 0 )
		in.knobs.remove ( knob );
	else
		in.waves.remove ( wave );

	if ( in.out [ 1 ] == name )
		in.out [ 1 ] = stock::text ( );

	if ( in.out [ 0 ] == name ) {

		in.out [ 0 ] = in.out [ 1 ].empty ( ) && !in.nodes.empty ( ) ? in.nodes.back ( ).name : in.out [ 1 ];
		in.out [ 1 ] = stock::text ( );

	}

	return true;

}

void sound::mending_place ( tone& in ) {

	int32_t steps [ TONE_NODES_MOST ] = { };
	float downs [ TONE_NODES_MOST ] = { };

	for ( const tone_node& each : in.nodes )
		if ( each.x != 0.0f || each.y != 0.0f )
			return;

	for ( int32_t n = 0; n < in.nodes.count ( ); n++ ) {

		for ( const tone_input& each : in.nodes [ n ].inputs ) {

			int32_t source = tone_find ( in, each.source.get ( ) );

			if ( source >= 0 )
				steps [ n ] = stock::max ( steps [ n ], steps [ source ] + 1 );

		}

		in.nodes [ n ].x = static_cast < float > ( steps [ n ] ) * MENDING_ACROSS;
		in.nodes [ n ].y = downs [ steps [ n ] ];
		downs [ steps [ n ] ] += mending_height ( in.nodes [ n ].kind ) + MENDING_DOWN;

	}

}

float sound::mending_height ( tone_kind kind ) {

	return MENDING_HEAD + MENDING_ROW * static_cast < float > ( tone_abouts [ static_cast < int32_t > ( kind ) ].count ) + 4.0f;

}