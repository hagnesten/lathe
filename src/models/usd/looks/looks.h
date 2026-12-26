#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/usd/scene/scene.h"

#define LOOKS_FOLLOW_MOST 8
#define LOOKS_NAMES 4

namespace models {

	struct looks_input {

		stock::text prim;
		stock::text name;

	};

	looks_input looks_split ( const stock::text& path );

	bool looks_follow ( const usd_scene& in, looks_input& at );

	bool looks_number ( const usd_scene& in, const stage_prim& shader, const char* const* names, usd_value& out );

	int32_t looks_reader ( const usd_scene& in, const looks_input& from, int32_t depth );

	stock::text looks_picture ( const usd_scene& in, const stage_prim& shader, const char* const* names, int32_t& reader );

	bool looks_output ( const usd_scene& in, const stage_prim& shader, const char* const* names, const char* output );

	weave_part looks_part ( const usd_scene& in, const stage_prim& shader, const char* const* names );

	void looks_finish ( const usd_scene& in, const stage_prim& shader, gathered_look& out );

	stock::text looks_uv ( const usd_scene& in, const stage_prim& reader );

	stock::text looks_material ( const usd_scene& in, int32_t prim );

	void looks_read ( const usd_scene& in, int32_t material, gathered_look& out, stock::text& uv );

	void looks_paint ( const usd_scene& in, int32_t prim, gathered_look& out );

	int32_t looks_of ( usd_scene& in, int32_t prim, int32_t mesh, model& out );

	void looks_image ( const usd_scene& in, const stock::text& place, model& out );

}