#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/numbers/random/random.h"
#include "os/network/addresses/addresses.h"
#include "net/transport/wires/wires.h"

#define SIMULATOR_QUEUE_MOST 1000000000ll

namespace net {

	struct sim_settings {

		int64_t delay = 0;
		int64_t jitter = 0;
		float loss = 0.0f;
		float duplicate = 0.0f;
		float reorder = 0.0f;
		int64_t rate = 0;
		int64_t queue_most = SIMULATOR_QUEUE_MOST;
		uint64_t seed = 1;

	};

	struct sim_held {

		int64_t due = 0;
		uint64_t order = 0;
		os::net_address to;
		stock::list < uint8_t > bytes;

	};

	struct sim_counts {

		int64_t sent = 0;
		int64_t lost = 0;
		int64_t duplicated = 0;
		int64_t reordered = 0;
		int64_t capped = 0;
		int64_t delivered = 0;

	};

	struct simulator {

		sim_settings settings;
		bool on = false;
		stock::random_state random;
		stock::list < sim_held > held;
		int64_t link_free = 0;
		uint64_t next_order = 0;
		sim_counts counts;

	};

	void sim_start ( simulator& of, const sim_settings& settings );

	void sim_stop ( simulator& of );

	bool sim_is_quiet ( const sim_settings& settings );

	void sim_send ( simulator& of, int64_t now, const os::net_address& to, const uint8_t* bytes, int32_t size );

	void sim_hold ( simulator& of, int64_t due, const os::net_address& to, const uint8_t* bytes, int32_t size );

	int32_t sim_flush ( simulator& of, int64_t now, net_wire& out );

	int64_t sim_next_due ( const simulator& of );

}