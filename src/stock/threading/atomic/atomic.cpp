#include "stock/threading/atomic/atomic.h"
#include "os/threading/threads/threads.h"

bool stock::spin_pause ( int32_t& tries ) {

	if ( tries < SPIN_TRIES ) {

		tries++;
		cpu_rest ( );

		return false;

	}

	os::thread_yield ( );

	return true;

}