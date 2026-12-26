#include "code/compile/back/arm64/arm_unwinding/arm_unwinding.h"
#include "code/compile/back/arm64/arm_rules/arm_rules.h"
#include "code/compile/back/assemble/assemble.h"

code::arm_unwinding_step code::arm_unwinding_one ( uint8_t value ) {

	arm_unwinding_step made;

	made.bytes [ 0 ] = value;

	return made;

}

code::arm_unwinding_step code::arm_unwinding_grown ( int64_t size ) {

	int64_t parts = size / 16;
	arm_unwinding_step made;

	if ( parts < 32 )
		return arm_unwinding_one ( static_cast < uint8_t > ( parts ) );

	made.count = parts < 2048 ? 2 : 4;
	made.bytes [ 0 ] = static_cast < uint8_t > ( parts < 2048 ? 0xC0 | parts >> 8 : 0xE0 );

	for ( int32_t i = 1; i < made.count; i++ )
		made.bytes [ i ] = static_cast < uint8_t > ( parts >> ( ( made.count - 1 - i ) * 8 ) );

	return made;

}

code::arm_unwinding_step code::arm_unwinding_saved ( int32_t first, int32_t second, int64_t offset, bool pushed ) {

	bool lanes = first >= ARM_V0;
	uint32_t reg = static_cast < uint32_t > ( lanes ? first - ARM_V8 : first - ARM_X19 );
	uint32_t place = static_cast < uint32_t > ( offset / 8 - ( pushed ? 1 : 0 ) );
	arm_unwinding_step made;

	if ( first == ARM_X29 )
		return arm_unwinding_one ( static_cast < uint8_t > ( ( pushed ? 0x80u : 0x40u ) | place ) );

	uint32_t code = ( lanes ? second >= 0 ? 0xD800u : 0xDC00u : second >= 0 ? 0xC800u : 0xD000u ) | reg << 6 | place;

	made.count = 2;
	made.bytes [ 0 ] = static_cast < uint8_t > ( code >> 8 );
	made.bytes [ 1 ] = static_cast < uint8_t > ( code );

	return made;

}

bool code::arm_unwinding_write ( const stock::list < arm_unwinding_step >& entry, const stock::list < arm_unwinding_step >& leaving, const stock::list < int32_t >& places, int64_t code_size, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > codes;

	out.clear ( );

	if ( entry.empty ( ) )
		return true;

	for ( int32_t i = entry.count ( ) - 1; i >= 0; i-- )
		codes.add ( entry [ i ].bytes, entry [ i ].count );

	codes.push ( ARM_UNWINDING_END );

	int32_t start = codes.count ( );

	for ( const arm_unwinding_step& one : leaving )
		codes.add ( one.bytes, one.count );

	codes.push ( ARM_UNWINDING_END );

	while ( codes.count ( ) % 4 != 0 )
		codes.push ( ARM_UNWINDING_NOTHING );

	uint32_t words = static_cast < uint32_t > ( codes.count ( ) / 4 );
	uint32_t count = static_cast < uint32_t > ( places.count ( ) );
	bool is_short = words <= ARM_UNWINDING_SHORT_COUNT && count <= ARM_UNWINDING_SHORT_COUNT;

	if ( code_size / 4 > ARM_UNWINDING_MOST_INSTRUCTIONS || count > ARM_UNWINDING_MOST_PLACES || words > ARM_UNWINDING_MOST_WORDS )
		return false;

	assemble_push32 ( out, static_cast < uint32_t > ( code_size / 4 ) | ( is_short ? count << 22 | words << 27 : 0u ) );

	if ( !is_short )
		assemble_push32 ( out, count | words << 16 );

	for ( int32_t place : places )
		assemble_push32 ( out, static_cast < uint32_t > ( place / 4 ) | static_cast < uint32_t > ( start ) << 22 );

	out.add ( codes.data ( ), codes.count ( ) );

	return true;

}