#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/usd/layer/layer.h"
#include "models/usd/package/package.h"

#define STAGE_LAYERS_MOST 4096
#define STAGE_PRIMS_MOST 1048576
#define STAGE_SITES_MOST 256
#define STAGE_DEEP_MOST 64
#define STAGE_ARCS_MOST 32
#define STAGE_WORK_MOST 1073741824ll
#define STAGE_RATE 24.0
#define STAGE_RATE_MOST 1000000.0
#define STAGE_EARLY 1.0e300

namespace models {

	struct stage_level {

		int32_t layer = -1;
		double offset = 0.0;
		double scale = 1.0;

	};

	struct stage_stack {

		stock::list < stage_level > levels;

	};

	struct stage_site {

		int32_t stack = -1;
		stock::text path;
		stock::text from;
		stock::text to;
		double offset = 0.0;
		double scale = 1.0;

	};

	struct stage_prim {

		stock::text name;
		stock::text path;
		stock::text type;
		int32_t parent = -1;
		bool defined = false;
		bool pattern = false;
		stock::list < int32_t > children;
		stock::list < stage_site > sites;

	};

	struct stage_found {

		int32_t layer = -1;
		double offset = 0.0;
		double scale = 1.0;
		const usd_field* value = nullptr;
		const usd_field* times = nullptr;

	};

	struct stage_arc {

		stage_level level;
		usd_item item;

	};

	struct stage {

		stock::text folder;
		package packed;
		bool boxed = false;
		stock::list < usd_layer > layers;
		stock::table < stock::text, int32_t > layer_of;
		stock::list < stage_stack > stacks;
		stock::table < stock::text, int32_t > stack_of;
		stock::list < stage_prim > prims;
		stock::table < stock::text, int32_t > places;
		stock::list < stock::text > files;
		int64_t work = 0;

	};

	bool stage_open ( stage& made, stock::list < uint8_t >& bytes, const stock::text& folder, const stock::text& name, stock::text& why );

	bool stage_work ( stage& made, int64_t amount, stock::text& why );

	bool stage_place ( const stock::text& holder, const stock::text& asset, stock::text& out );

	bool stage_outside ( const stock::text& holder, const stock::text& asset, stock::text& why );

	bool stage_is_layer ( const stock::text& place );

	bool stage_layer ( stage& made, const stock::text& place, const stock::text& holder, int32_t& out, stock::text& why );

	bool stage_layer_read ( stage& made, stock::list < uint8_t >& bytes, const stock::text& place, int32_t& out, stock::text& why );

	double stage_rate ( const stage& made, int32_t layer );

	bool stage_stack_of ( stage& made, int32_t layer, int32_t& out, stock::text& why );

	bool stage_stack_fill ( stage& made, int32_t layer, const stage_level& shift, int32_t depth, stage_stack& out, stock::text& why );

	void stage_arcs ( const stage& made, const stage_site& site, const char* field, stock::list < stage_arc >& out );

	stock::text stage_selection ( const stage& made, const stage_prim& prim, const stock::text& set );

	bool stage_site_add ( stage& made, stage_prim& prim, const stage_site& site, int32_t depth, stock::list < stage_site >& late, stock::text& why );

	bool stage_arc_add ( stage& made, stage_prim& prim, const stage_site& site, const stage_arc& arc, int32_t depth, stock::list < stage_site >& late, stock::text& why );

	bool stage_compose ( stage& made, int32_t parent, const stock::text& name, int32_t depth, stock::text& why );

	void stage_settle ( const stage& made, stage_prim& prim );

	void stage_children ( const stage& made, const stage_prim& prim, stock::list < stock::text >& out );

	bool stage_holds ( const stage& made, const stage_site& site );

	stock::text stage_property ( const stage_site& site, const stock::text& name );

	stock::text stage_mapped ( const stage_site& site, const stock::text& path );

	bool stage_meta ( const stage& made, const stage_prim& prim, const stock::text& name, const char* field, usd_value& out );

	bool stage_find ( const stage& made, const stage_prim& prim, const stock::text& name, stage_found& out );

	bool stage_value ( const stage& made, const stage_prim& prim, const stock::text& name, double time, usd_value& out );

	void stage_blend ( usd_value& from, usd_value& to, double part );

	bool stage_rest ( const stage& made, const stage_prim& prim, const stock::text& name, usd_value& out );

	void stage_times ( const stage& made, const stage_prim& prim, const stock::text& name, stock::list < double >& out );

	stock::text stage_meta_word ( const stage& made, const stage_prim& prim, const stock::text& name, const char* field );

	void stage_targets ( const stage& made, const stage_prim& prim, const stock::text& name, bool connected, stock::list < stock::text >& out );

	void stage_properties ( const stage& made, const stage_prim& prim, stock::list < stock::text >& out );

	int32_t stage_prim_at ( const stage& made, const stock::text& path );

	double stage_number ( const stage& made, const stage_prim& prim, const stock::text& name, double fallback );

	stock::text stage_word ( const stage& made, const stage_prim& prim, const stock::text& name );

	stock::text stage_file ( const stage& made, const stage_prim& prim, const stock::text& name );

}