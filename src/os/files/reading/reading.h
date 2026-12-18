#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"

#define READING_IN_FLIGHT 32
#define READING_IN_FLIGHT_MOST 256
#define READING_PIECE 0x40000000ll
#define READING_BATCH 64
#define READING_FOREVER -1ll

namespace os {

	enum class read_phase : int32_t {

		FREE,
		WAITING,
		RUNNING,
		FINISHED

	};

	struct read_result {

		file_error error = file_error::NONE;
		int64_t got = 0;
		int64_t order = 0;

	};

	struct read_job {

		uint8_t* into = nullptr;
		int64_t offset = 0;
		int64_t size = 0;
		int64_t done = 0;
		int64_t queued = 0;
		int32_t file = -1;
		int32_t priority = 0;
		int32_t slot = -1;
		uint32_t generation = 1;
		read_phase phase = read_phase::FREE;
		bool canceling = false;
		read_result result;

	};

	struct reading_state;

	struct file_reader {

		reading_state* state = nullptr;

		file_reader ( ) = default;

		file_reader ( const file_reader& ) = delete;

		~file_reader ( );

		file_reader& operator = ( const file_reader& ) = delete;

		file_error start ( int32_t in_flight = READING_IN_FLIGHT );

		void stop ( );

		bool running ( ) const;

		file_error open ( const stock::text& path, int32_t& file, bool uncached = false );

		file_error close ( int32_t file );

		file_error file_size ( int32_t file, int64_t& out ) const;

		file_error queue ( int32_t file, int64_t offset, void* into, int64_t size, int32_t priority, uint64_t& ticket );

		bool poll ( uint64_t ticket, read_result& out );

		bool wait ( uint64_t ticket, read_result& out, int64_t limit = READING_FOREVER );

		bool cancel ( uint64_t ticket );

		int32_t pump ( int64_t limit );

		int32_t unfinished ( ) const;

		read_job* find ( uint64_t ticket );

		void issue ( );

		bool send ( int32_t job );

		void finish ( int32_t job, file_error error );

		void settle ( int32_t slot, file_error error, int64_t got );

	};

}