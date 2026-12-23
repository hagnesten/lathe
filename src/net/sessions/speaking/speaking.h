#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "stock/containers/list/list.h"

#define SPEAKING_BYTES_LEAST 24
#define SPEAKING_BYTES_MOST 240
#define SPEAKING_FRAME_SECONDS ( 512.0 / 24000.0 )
#define SPEAKING_FRAMES_SECOND 50.0
#define SPEAKING_BURST 16.0
#define SPEAKING_WAITING_MOST 256

namespace net {

	struct spoken {

		int32_t slot = -1;
		uint32_t number = 0;
		uint8_t away = 0;
		stock::list < uint8_t > bytes;

	};

	struct speaking_rules {

		int32_t bytes = 0;
		float range = 0.0f;
		int32_t heard = 128;

	};

	struct seat_voice {

		uint32_t talks = 1;
		uint32_t hears = 1;
		double left = SPEAKING_BURST;
		int64_t at = 0;

	};

	void speaking_write ( const spoken& one, stock::pack_writer& out );

	bool speaking_read ( stock::pack_reader& in, spoken& out );

	bool speaking_takes ( seat_voice& of, int64_t now );

}