#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"

#define DEDICATED_PORT 27015
#define DEDICATED_CLIENTS 16
#define DEDICATED_REPORT_EVERY 10000000000ll
#define DEDICATED_BEHIND_MOST 1000000000ll

namespace program {

	int32_t dedicated_run ( const stock::list < stock::text >& arguments );

	bool dedicated_address ( const stock::list < stock::text >& arguments, os::net_address& out, stock::text& why );

}