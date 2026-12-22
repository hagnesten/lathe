#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "world/world/world.h"
#include "physics/geometry/shapes/shapes.h"

#define MEETING_NAME_MOST 32
#define MEETING_NONE -1

namespace play {

	struct meeting_rules {

		stock::text names [ SHAPES_LAYERS ];
		uint32_t apart [ SHAPES_LAYERS ] = { };

	};

	bool meeting_plain ( const meeting_rules& of );

	bool meeting_used ( const meeting_rules& of, int32_t layer );

	stock::text meeting_label ( const meeting_rules& of, int32_t layer );

	int32_t meeting_find ( const meeting_rules& of, const stock::text& layer );

	bool meeting_name ( meeting_rules& of, int32_t layer, const stock::text& name, stock::text& why );

	void meeting_part ( meeting_rules& of, int32_t a, int32_t b, bool apart );

	void meeting_write ( const meeting_rules& of, stock::lines_writer& out );

	bool meeting_read ( const stock::lines_document& document, int32_t line, meeting_rules& out, stock::text& why );

	void meeting_apply ( const meeting_rules& of, world::world& in );

}