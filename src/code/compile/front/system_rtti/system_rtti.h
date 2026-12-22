#pragma once

#include "code/compile/front/unit/unit.h"

#define SYSTEM_RTTI_SKIP 16
#define SYSTEM_RTTI_CAST "__dynamic_cast"
#define SYSTEM_RTTI_CONST 0x01
#define SYSTEM_RTTI_VOLATILE 0x02
#define SYSTEM_RTTI_UNFINISHED 0x08
#define SYSTEM_RTTI_UNFINISHED_CLASS 0x10
#define SYSTEM_RTTI_NOEXCEPT 0x40
#define SYSTEM_RTTI_REPEATS 1
#define SYSTEM_RTTI_SHARES 2
#define SYSTEM_RTTI_VIRTUAL 1
#define SYSTEM_RTTI_PUBLIC 2

namespace code {

	struct system_rtti_paths {

		stock::list < int32_t > plain;
		stock::list < int32_t > shared;
		uint32_t flags = 0;

	};

	int32_t system_rtti_type ( translation& t, int32_t type );

	bool system_rtti_unfinished ( translation& t, int32_t type );

	const char* system_rtti_kind ( const translation& t, int32_t type );

	bool system_rtti_single ( const translation& t, int32_t record_index );

	void system_rtti_shape ( const translation& t, int32_t record_index, system_rtti_paths& out );

	void system_rtti_class ( translation& t, int32_t symbol, int32_t record_index );

	void system_rtti_pointer ( translation& t, int32_t symbol, int32_t type );

	void system_rtti_start ( translation& t, int32_t symbol, int64_t size, bool local );

	int32_t system_rtti_name ( translation& t, int32_t type, bool local );

	void system_rtti_number ( translation& t, int32_t symbol, int64_t at, uint32_t value );

	int32_t system_rtti_of ( translation& t, int32_t address );

	int32_t system_rtti_whole ( translation& t, int32_t address );

	int32_t system_rtti_cast ( translation& t, int32_t address, int32_t source, int32_t target );

}