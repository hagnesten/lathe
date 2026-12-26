#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/declarations/declarations.h"

#define MODEL_NONE -1
#define MODEL_KNOBS_MOST 8
#define MODEL_CHOICES_MOST 256
#define MODEL_VERSION_MOST 1000000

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
		RECORD,
		LABEL

	};

	enum class model_role : uint8_t {

		COMPONENT,
		TAG,
		RESOURCE,
		EVENT,
		VALUE,
		ROW

	};

	enum class model_told : uint8_t {

		NOTHING,
		GAINED,
		LOST

	};

	enum class model_phase : uint8_t {

		INPUT,
		BEFORE_TICK,
		TICK,
		AFTER_TICK,
		FRAME,
		DRAW,
		BEFORE_SWAP,
		AFTER_SWAP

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
		ONLINE,
		CONTROLS,
		SEATS,
		WEB,
		SAVES,
		CHOICES,
		PHOTOS,
		REPLAY,
		REPORT,
		SKETCH,
		ASSETS,
		ROWS,
		RAYS,
		FAMILY,
		TAGS,
		KEPT,
		RANDOM,
		TILES,
		WAYS,
		UI

	};

	struct model_field {

		stock::text name;
		model_kind kind = model_kind::INT32;
		int32_t count = 1;
		int32_t record = MODEL_NONE;
		model_kind item = model_kind::BUFFER;
		int32_t item_record = MODEL_NONE;
		bool keyed = false;
		stock::text was;
		uint8_t replicate = 0;
		stock::text step;
		stock::text choices;
		stock::text least;
		stock::text most;
		stock::text unit;
		stock::text tip;
		stock::text object;
		bool hidden = false;
		bool unsaved = false;
		bool translated = false;
		bool typed = false;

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
		bool guessed = false;
		stock::text needs;
		stock::text rows;
		stock::text was;
		int32_t version = 1;
		stock::text upgrade;
		stock::text upgrade_name;
		stock::text upgrade_space;
		model_told told = model_told::NOTHING;
		int32_t of = MODEL_NONE;
		bool typed = false;
		stock::text typed_tip;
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
		stock::text scene;
		bool parallel = false;
		bool ahead = false;
		bool always = false;
		stock::list < model_parameter > parameters;
		int32_t queries = 0;

	};

	struct model_knob {

		stock::text name;
		stock::text least;
		stock::text most;

	};

	struct model_block {

		stock::text name;
		stock::text register_name;
		bool stereo = false;
		stock::list < model_knob > knobs;

	};

	struct model_importer {

		stock::text name;
		stock::text space;
		stock::text function;
		stock::text kind;
		stock::text version;
		stock::list < stock::text > endings;

	};

	struct model_check {

		stock::text name;
		stock::text space;
		stock::text function;
		stock::text version;
		stock::list < stock::text > endings;

	};

	struct model_trial {

		stock::text name;
		stock::text space;
		stock::text function;
		stock::text title;
		stock::text scene;
		stock::text file;
		int32_t line = 0;
		double most = 0.0;

	};

	struct model_input {

		stock::text name;
		stock::text kind;
		stock::text written;
		stock::text fallback;
		bool required = true;

	};

	struct model_errand {

		stock::text name;
		stock::text space;
		stock::text function;
		stock::text title;
		stock::text tip;
		stock::text menu;
		stock::text keys;
		stock::list < model_input > inputs;
		stock::list < int32_t > parts;
		bool shows = false;
		bool aims = false;

	};

	struct model {

		stock::text module;
		uint64_t stamp = 0;
		stock::list < model_block > blocks;
		stock::list < model_importer > importers;
		stock::list < model_check > checks;
		stock::list < model_errand > errands;
		stock::list < model_trial > trials;
		stock::list < model_type > types;
		stock::list < model_system > systems;
		stock::list < stock::text > headers;

	};

	struct model_source {

		stock::text path;
		const declared_unit* unit = nullptr;
		bool header = false;

	};

	stock::text model_choices ( const declaration& one );

	void model_warn_unsaved ( const stock::text& file, const declared_member& member, const char* why, problems& report );

	bool model_build ( const char* module_name, const stock::list < model_source >& sources, model& out, problems& report );

	bool model_number ( const stock::text& from, double& out );

	void model_read_block ( const declaration& one, const declared_unit& unit, bool header, model& out, problems& report );

	void model_read_importer ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	void model_read_check ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	void model_read_errand ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	void model_read_pane ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	void model_read_builder ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	void model_read_trial ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	void model_read_upgrade ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report );

	bool model_holds_links ( const model& in, int32_t type );

	bool model_holds_stored ( const model& in, int32_t type );

	void model_builtins ( model& into );

	bool model_has_whole ( const model_type& type, const char* name );

	bool model_plain ( const model& in, const stock::text& name, const stock::text& space, model_field& out, stock::text& words );

	bool model_keys ( model_kind kind );

	int32_t model_entry_type ( model& in, const model_field* sides, const stock::text* words );

	int32_t model_told_type ( model& in, int32_t of, model_told told, const stock::text& system );

	int32_t model_find_type ( const model& in, const stock::text& name, const stock::text& space );

	int32_t model_find_text ( const stock::list < stock::text >& in, const stock::text& name, const stock::text& space );

	bool model_scalar ( const stock::text& name, model_kind& kind );

	stock::text model_type_text ( const declared_unit& unit, int32_t type, const stock::text& space, const model& in );

	stock::text model_suggest ( const char* name, const char* const* known, int32_t count );

	int32_t model_distance ( const char* a, const char* b );

	bool model_phase_named ( const stock::text& name, model_phase& out );

	bool model_tick_phase ( model_phase which );

	bool model_outside ( parameter_kind which );

	bool model_takes ( const model_system& of, bool ( *kind ) ( parameter_kind which ) );

	bool model_keeps ( const model_system& of );

	bool model_moves ( const model_system& of, const model_parameter& seen );

	bool model_splits ( const model& in, const model_system& of, stock::writer& why );

}