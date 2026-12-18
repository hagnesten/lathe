#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define ENTITIES_NOWHERE -1

namespace world {

	struct entity {

		uint32_t index = 0;
		uint32_t generation = 0;

		bool valid ( ) const {

			return generation != 0;

		}

		bool operator == ( const entity& other ) const {

			return index == other.index && generation == other.generation;

		}

		bool operator != ( const entity& other ) const {

			return !( *this == other );

		}

	};

	struct entity_slot {

		uint32_t generation = 1;
		bool alive = false;
		int32_t table = ENTITIES_NOWHERE;
		int32_t chunk = ENTITIES_NOWHERE;
		int32_t row = ENTITIES_NOWHERE;

	};

	struct entity_table {

		stock::list < entity_slot > slots;
		stock::list < uint32_t > free;
		int32_t alive = 0;

	};

	entity entities_create ( entity_table& table );

	bool entities_alive ( const entity_table& table, entity which );

	entity_slot* entities_slot ( entity_table& table, entity which );

	const entity_slot* entities_slot ( const entity_table& table, entity which );

	bool entities_destroy ( entity_table& table, entity which );

	entity entities_at ( const entity_table& table, uint32_t index );

	uint64_t entity_bits ( entity which );

	entity entity_from_bits ( uint64_t bits );

}