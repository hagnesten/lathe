#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

#define NAMES_BUCKETS 4096
#define NAMES_PAGE 65536

namespace stock {

	struct name_entry {

		const name_entry* next = nullptr;
		uint64_t hash = 0;
		const char* words = nullptr;
		int32_t size = 0;

	};

	struct name_table {

		atomic < const name_entry* > first [ NAMES_BUCKETS ];
		spin making;
		uint8_t* room = nullptr;
		int64_t left = 0;

	};

	extern name_table names_now;

	const name_entry* names_find ( const char* words, int32_t size );

	const name_entry* names_seek ( const name_entry* from, uint64_t hash, const char* words, int32_t size );

	uint8_t* names_room ( int64_t size );

	struct name {

		const name_entry* at = nullptr;

		name ( ) = default;

		name ( const char* words );

		name ( const text& words );

		bool empty ( ) const {

			return !at;

		}

		const char* get ( ) const {

			return at ? at->words : "";

		}

		int32_t size ( ) const {

			return at ? at->size : 0;

		}

		bool operator == ( const name& other ) const {

			return at == other.at;

		}

	};

}