#pragma once

#include "stock/essentials/integers/integers.h"

#define ACKS_BITS 32
#define ACKS_RECORDS 256
#define ACKS_RELIABLE_MOST 48
#define ACKS_RTT_ASSUMED 100000000ll
#define ACKS_RESEND_LEAST 20000000ll
#define ACKS_RESEND_MOST 1000000000ll
#define ACKS_LOSS_LEAST 60000000ll
#define ACKS_LOSS_SMOOTHING 0.05
#define ACKS_RTT_SMOOTHING 0.125
#define ACKS_SPREAD_SMOOTHING 0.25

namespace net {

	struct received_window {

		uint16_t latest = 0;
		uint32_t bits = 0;
		bool any = false;

	};

	struct sent_record {

		uint16_t sequence = 0;
		bool used = false;
		bool acked = false;
		bool lost = false;
		bool eliciting = false;
		int64_t time = 0;
		int32_t size = 0;
		int32_t reliable_count = 0;
		uint16_t reliable [ ACKS_RELIABLE_MOST ] = { };

	};

	struct rtt_state {

		double smooth = 0.0;
		double spread = 0.0;
		bool known = false;
		double loss = 0.0;
		int64_t lost = 0;
		int64_t acked = 0;

	};

	bool sequence_newer ( uint16_t a, uint16_t b );

	bool received_note ( received_window& window, uint16_t sequence );

	bool received_seen ( const received_window& window, uint16_t sequence );

	void rtt_note ( rtt_state& state, int64_t sample );

	void loss_note ( rtt_state& state, bool lost );

	int64_t rtt_value ( const rtt_state& state );

	int64_t rtt_resend_wait ( const rtt_state& state );

	int64_t rtt_loss_wait ( const rtt_state& state, int64_t keep_alive );

}