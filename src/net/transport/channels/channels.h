#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "net/transport/fragments/fragments.h"

#define CHANNELS_WINDOW 1024
#define CHANNELS_COUNT 3
#define CHANNELS_TAG_KIND 0x03
#define CHANNELS_TAG_PARTS 0x04
#define CHANNELS_TAG_UNUSED 0xF8

namespace net {

	enum class channel : uint8_t {

		UNRELIABLE,
		SEQUENCED,
		RELIABLE

	};

	enum class take_result : uint8_t {

		FINE,
		DUPLICATE,
		BROKEN

	};

	struct reliable_slot {

		bool used = false;
		bool acked = false;
		uint16_t id = 0;
		uint16_t part = 0;
		uint16_t parts = 1;
		int64_t last_sent = 0;
		int32_t sends = 0;
		stock::list < uint8_t > bytes;

	};

	struct reliable_part {

		uint16_t part = 0;
		uint16_t parts = 1;
		stock::list < uint8_t > bytes;

	};

	struct reliable_sender {

		stock::list < reliable_slot > slots;
		stock::list < reliable_part > backlog;
		int32_t backlog_read = 0;
		uint16_t next_id = 0;
		uint16_t oldest = 0;
		int64_t resent = 0;

	};

	struct reliable_receiver {

		stock::list < reliable_slot > slots;
		uint16_t next = 0;
		fragment_assembly assembly;

	};

	struct sequenced_sender {

		uint16_t next = 0;
		bool waiting = false;
		stock::list < uint8_t > bytes;

	};

	struct sequenced_receiver {

		uint16_t last = 0;
		bool any = false;

	};

	struct delivered {

		channel on = channel::UNRELIABLE;
		stock::list < uint8_t > bytes;

	};

	void reliable_start ( reliable_sender& of );

	void reliable_start ( reliable_receiver& of );

	bool reliable_queue ( reliable_sender& into, const uint8_t* bytes, int32_t size, int32_t most );

	void reliable_admit ( reliable_sender& of );

	void reliable_acked ( reliable_sender& of, uint16_t id );

	int32_t reliable_waiting ( const reliable_sender& of );

	take_result reliable_take ( reliable_receiver& into, uint16_t id, uint16_t part, uint16_t parts, const uint8_t* bytes, int32_t size, int32_t most, stock::list < delivered >& out );

	bool sequenced_take ( sequenced_receiver& into, uint16_t sequence );

	int32_t channel_message_size ( channel on, bool parted, uint16_t part, uint16_t parts, int32_t size );

}