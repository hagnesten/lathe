#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "world/types/types.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/states/states.h"

#define TRACING_KEPT 256

namespace net {

	struct traced_field {

		uint16_t type = 0;
		uint16_t field = 0;
		int64_t guessed = 0;
		int64_t told = 0;
		bool close = false;

	};

	enum class trace_ruling : uint8_t {

		RIGHT,
		WRONG,
		OTHER_PARTS,
		OTHER_PARENT,
		OTHER_ACTION,
		NOT_GUESSED

	};

	struct traced_tick {

		int64_t tick = 0;
		uint32_t net = 0;
		trace_ruling ruling = trace_ruling::RIGHT;
		stock::list < traced_field > fields;
		double moved = 0.0;
		int32_t again = 0;

	};

	struct guess_trace {

		bool on = false;
		stock::list < traced_tick > kept;

	};

	void tracing_add ( guess_trace& of, const net_catalog& catalog, int64_t tick, const entity_state* guessed, const entity_state& told, bool acts_alike, double close );

	const traced_tick* tracing_at ( const guess_trace& of, int64_t tick );

	const traced_field* tracing_worst ( const net_catalog& catalog, const traced_tick& of );

	double tracing_apart ( const net_field& field, int64_t a, int64_t b );

	void tracing_name ( const world::type_registry& types, const net_type& in, int32_t field, stock::writer& out );

	void tracing_path ( const world::type_registry& types, const world::type_record& record, int32_t offset, stock::writer& out );

	void tracing_value ( const net_field& field, int64_t value, stock::writer& out );

}