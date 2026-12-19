#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/declarations/declarations.h"

#define MODEL_NONE -1
#define MODEL_SKIN_BONES 8
#define MODEL_GRADIENT 6
#define MODEL_GRADIENT_KEYS 8
#define MODEL_ANIMATOR_KEYS 16
#define MODEL_IK_LINKS 8

namespace code {

	enum class model_kind : uint8_t {

		BOOLEAN,
		INT8,
		INT16,
		INT32,
		INT64,
		UINT8,
		UINT16,
		UINT32,
		UINT64,
		FLOAT32,
		FLOAT64,
		ENTITY,
		TEXT,
		BUFFER,
		ASSET,
		ENUM,
		RECORD

	};

	enum class model_role : uint8_t {

		COMPONENT,
		TAG,
		RESOURCE,
		EVENT,
		VALUE

	};

	enum class model_phase : uint8_t {

		INPUT,
		BEFORE_TICK,
		TICK,
		AFTER_TICK,
		FRAME,
		DRAW

	};

	enum class parameter_kind : uint8_t {

		QUERY,
		COMMANDS,
		EVENTS,
		EMIT,
		RESOURCE_READ,
		RESOURCE_WRITE,
		DRAW,
		SOUNDS,
		RAYS,
		UI

	};

	struct model_field {

		stock::text name;
		model_kind kind = model_kind::INT32;
		int32_t count = 1;
		int32_t record = MODEL_NONE;
		stock::text was;
		uint8_t replicate = 0;
		stock::text step;

	};

	struct model_type {

		stock::text name;
		stock::text register_name;
		model_role role = model_role::COMPONENT;
		bool frame = false;
		bool interpolated = false;
		bool builtin = false;
		bool replicated = false;
		uint8_t flow = 0;
		bool unreliable = false;
		stock::list < model_field > fields;

	};

	struct model_term {

		int32_t type = MODEL_NONE;
		bool write = false;

	};

	struct model_parameter {

		stock::text name;
		stock::text type_text;
		parameter_kind kind = parameter_kind::QUERY;
		int32_t type = MODEL_NONE;
		stock::list < model_term > terms;

	};

	struct model_system {

		stock::text name;
		stock::text function;
		stock::text space;
		model_phase when = model_phase::TICK;
		stock::list < stock::text > before;
		stock::list < stock::text > after;
		bool parallel = false;
		stock::list < model_parameter > parameters;
		int32_t queries = 0;

	};

	struct model {

		stock::text module;
		stock::list < model_type > types;
		stock::list < model_system > systems;
		stock::list < stock::text > headers;

	};

	struct model_source {

		stock::text path;
		const declared_unit* unit = nullptr;
		bool header = false;

	};

	bool model_build ( const char* module_name, const stock::list < model_source >& sources, model& out, problems& report );

	void model_builtins ( model& into );

	void model_builtins_physics ( model& into );

	void model_builtins_navigation ( model& into );

	void model_builtins_animation ( model& into );

	void model_builtins_network ( model& into );

	void model_builtins_skeletal ( model& into );

	void model_builtins_mixing ( model& into );

	int32_t model_find_type ( const model& in, const stock::text& name, const stock::text& space );

	bool model_scalar ( const stock::text& name, model_kind& kind );

	stock::text model_type_text ( const declared_unit& unit, int32_t type, const stock::text& space, const model& in );

	stock::text model_suggest ( const char* name, const char* const* known, int32_t count );

	int32_t model_distance ( const char* a, const char* b );

	bool model_phase_named ( const stock::text& name, model_phase& out );

	bool model_tick_phase ( model_phase which );

}