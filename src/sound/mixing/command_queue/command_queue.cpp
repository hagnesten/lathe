#include "sound/mixing/command_queue/command_queue.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

sound::command_queue::~command_queue ( ) {

	clear ( );

}

bool sound::command_queue::make ( int32_t wanted ) {

	clear ( );

	if ( wanted < 1 )
		return false;

	room = wanted;
	slots = static_cast < mixer_command* > ( stock::allocate ( room * static_cast < int64_t > ( sizeof ( mixer_command ) ), stock::memory_tag::SOUND ) );

	for ( int64_t i = 0; i < room; i++ )
		stock::construct < mixer_command > ( slots + i );

	head.store ( 0 );
	tail.store ( 0 );

	return true;

}

void sound::command_queue::clear ( ) {

	stock::release ( slots );
	slots = nullptr;
	room = 0;
	head.store ( 0 );
	tail.store ( 0 );

}

bool sound::command_queue::push ( const mixer_command& command ) {

	stock::spin_hold hold ( producers );
	int64_t end = tail.load ( );

	if ( room == 0 || end - head.load ( ) >= room )
		return false;

	slots [ end % room ] = command;
	tail.store ( end + 1 );

	return true;

}

bool sound::command_queue::pop ( mixer_command& command ) {

	int64_t begin = head.load ( );

	if ( begin == tail.load ( ) )
		return false;

	command = slots [ begin % room ];
	head.store ( begin + 1 );

	return true;

}

int64_t sound::command_queue::waiting ( ) const {

	return tail.load ( ) - head.load ( );

}