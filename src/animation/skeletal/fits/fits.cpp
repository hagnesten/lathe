#include "animation/skeletal/fits/fits.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t animation::fits_find ( const stock::list < body_fit >& in, const char* path ) {

	for ( int32_t i = 0; i < in.count ( ); i++ )
		if ( in [ i ].path == path )
			return i;

	return -1;

}

int32_t animation::fits_part_find ( const body_fit& in, int32_t part ) {

	for ( int32_t i = 0; i < in.parts.count ( ); i++ )
		if ( in.parts [ i ].part == part )
			return i;

	return -1;

}

bool animation::fits_usual ( const body_fit& of ) {

	const body_fit usual;

	return of.travel == usual.travel && of.rise == usual.rise && of.apart == usual.apart && of.touch == usual.touch && of.parts.empty ( );

}

bool animation::fits_right ( const body_fit& of, stock::text& why ) {

	auto within = [ ] ( float value, float least, float most ) { return value >= least && value <= most; };

	bool turns = true;

	for ( const body_fit_part& one : of.parts )
		turns = turns && within ( one.weight, 0.0f, 1.0f ) && within ( one.turn.x, -FITS_TURN_MOST, FITS_TURN_MOST ) && within ( one.turn.y, -FITS_TURN_MOST, FITS_TURN_MOST ) && within ( one.turn.z, -FITS_TURN_MOST, FITS_TURN_MOST );

	if ( !within ( of.travel, 0.0f, FITS_TRAVEL_MOST ) )
		why = stock::text ( "travel is from 0 to 10" );
	else if ( !within ( of.rise, -FITS_MOVE_MOST, FITS_MOVE_MOST ) || !within ( of.apart, -FITS_MOVE_MOST, FITS_MOVE_MOST ) )
		why = stock::text ( "rise and apart are from -10 to 10 meters" );
	else if ( !within ( of.touch, 0.0f, 1.0f ) )
		why = stock::text ( "touch is from 0 to 1" );
	else if ( !turns )
		why = stock::text ( "a part's weight is from 0 to 1 and its turns from -360 to 360 degrees" );
	else
		return true;

	return false;

}

bool animation::fits_read ( const stock::json_document& json, int32_t node, stock::list < body_fit >& out, stock::text& why ) {

	out.clear ( );

	auto number = [ & ] ( int32_t item, const char* member, float usual ) {

		return static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, item, member ), static_cast < double > ( usual ) ) );

	};

	for ( int32_t i = 0; stock::json_item ( json, node, i ) >= 0; i++ ) {

		int32_t item = stock::json_item ( json, node, i );
		int32_t parts = stock::json_member ( json, item, "parts" );
		const char* path = stock::json_text_of ( json, stock::json_member ( json, item, "of" ) );
		body_fit made;

		if ( !path || !path [ 0 ] || fits_find ( out, path ) >= 0 ) {

			why = stock::text ( "each fit needs the model it is for, and one model has one fit" );

			return false;

		}

		made.path = stock::text ( path );
		made.travel = number ( item, "travel", made.travel );
		made.rise = number ( item, "rise", made.rise );
		made.apart = number ( item, "apart", made.apart );
		made.touch = number ( item, "touch", made.touch );

		for ( int32_t p = 0; stock::json_item ( json, parts, p ) >= 0; p++ ) {

			body_fit_part one;

			if ( !fits_read_part ( json, stock::json_item ( json, parts, p ), one ) || fits_part_find ( made, one.part ) >= 0 ) {

				why = stock::writer ( ).add ( "part " ).number ( p + 1 ).add ( " of the fit for " ).add ( path ).add ( " cannot be read" ).take ( );

				return false;

			}

			made.parts.push ( one );

		}

		if ( !fits_right ( made, why ) ) {

			why = stock::writer ( ).add ( "the fit for " ).add ( path ).add ( ": " ).add ( why ).take ( );

			return false;

		}

		out.push ( stock::move ( made ) );

	}

	return true;

}

bool animation::fits_read_part ( const stock::json_document& json, int32_t node, body_fit_part& out ) {

	int32_t turn = stock::json_member ( json, node, "turn" );
	float* axes [ 3 ] = { &out.turn.x, &out.turn.y, &out.turn.z };

	out.part = anatomy_part_find ( stock::json_text_of ( json, stock::json_member ( json, node, "part" ) ) );
	out.weight = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "weight" ), 1.0 ) );

	for ( int32_t a = 0; a < 3; a++ )
		*axes [ a ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, turn, a ), 0.0 ) );

	return out.part >= 0;

}

void animation::fits_write ( const stock::list < body_fit >& from, stock::json_writer& to ) {

	const body_fit usual;

	auto number = [ & ] ( const char* member, float value, float left_out ) {

		if ( value == left_out )
			return;

		stock::json_key ( to, member );
		stock::json_write_number ( to, static_cast < double > ( value ) );

	};

	stock::json_begin_list ( to );

	for ( const body_fit& one : from ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "of" );
		stock::json_write_text ( to, one.path.get ( ) );
		number ( "travel", one.travel, usual.travel );
		number ( "rise", one.rise, usual.rise );
		number ( "apart", one.apart, usual.apart );
		number ( "touch", one.touch, usual.touch );

		if ( !one.parts.empty ( ) ) {

			stock::json_key ( to, "parts" );
			stock::json_begin_list ( to );

			for ( const body_fit_part& part : one.parts ) {

				stock::json_begin_object ( to );
				stock::json_key ( to, "part" );
				stock::json_write_text ( to, anatomy_part_name ( part.part ).get ( ) );
				number ( "weight", part.weight, 1.0f );
				stock::json_key ( to, "turn" );
				stock::json_begin_list ( to );
				stock::json_write_number ( to, static_cast < double > ( part.turn.x ) );
				stock::json_write_number ( to, static_cast < double > ( part.turn.y ) );
				stock::json_write_number ( to, static_cast < double > ( part.turn.z ) );
				stock::json_end ( to );
				stock::json_end ( to );

			}

			stock::json_end ( to );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );

}