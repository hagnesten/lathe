#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/files/packets/packets.h"
#include "sound/sources/supply/supply.h"

#define IVF_HEAD 32
#define IVF_FRAME_HEAD 12
#define IVF_BEGIN 512

namespace films {

	bool ivf_is ( const uint8_t* bytes, int64_t size );

	struct ivf_reading {

		track_window from;
		track_set* out = nullptr;
		double per = 1.0;
		double rate = 1.0;
		int64_t at = 0;
		bool done = false;

	};

	bool ivf_open ( ivf_reading& of, const sound::supply& from, track_set& out, stock::text& why );

	void ivf_grow ( ivf_reading& of, int64_t until );

}