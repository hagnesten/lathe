#include "play/computers/computers.h"

play::computer play::computers_now ( ) {

	computer made;
	gpu::device on = gpu::device_now ( );

	if ( !gpu::device_valid ( on ) )
		return made;

	const gpu::adapter& card = gpu::device_adapter ( on );

	made.card = card.kind;
	made.name = card.name;
	made.memory = static_cast < double > ( card.memory_bytes ) / COMPUTERS_GIGABYTE;

	return made;

}

uint32_t play::computers_level ( const computer& of ) {

	if ( of.card != gpu::adapter_kind::DISCRETE )
		return lathe::QUALITY_3D_LOW;

	return of.memory >= COMPUTERS_HIGH_MEMORY ? lathe::QUALITY_3D_HIGH : lathe::QUALITY_3D_MEDIUM;

}

bool play::computers_named ( const char* name, const char* part ) {

	for ( int32_t at = 0; name [ at ]; at++ ) {

		int32_t same = 0;

		while ( part [ same ] && stock::lower ( name [ at + same ] ) == stock::lower ( part [ same ] ) )
			same++;

		if ( !part [ same ] )
			return true;

	}

	return !part [ 0 ];

}

bool play::computers_fit ( const computer& of, const lathe::quality_for& rule, const char* name ) {

	bool own = of.card == gpu::adapter_kind::DISCRETE;

	if ( ( rule.card == lathe::QUALITY_FOR_OWN && !own ) || ( rule.card == lathe::QUALITY_FOR_SHARED && own ) )
		return false;

	if ( rule.system != lathe::QUALITY_FOR_EVERY && rule.system != of.system )
		return false;

	if ( rule.memory_least > 0.0f && of.memory < static_cast < double > ( rule.memory_least ) - COMPUTERS_MEMORY_SLACK )
		return false;

	if ( rule.memory_most > 0.0f && of.memory > static_cast < double > ( rule.memory_most ) + COMPUTERS_MEMORY_SLACK )
		return false;

	return computers_named ( of.name.get ( ), name );

}