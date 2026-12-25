#pragma once

#include "workshop/comparing/comparing.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

#define CONTRASTING_SCENE ".scene"
#define CONTRASTING_PATTERN ".pattern"
#define CONTRASTING_WIRES ".wires"
#define CONTRASTING_MACHINE ".machine"
#define CONTRASTING_LAYERS "layers"
#define CONTRASTING_WHOLE "Machine"
#define CONTRASTING_ORDER_SHIFT 48

namespace workshop {

	struct contrasting_reading {

		const stock::json_document* from = nullptr;
		stock::list < compared_entity >* out = nullptr;

	};

	bool contrasting_can ( const stock::text& file );

	bool contrasting_entities ( const stock::text& file );

	bool contrasting_numbered ( const stock::text& file );

	bool contrasting_read ( const stock::text& file, const char* letters, int32_t size, stock::list < compared_entity >& out, stock::text& why );

	void contrasting_wires ( const char* letters, int32_t size, stock::list < compared_entity >& out );

	bool contrasting_machine ( const char* letters, int32_t size, stock::list < compared_entity >& out, stock::text& why );

	bool contrasting_holds_parts ( const contrasting_reading& r, int32_t node );

	void contrasting_object ( const contrasting_reading& r, int32_t node, const stock::text& name, const stock::text& within, bool splits );

	void contrasting_items ( const contrasting_reading& r, int32_t node, const stock::text& within );

	stock::text contrasting_called ( const contrasting_reading& r, int32_t item, const char* key );

	uint64_t contrasting_id ( const contrasting_reading& r, const stock::text& name );

}