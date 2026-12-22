#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/files/packets/packets.h"
#include "sound/sources/supply/supply.h"

#define IVF_HEAD 32
#define IVF_FRAME_HEAD 12

namespace films {

	bool ivf_is ( const uint8_t* bytes, int64_t size );

	bool ivf_open ( const sound::supply& from, track_set& out, stock::text& why );

}