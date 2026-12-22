#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/types/types.h"

#define CATALOG_NONE -1
#define CATALOG_FIELDS_MOST 512
#define CATALOG_ROTATION_BITS 15

namespace net {

	enum class net_codec : uint8_t {

		INTEGER,
		BOOLEAN,
		QUANTIZED,
		RAW32,
		RAW64,
		ENTITY,
		ROTATION

	};

	struct net_field {

		int32_t offset = 0;
		net_codec codec = net_codec::INTEGER;
		uint8_t size = 4;
		bool is_signed = true;
		double step = 0.0;

	};

	struct net_type {

		int32_t type = TYPES_NONE;
		stock::text name;
		int32_t size = 0;
		stock::list < net_field > fields;

	};

	struct net_event {

		int32_t type = TYPES_NONE;
		stock::text name;
		int32_t size = 0;
		uint8_t flow = TYPES_FLOW_NONE;
		bool unreliable = false;
		int32_t sender = -1;
		int32_t target = -1;
		int32_t guess = -1;
		stock::text needs;

	};

	struct net_catalog {

		stock::list < net_type > types;
		stock::list < int32_t > by_world;
		stock::list < net_event > events;
		stock::list < int32_t > events_by_world;
		uint64_t hash = 0;
		bool guessing = false;
		int32_t net_entity = TYPES_NONE;
		int32_t net_input = TYPES_NONE;
		int32_t network = TYPES_NONE;

	};

	void catalog_build ( const world::type_registry& types, net_catalog& out );

	void catalog_fields ( const world::type_registry& types, const world::type_record& record, int32_t base, bool whole, float step, net_type& into );

	void catalog_leaf ( const world::type_registry& types, const world::field_record& field, int32_t offset, float step, net_type& into );

	bool catalog_wanted ( const world::type_record& record );

	int32_t catalog_of ( const net_catalog& catalog, int32_t world_type );

	int32_t catalog_event_of ( const net_catalog& catalog, int32_t world_type );

	int32_t catalog_int_field ( const world::type_record& record, const char* name );

}