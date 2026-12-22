#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define STOPPING_WAIT 4000

namespace os {

	extern stock::atomic < bool > stopping_now;

	void stopping_begin ( );

	bool stopping_asked ( );

}