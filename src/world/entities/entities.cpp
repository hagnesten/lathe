#include "world/entities/entities.h"

world::entity world::entities_create ( entity_table& table ) {

	uint32_t index = 0;

	if ( !table.free.empty ( ) ) {

		index = table.free.back ( );
		table.free.pop ( );

	} else {

		index = static_cast < uint32_t > ( table.slots.count ( ) );
		table.slots.push ( entity_slot ( ) );

	}

	entity_slot& slot = table.slots [ static_cast < int32_t > ( index ) ];

	slot.alive = true;
	slot.table = ENTITIES_NOWHERE;
	slot.chunk = ENTITIES_NOWHERE;
	slot.row = ENTITIES_NOWHERE;
	table.alive++;

	return { index, slot.generation };

}

bool world::entities_alive ( const entity_table& table, entity which ) {

	return entities_slot ( table, which ) != nullptr;

}

world::entity_slot* world::entities_slot ( entity_table& table, entity which ) {

	int32_t at = static_cast < int32_t > ( which.index );

	if ( !which.valid ( ) || which.index >= static_cast < uint32_t > ( table.slots.count ( ) ) )
		return nullptr;

	entity_slot& slot = table.slots [ at ];

	return slot.alive && slot.generation == which.generation ? &slot : nullptr;

}

const world::entity_slot* world::entities_slot ( const entity_table& table, entity which ) {

	int32_t at = static_cast < int32_t > ( which.index );

	if ( !which.valid ( ) || which.index >= static_cast < uint32_t > ( table.slots.count ( ) ) )
		return nullptr;

	const entity_slot& slot = table.slots [ at ];

	return slot.alive && slot.generation == which.generation ? &slot : nullptr;

}

bool world::entities_destroy ( entity_table& table, entity which ) {

	entity_slot* slot = entities_slot ( table, which );

	if ( !slot )
		return false;

	slot->alive = false;
	slot->generation = slot->generation + 1 == 0 ? 1 : slot->generation + 1;
	slot->table = ENTITIES_NOWHERE;
	slot->chunk = ENTITIES_NOWHERE;
	slot->row = ENTITIES_NOWHERE;
	table.free.push ( which.index );
	table.alive--;

	return true;

}

world::entity world::entities_at ( const entity_table& table, uint32_t index ) {

	if ( index >= static_cast < uint32_t > ( table.slots.count ( ) ) )
		return entity ( );

	const entity_slot& slot = table.slots [ static_cast < int32_t > ( index ) ];

	return slot.alive ? entity { index, slot.generation } : entity ( );

}

uint64_t world::entity_bits ( entity which ) {

	return ( static_cast < uint64_t > ( which.generation ) << 32 ) | which.index;

}

world::entity world::entity_from_bits ( uint64_t bits ) {

	return { static_cast < uint32_t > ( bits ), static_cast < uint32_t > ( bits >> 32 ) };

}