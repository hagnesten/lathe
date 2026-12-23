#pragma once

#include "os/devices/pads/pad_hub/pad_hub.h"
#include "os/threading/events/events.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define PAD_READER_MOST 1024
#define PAD_READER_PAUSE 1000000ll
#define PAD_READER_IDLE 50000000ll
#define PAD_READER_KEPT 500000000ll

namespace os {

	struct pad_readings {

		stock::list < pad_report > reports;
		pad_report latest [ PAD_HUB_SEATS ];

	};

	struct pad_wish {

		float low = 0.0f;
		float high = 0.0f;
		int64_t lasting = 0;
		bool asked = false;
		pad_dress dress;
		bool dressed = false;
		int64_t dressed_at = 0;

	};

	struct pad_reader {

		pad_hub hub;
		lock guard;
		pad_readings waiting;
		pad_wish wishes [ PAD_HUB_SEATS ];
		thread runner;
		once_event ending;

	};

	bool pads_reading_start ( pad_reader& of );

	void pads_reading_stop ( pad_reader& of );

	void pads_reading_run ( void* given );

	void pads_reading_poll ( pad_reader& of, int64_t now );

	void pads_reading_take ( pad_reader& of, pad_readings& out );

	void pads_reading_shake ( pad_reader& of, int32_t seat, float low, float high, int64_t lasting );

	void pads_reading_dress ( pad_reader& of, int32_t seat, const pad_dress& dress );

	void pads_reading_grant ( pad_reader& of, int64_t now );

}