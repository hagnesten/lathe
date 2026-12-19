#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define COMPOSE_HELD 4
#define COMPOSE_OUT 2
#define COMPOSE_PASS -1
#define COMPOSE_MULTI 0xFF20u
#define COMPOSE_DEAD_FIRST 0xFE50u
#define COMPOSE_DEAD_LAST 0xFE8Fu
#define COMPOSE_SPACINGS 13
#define COMPOSE_DEAD_SIZE 507
#define COMPOSE_MARKS_SIZE 24
#define COMPOSE_SPECIAL_SIZE 264

namespace os {

	struct compose_state {

		uint32_t held [ COMPOSE_HELD ] = { };
		int32_t count = 0;
		int32_t node = 0;
		stock::list < uint32_t > waiting;

	};

	extern const uint32_t compose_dead [ COMPOSE_DEAD_SIZE ];

	extern const uint32_t compose_spacing [ COMPOSE_SPACINGS ];

	extern const uint32_t compose_marks [ COMPOSE_MARKS_SIZE ];

	extern const uint32_t compose_special [ COMPOSE_SPECIAL_SIZE ];

	int32_t compose_feed ( compose_state& state, uint32_t keysym, uint32_t* out );

	void compose_reset ( compose_state& state );

	bool compose_dead_key ( uint32_t keysym );

	bool compose_modifier ( uint32_t keysym );

	uint32_t compose_spacing_of ( uint32_t dead );

	uint32_t compose_accent ( uint32_t dead, uint32_t base );

	uint32_t compose_mark ( uint32_t letter );

	int32_t compose_multi ( const uint32_t* keys, int32_t count, uint32_t& made );

}