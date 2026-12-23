#include "physics/breaking/recipes/recipes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"

bool physics::recipes_read ( const char* from, stock::list < cut_step >& out, stock::text& why ) {

	stock::text all ( from );

	out.clear ( );

	for ( int32_t at = 0; at < all.size ( ); ) {

		int32_t end = all.find ( ";", at );
		cut_step step;

		if ( end < 0 )
			end = all.size ( );

		if ( out.count ( ) == CUTS_STEPS_MOST ) {

			why = stock::text ( "there are more than 256 cuts" );

			return false;

		}

		if ( !recipes_step ( all.part ( at, end - at ), step, why ) )
			return false;

		out.push ( step );
		at = end + 1;

	}

	return true;

}

bool physics::recipes_step ( const stock::text& from, cut_step& out, stock::text& why ) {

	bool named = false;

	for ( int32_t at = 0; at < from.size ( ); ) {

		int32_t end = from.find ( " ", at );

		if ( end < 0 )
			end = from.size ( );

		stock::text word = from.part ( at, end - at );
		int32_t sign = word.find ( "=" );
		bool fine = word.empty ( );

		at = end + 1;

		for ( int32_t i = 0; !named && !fine && i < RECIPES_WAYS; i++ ) {

			if ( word != recipes_ways [ i ] )
				continue;

			out.way = static_cast < cut_way > ( i );
			named = true;
			fine = true;

		}

		if ( !fine && named && sign > 0 )
			fine = recipes_word ( word.part ( 0, sign ), word.part ( sign + 1, word.size ( ) - sign - 1 ), out );

		if ( fine )
			continue;

		why = stock::writer ( ).add ( "a cut cannot be read at " ).add ( word ).take ( );

		return false;

	}

	if ( !named )
		why = stock::text ( "a cut has no kind" );

	return named;

}

bool physics::recipes_word ( const stock::text& name, const stock::text& value, cut_step& out ) {

	const char* letters = value.get ( );
	int32_t size = value.size ( );

	auto whole = [ size ] ( const stock::scanned& read ) {

		return read.fine && read.used == size;

	};

	if ( name == "piece" )
		return whole ( stock::scan_number ( letters, size, out.piece ) );

	if ( name == "with" )
		return whole ( stock::scan_number ( letters, size, out.with ) );

	if ( name == "count" )
		return whole ( stock::scan_number ( letters, size, out.count ) );

	if ( name == "seed" )
		return whole ( stock::scan_natural ( letters, size, out.seed ) );

	if ( name == "uneven" )
		return whole ( stock::scan_real ( letters, size, out.uneven ) );

	if ( name == "shift" )
		return whole ( stock::scan_real ( letters, size, out.shift ) );

	if ( name == "along" )
		return recipes_vector ( value, out.along );

	if ( name == "at" )
		return recipes_vector ( value, out.at );

	return name == "size" && recipes_vector ( value, out.size );

}

bool physics::recipes_vector ( const stock::text& from, stock::vector3& out ) {

	float* parts [ 3 ] = { &out.x, &out.y, &out.z };
	int32_t at = 0;

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::scanned read = stock::scan_real ( from.get ( ) + at, from.size ( ) - at, *parts [ i ] );

		at += read.used;

		if ( !read.fine || ( i < 2 ? at == from.size ( ) || from [ at ] != ',' : at != from.size ( ) ) )
			return false;

		at++;

	}

	return true;

}

stock::text physics::recipes_write ( const stock::list < cut_step >& steps ) {

	stock::writer out;

	for ( const cut_step& step : steps ) {

		out.add ( out.empty ( ) ? "" : "; " );
		recipes_write_step ( step, out );

	}

	return out.take ( );

}

void physics::recipes_write_step ( const cut_step& step, stock::writer& out ) {

	bool lines = step.way == cut_way::SLABS || step.way == cut_way::WEDGES;

	out.add ( recipes_ways [ static_cast < int32_t > ( step.way ) ] );

	if ( step.piece >= 0 )
		out.add ( " piece=" ).number ( step.piece );

	if ( step.way == cut_way::JOIN )
		out.add ( " with=" ).number ( step.with );

	if ( step.way == cut_way::SHARDS || lines )
		out.add ( " count=" ).number ( step.count );

	if ( step.way == cut_way::SHARDS || ( lines && step.uneven > 0.0f ) )
		out.add ( " seed=" ).natural ( step.seed );

	if ( step.way != cut_way::SHARDS && step.way != cut_way::JOIN )
		recipes_write_vector ( "along", step.along, out );

	if ( step.way == cut_way::KNIFE || step.way == cut_way::WEDGES )
		recipes_write_vector ( "at", step.at, out );

	if ( step.way == cut_way::BRICKS ) {

		recipes_write_vector ( "size", step.size, out );
		recipes_write_value ( step.shift, out.add ( " shift=" ) );

	}

	if ( lines && step.uneven > 0.0f )
		recipes_write_value ( step.uneven, out.add ( " uneven=" ) );

}

void physics::recipes_write_vector ( const char* name, stock::vector3 value, stock::writer& out ) {

	const float parts [ 3 ] = { value.x, value.y, value.z };

	out.letter ( ' ' ).add ( name );

	for ( int32_t i = 0; i < 3; i++ ) {

		out.letter ( i == 0 ? '=' : ',' );
		recipes_write_value ( parts [ i ], out );

	}

}

void physics::recipes_write_value ( float value, stock::writer& out ) {

	int32_t whole = static_cast < int32_t > ( stock::clamp ( value, -RECIPES_WHOLE, RECIPES_WHOLE ) );

	if ( static_cast < float > ( whole ) == value )
		out.number ( whole );
	else
		out.real ( value );

}