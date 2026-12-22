#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/figures/figures.h"

#define STATES_TYPES_MOST 64
#define STATES_VALUES_MOST 4096
#define STATES_ROTATION_SCALE 32767.0
#define STATES_QUANTA_MOST 4611686018427387904.0

namespace net {

	struct id_map {

		stock::table < uint64_t, uint32_t > to_net;
		stock::table < uint32_t, uint64_t > to_local;

	};

	struct entity_state {

		stock::list < uint16_t > types;
		stock::list < int64_t > values;
		figure acting;

	};

	uint32_t ids_net ( const id_map& ids, world::entity which );

	world::entity ids_local ( const id_map& ids, uint32_t net );

	void ids_set ( id_map& ids, world::entity which, uint32_t net );

	void ids_drop ( id_map& ids, uint32_t net );

	void state_read ( const world::world& in, const net_catalog& catalog, world::entity which, const id_map& ids, entity_state& out );

	bool state_same ( const entity_state& a, const entity_state& b );

	bool state_same_parts ( const entity_state& a, const entity_state& b );

	bool state_close ( const net_catalog& catalog, const entity_state& a, const entity_state& b, double close );

	bool state_value_close ( const net_field& field, int64_t a, int64_t b, double close );

	double state_value_real ( const net_field& field, int64_t value );

	double state_rotation_alike ( int64_t a, int64_t b );

	int32_t state_values_of ( const net_catalog& catalog, const entity_state& state, int32_t type_at );

	void state_write ( world::world& in, const net_catalog& catalog, world::entity which, const entity_state& state, const id_map& ids );

	int64_t state_value_read ( const uint8_t* cell, const net_field& field, const id_map& ids );

	void state_value_write ( uint8_t* cell, const net_field& field, int64_t value, const id_map& ids );

	int64_t state_rotation_pack ( const float* q );

	void state_rotation_unpack ( int64_t packed, float* q );

	int64_t state_quantize ( double value, double step );

	void state_encode ( stock::pack_writer& out, const net_catalog& catalog, const entity_state& now, const entity_state* base );

	bool state_decode ( stock::pack_reader& in, const net_catalog& catalog, const entity_state* base, entity_state& out );

	void state_put_value ( stock::pack_writer& out, const net_field& field, int64_t value, const int64_t* old );

	int64_t state_take_value ( stock::pack_reader& in, const net_field& field, const int64_t* old );

}