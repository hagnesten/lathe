#include "animation/skeletal/grips/grips.h"
#include "animation/skeletal/wiring/wiring.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool animation::grips_read ( const stock::json_document& json, int32_t node, wiring& into, stock::text& why ) {

	const char* axes [ GRIPS_AXES ] = { "x", "y", "z" };
	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* joint = stock::json_text_of ( json, stock::json_member ( json, node, "joint" ) );
	wiring_grip made;

	made.name = stock::text ( name ? name : "" );
	made.joint = stock::text ( joint ? joint : "" );

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		const char* control = stock::json_text_of ( json, stock::json_member ( json, node, axes [ a ] ) );

		if ( !control || !control [ 0 ] )
			continue;

		made.controls [ a ] = wiring_control_find ( into, control );

		if ( made.controls [ a ] >= 0 )
			continue;

		why = stock::writer ( ).add ( axes [ a ] ).add ( " of grip " ).add ( made.name ).add ( " names " ).add ( control ).add ( ", which is no control" ).take ( );

		return false;

	}

	if ( !grips_read_vector ( json, stock::json_member ( json, node, "travel" ), made.travel ) || !grips_read_vector ( json, stock::json_member ( json, node, "offset" ), made.offset ) ) {

		why = stock::writer ( ).add ( "the travel and offset of grip " ).add ( made.name ).add ( " are three numbers each" ).take ( );

		return false;

	}

	if ( !grips_fine ( into, made, -1, why ) )
		return false;

	into.grips.push ( stock::move ( made ) );

	return true;

}

bool animation::grips_read_vector ( const stock::json_document& json, int32_t node, float* out ) {

	if ( node < 0 )
		return true;

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		int32_t item = stock::json_item ( json, node, a );

		if ( stock::json_kind_of ( json, item ) != stock::json_kind::NUMBER )
			return false;

		out [ a ] = static_cast < float > ( stock::json_number_of ( json, item, 0.0 ) );

	}

	return stock::json_item ( json, node, GRIPS_AXES ) < 0;

}

bool animation::grips_fine ( const wiring& in, const wiring_grip& one, int32_t except, stock::text& why ) {

	int32_t found = grips_find ( in, one.name.get ( ) );

	if ( one.name.empty ( ) ) {

		why = stock::text ( "a grip needs a name" );

		return false;

	}

	if ( found >= 0 && found != except ) {

		why = stock::writer ( ).add ( "the rig already has a grip named " ).add ( one.name ).take ( );

		return false;

	}

	if ( except < 0 && in.grips.count ( ) >= GRIPS_MOST ) {

		why = stock::writer ( ).add ( "grip " ).add ( one.name ).add ( " is past the 64 a rig takes" ).take ( );

		return false;

	}

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		if ( stock::is_finite ( one.travel [ a ] ) && stock::is_finite ( one.offset [ a ] ) && stock::abs ( one.travel [ a ] ) >= GRIPS_TRAVEL_LEAST )
			continue;

		why = stock::writer ( ).add ( "grip " ).add ( one.name ).add ( " needs a travel other than 0 along each axis" ).take ( );

		return false;

	}

	return true;

}

void animation::grips_write ( const wiring& from, stock::json_writer& to ) {

	const char* axes [ GRIPS_AXES ] = { "x", "y", "z" };

	stock::json_begin_list ( to );

	for ( const wiring_grip& one : from.grips ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "joint" );
		stock::json_write_text ( to, one.joint.get ( ) );

		for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

			if ( one.controls [ a ] < 0 )
				continue;

			stock::json_key ( to, axes [ a ] );
			stock::json_write_text ( to, from.controls [ one.controls [ a ] ].name.get ( ) );

		}

		stock::json_key ( to, "travel" );
		stock::json_begin_list ( to );

		for ( float part : one.travel )
			stock::json_write_number ( to, part );

		stock::json_end ( to );
		stock::json_key ( to, "offset" );
		stock::json_begin_list ( to );

		for ( float part : one.offset )
			stock::json_write_number ( to, part );

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );

}

int32_t animation::grips_find ( const wiring& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.grips.count ( ); i++ )
		if ( in.grips [ i ].name == name )
			return i;

	return -1;

}

void animation::grips_drop_control ( wiring& in, int32_t control ) {

	for ( wiring_grip& one : in.grips )
		for ( int32_t& kept : one.controls )
			if ( kept >= control )
				kept = kept == control ? -1 : kept - 1;

}

bool animation::grips_bind ( wiring& in, const skeleton& bones, stock::text& why ) {

	bool whole = true;

	for ( wiring_grip& one : in.grips ) {

		one.joint_at = skeletons_find ( bones, one.joint.get ( ) );

		if ( one.joint_at >= 0 || !whole )
			continue;

		why = stock::writer ( ).add ( "grip " ).add ( one.name ).add ( one.joint.empty ( ) ? " names no joint" : " names a joint the model does not have: " ).add ( one.joint ).take ( );
		whole = false;

	}

	return whole;

}

stock::vector3 animation::grips_place ( const wiring_grip& one, const skeleton& bones, const pose& posed ) {

	return wiring_place ( bones, posed, one.joint_at ).position + stock::vector3 { one.offset [ 0 ], one.offset [ 1 ], one.offset [ 2 ] };

}

float animation::grips_value ( const wiring& in, const wiring_grip& one, int32_t axis, float start, float moved ) {

	const wiring_control& control = in.controls [ one.controls [ axis ] ];

	return stock::clamp ( start + moved / one.travel [ axis ] * ( control.most - control.least ), control.least, control.most );

}