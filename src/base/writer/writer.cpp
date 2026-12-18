#include "base/writer/writer.h"
#include "base/utf/utf.h"

base::writer& base::writer::add ( const char* from ) {

	return add ( from, length ( from ) );

}

base::writer& base::writer::add ( const char* from, int32_t amount ) {

	letters.add ( from, amount );
	seal ( );

	return *this;

}

base::writer& base::writer::add ( const text& from ) {

	return add ( from.get ( ), from.size ( ) );

}

base::writer& base::writer::letter ( char one ) {

	letters.push ( one );
	seal ( );

	return *this;

}

base::writer& base::writer::repeat ( char one, int32_t times ) {

	for ( int32_t i = 0; i < times; i++ )
		letters.push ( one );

	seal ( );

	return *this;

}

base::writer& base::writer::number ( int64_t value ) {

	if ( value < 0 ) {

		letters.push ( '-' );

		return natural ( 0 - static_cast < uint64_t > ( value ) );

	}

	return natural ( static_cast < uint64_t > ( value ) );

}

base::writer& base::writer::natural ( uint64_t value ) {

	char digits [ 20 ];
	int32_t count = 0;

	for ( uint64_t left = value; left > 0 || count == 0; left /= 10 )
		digits [ count++ ] = static_cast < char > ( '0' + left % 10 );

	while ( count > 0 )
		letters.push ( digits [ --count ] );

	seal ( );

	return *this;

}

base::writer& base::writer::padded ( int64_t value, int32_t width, char fill ) {

	writer made;

	made.number ( value );
	repeat ( fill, width - made.size ( ) );

	return add ( made.get ( ), made.size ( ) );

}

base::writer& base::writer::hex ( uint64_t value, int32_t digits ) {

	const char* marks = "0123456789abcdef";
	int32_t count = digits > 0 ? digits : 1;

	while ( digits <= 0 && count < 16 && ( value >> ( count * 4 ) ) != 0 )
		count++;

	for ( int32_t i = count - 1; i >= 0; i-- )
		letters.push ( marks [ ( value >> ( i * 4 ) ) & 15 ] );

	seal ( );

	return *this;

}

base::writer& base::writer::fixed ( double value, int32_t decimals ) {

	if ( value != value )
		return add ( "nan" );

	if ( value < 0 ) {

		letters.push ( '-' );
		value = -value;

	}

	if ( value > 1.8e19 )
		return add ( "inf" );

	int32_t places = decimals < 0 ? 0 : decimals > 18 ? 18 : decimals;
	uint64_t scale = 1;

	for ( int32_t i = 0; i < places; i++ )
		scale *= 10;

	uint64_t whole = static_cast < uint64_t > ( value );
	double rest = ( value - static_cast < double > ( whole ) ) * static_cast < double > ( scale );
	uint64_t part = static_cast < uint64_t > ( rest );
	double left = rest - static_cast < double > ( part );

	if ( left > 0.5 || ( left == 0.5 && ( part & 1 ) != 0 ) )
		part++;

	if ( part >= scale ) {

		part -= scale;
		whole++;

	}

	natural ( whole );

	if ( places > 0 ) {

		writer digits;

		digits.natural ( part );
		letters.push ( '.' );
		repeat ( '0', places - digits.size ( ) );
		add ( digits.get ( ), digits.size ( ) );

	}

	return *this;

}

base::writer& base::writer::code ( uint32_t point ) {

	char bytes [ 4 ];

	return add ( bytes, utf8_write ( point, bytes ) );

}

const char* base::writer::get ( ) const {

	return letters.data ( ) ? letters.data ( ) : "";

}

int32_t base::writer::size ( ) const {

	return letters.count ( );

}

bool base::writer::empty ( ) const {

	return letters.empty ( );

}

void base::writer::clear ( ) {

	letters.clear ( );
	seal ( );

}

void base::writer::seal ( ) {

	letters.reserve ( letters.count ( ) + 1 );
	letters.data ( ) [ letters.count ( ) ] = 0;

}

base::text base::writer::take ( ) const {

	return text ( get ( ), size ( ) );

}