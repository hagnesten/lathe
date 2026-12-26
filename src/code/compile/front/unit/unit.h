#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "code/reflect/problems/problems.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/expand/expand.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/entities/entities.h"
#include "code/compile/middle/ir/ir.h"

#define UNIT_MOST_DEPTH 400
#define UNIT_MOST_ERRORS 50
#define UNIT_MOST_STEPS 400000000ll
#define UNIT_MOST_INSTANCES 100000
#define UNIT_MOST_OBJECT 1073741824ll

namespace code {

	enum class operand_kind : uint8_t {

		NONE,
		CONSTANT,
		VALUE,
		ADDRESS,
		OVERLOADS,
		BOUND,
		TYPE,
		BRACED

	};

	struct operand {

		operand_kind kind = operand_kind::NONE;
		bool lvalue = false;
		bool condition = false;
		bool fresh = false;
		bool acted = false;
		bool through = false;
		bool thrown = false;
		int32_t named = -1;
		int32_t type = 0;
		int32_t value = -1;
		int64_t number = 0;
		double real = 0.0;
		int64_t long_low = 0;
		int64_t long_high = 0;
		int32_t global = -1;
		int32_t symbol = -1;
		int32_t seat = -1;
		int32_t name = -1;
		int32_t object = -1;
		int32_t object_type = 0;
		int32_t explicit_first = 0;
		int32_t explicit_count = -1;
		int32_t place = 0;
		int32_t turn = -1;
		bit_span bits;

	};

	struct replay_state {

		stock::list < pack_index > packs;
		int32_t at = 0;
		int32_t current = 0;
		int32_t split_at = -1;
		int32_t extern_c = 0;
		int32_t assumed_types = 0;
		int32_t said_this = 0;
		lambda_owner owner;
		bool pattern = false;
		bool in_angle = false;
		bool discard = false;
		bool previewing = false;

	};

	struct pack_expansion {

		stock::list < int32_t > symbols;
		int32_t length = 0;
		bool placeholder = false;

	};

	enum class cleanup_kind : uint8_t {

		OBJECT,
		ELEMENTS,
		MEMORY,
		GUARD,
		CAUGHT,
		UNTHROWN,
		FINALLY,
		FINISHING,
		ASKED

	};

	struct shared_tables {

		int32_t record = -1;
		int32_t root = -1;
		int64_t offset = 0;
		int32_t value = -1;

	};

	struct symbol_alias {

		int32_t symbol = -1;
		stock::text name;
		int32_t place = 0;

	};

	struct cleanup_entry {

		int32_t address = -1;
		int32_t type = 0;
		int32_t scope = -1;
		int32_t flag = -1;
		int32_t step = -1;
		int32_t extra = -1;
		cleanup_kind kind = cleanup_kind::OBJECT;
		shared_tables shared;
		bool part = false;
		bool only_thrown = false;

	};

	struct memory_release {

		int32_t record = -1;
		int32_t pointer = -1;
		int32_t size = -1;
		int32_t align = 0;
		bool array = false;
		bool global = false;
		int32_t function = -1;
		stock::list < operand > given;

	};

	struct try_handler {

		int32_t symbol = -1;
		int32_t flags = 0;
		int32_t choice = 0;
		int32_t block = -1;

	};

	struct try_entry {

		int32_t depth = 0;
		int32_t step = -1;
		bool done = false;
		stock::list < try_handler > handlers;

	};

	struct guard_entry {

		int32_t parent = -1;
		int32_t depth = 0;
		int32_t leave = -1;
		int32_t body = -1;
		int32_t choose = -1;
		int32_t after = -1;
		int32_t code = -1;
		int32_t state = -1;
		int32_t back = -1;
		int32_t stack = -1;
		int32_t around = -1;
		stock::list < int32_t > goes;

	};

	struct pad_step {

		int32_t parent = -1;
		cleanup_entry entry;
		int32_t tried = -1;
		int32_t land = -1;
		int32_t body = -1;

	};

	struct label_entry {

		int32_t name = -1;
		int32_t block = -1;
		int32_t place = 0;
		bool defined = false;
		stock::list < cleanup_entry > live;

	};

	struct block_label {

		int32_t name = -1;
		int32_t alias = -1;
		int32_t first = 0;
		int32_t end = 0;

	};

	struct pending_goto {

		int32_t name = -1;
		int32_t block = -1;
		stock::list < cleanup_entry > live;

	};

	struct return_site {

		int32_t variable = -1;
		int32_t home = -1;
		int32_t scope = -1;
		int32_t seen = 0;
		int32_t choice = -1;

	};

	struct captured_variable {

		int32_t outer = -1;
		int32_t local = -1;

	};

	enum class passed_kind : uint8_t {

		WORDS,
		ADDRESS,
		STACK,
		NOTHING,
		RESULT

	};

	struct passed_shape {

		passed_kind kind = passed_kind::WORDS;
		bool addressed = false;
		ir_op widened = ir_op::NOP;
		int32_t count = 1;
		ir_type words [ 4 ] = { ir_type::I64, ir_type::I64, ir_type::I64, ir_type::I64 };
		int32_t places [ 4 ] = { 0, 8, 16, 24 };
		int32_t align = 8;
		int64_t size = 8;

	};

	struct passed_place {

		int32_t first = -1;
		int64_t stack = -1;
		bool skipped = false;
		int32_t kept = 4;

	};

	struct passing_state {

		os::system_kind system = os::system_kind::WINDOWS;
		os::processor_kind processor = os::processor_kind::X64;
		int32_t parameters = 0;
		int32_t integers = 0;
		int32_t floats = 0;
		int64_t stack = 0;
		bool open = false;

	};

	struct coroutine_state {

		int32_t written = -1;
		int32_t promise_type = 0;
		stock::list < int32_t > parameters;
		int32_t frame = -1;
		int32_t index = -1;
		int32_t destroying = -1;
		int32_t started = -1;
		int32_t finish = -1;
		int32_t depth = 0;
		stock::list < int32_t > resumes;

	};

	struct emission {

		int32_t function = -1;
		int32_t ir = -1;
		int32_t this_value = -1;
		int32_t this_type = 0;
		int32_t result_type = 0;
		int32_t written_result = 0;
		int32_t sret = -1;
		int32_t most_derived = -1;
		int32_t given_tables = -1;
		shared_tables shared;
		passing_state passed;
		stock::list < passed_shape > shapes;
		stock::list < int32_t > arrived;
		bool memory_result = false;
		bool deduce_result = false;
		stock::list < int32_t > breaks;
		stock::list < int32_t > continues;
		int32_t outer = -1;
		int32_t closure_record = -1;
		int32_t closure_scope = -1;
		int32_t capture_default = 0;
		int64_t this_field = -1;
		int32_t outer_this_type = 0;
		bool copies_this = false;
		int32_t uncertain = 0;
		int32_t unchosen = 0;
		stock::list < return_site > sites;
		stock::list < captured_variable > captured;
		bool trial = false;
		int32_t within = -1;
		stock::list < label_entry > labels;
		stock::list < pending_goto > gotos;
		int32_t chosen_label = -1;
		int32_t chooser = -1;
		stock::list < cleanup_entry > cleanups;
		stock::list < cleanup_entry > temporaries;
		stock::list < int32_t > break_depths;
		stock::list < int32_t > continue_depths;
		int32_t statics = 0;
		int32_t guarded = 0;
		stock::list < try_entry > tries;
		stock::list < memory_release > releases;
		stock::list < pad_step > steps;
		stock::list < guard_entry > guards;
		int32_t guard = -1;
		int32_t held = -1;
		int32_t finishing = -1;
		bool filtering = false;
		bool has_guards = false;
		int32_t choices = 0;
		int32_t ending = -1;
		int32_t leaving = -1;
		bool contains = false;
		bool unwinding = false;
		bool has_arrays = false;
		coroutine_state coroutine;

	};

	struct switch_state {

		stock::list < int64_t > values;
		stock::list < int64_t > lasts;
		stock::list < int32_t > blocks;
		int32_t fallback = -1;
		int32_t type = 0;
		int32_t emission = -1;

	};

	struct held_value {

		operand given;
		int32_t scope = -1;

	};

	struct previewed_lambda {

		int32_t place = 0;
		int32_t end = 0;
		int32_t scope = -1;
		int32_t emission = -1;
		int32_t record = -1;
		int32_t owner = -1;

	};

	struct unit_settings {

		stock::list < stock::text > folders;
		stock::list < stock::text > defines;
		stock::list < stock::text > undefines;
		stock::list < stock::text > includes;
		stock::list < stock::text > modules;
		stock::text folder;
		const char* language = LANGUAGE_CPP_20;
		os::system_kind system = os::system_kind::WINDOWS;
		os::processor_kind processor = os::processor_kind::X64;
		bool optimize = true;
		bool debug = false;
		bool starts_globals = false;
		bool exceptions = false;
		bool hosted = true;
		bool strict = false;

	};

	struct counted_length {

		int32_t slot = -1;
		int32_t first = 0;

	};

	struct open_variable {

		int32_t variable = -1;
		int32_t token = 0;

	};

	struct quiet_state {

		int32_t quiet = 0;
		int32_t failures = 0;

	};

	struct trail_step {

		int32_t record = -1;
		int32_t template_index = -1;
		int32_t place = 0;
		int32_t inside = -1;

	};

	struct withheld_use {

		int32_t symbol = -1;
		int32_t naming = -1;
		int32_t place = 0;

	};

	struct translation {

		name_table names;
		expander source;
		problems* report = nullptr;
		const piece* tokens = nullptr;
		int32_t token_count = 0;
		int32_t at = 0;
		type_table types;
		stock::list < symbol > symbols;
		stock::lookup symbol_index;
		stock::list < scope > scopes;
		stock::list < variable > variables;
		stock::list < field > fields;
		stock::list < record > records;
		stock::list < enumeration > enums;
		stock::list < function > functions;
		stock::list < template_entry > templates;
		stock::lookup instances;
		stock::lookup satisfied;
		stock::lookup copied;
		stock::list < fixed_value > fixed_values;
		stock::lookup fixed_keys;
		stock::list < held_value > held_values;
		stock::lookup strings_seen;
		stock::lookup local_types;
		stock::lookup chosen_branches;
		int32_t current = 0;
		ir_module module;
		stock::list < emission > emissions;
		stock::list < block_label > block_labels;
		int32_t emit = -1;
		stock::list < int32_t > queue;
		stock::list < int32_t > waiting_images;
		stock::list < pack_index > packs;
		stock::list < stock::list < pack_index > > turns;
		stock::list < int32_t > pack_variables;
		stock::list < uint8_t > template_names;
		stock::list < previewed_lambda > previewed;
		stock::list < lambda_owner > owners;
		lambda_owner owner;
		stock::list < int32_t > symbol_functions;
		stock::text evaluated_why;
		int32_t declared = 0;
		stock::list < switch_state > switches;
		int32_t errors = 0;
		int32_t quiet = 0;
		bool ordering = false;
		int32_t tabling = 0;
		stock::list < int32_t > tagging;
		stock::list < trail_step > trail;
		int32_t told_function = -1;
		int32_t told_steps = 0;
		int32_t quiet_failures = 0;
		int32_t depth = 0;
		bool linked = false;
		int64_t steps = 0;
		bool discard = false;
		bool stopped = false;
		bool converting = false;
		bool lenient = false;
		bool previewing = false;
		bool starts_globals = false;
		bool exceptions = false;
		bool asks_throws = false;
		bool throws = false;
		bool throws_circular = false;
		bool direct = false;
		bool part_next = false;
		bool unset_next = false;
		int32_t flag_next = -1;
		int32_t atom_end = -1;
		bool in_angle = false;
		bool pattern = false;
		bool dynamic_declared = false;
		bool soft = false;
		int32_t user_conversions = 0;
		bool compiling_only = false;
		stock::list < int32_t > asked_types;
		stock::list < stock::list < int32_t > > tag_lists;
		stock::list < int32_t > placeholder_templates;
		int32_t split_at = -1;
		int32_t bare_name_at = -1;
		bool replaces_member = false;
		int32_t instantiating = -1;
		int32_t assumed_types = 0;
		int32_t said_this = 0;
		int32_t called_at = -1;
		int32_t part_of = -1;
		int32_t alias_type = 0;
		int32_t alias_align = 0;
		int32_t withholds_in = -1;
		int32_t refused_at = -1;
		stock::list < withheld_use > withheld;
		int32_t instantiated = -1;
		int32_t instantiating_first = 0;
		int32_t instantiating_count = 0;
		int32_t extern_c = 0;
		int32_t c_year = 0;
		int32_t unit_c_year = 0;
		int32_t opening_tokens = 0;
		int32_t exporting = 0;
		int32_t starting = -1;
		stock::list < int32_t > starters;
		int32_t threading = -1;
		stock::list < int32_t > thread_starters;
		bool thread_leaves = false;
		stock::list < token_span > loose;
		stock::list < open_variable > open_variables;
		stock::list < symbol_alias > aliases;
		stock::list < counted_length > counted_lengths;
		int32_t strings = 0;
		int32_t lambdas = 0;
		int32_t std_scope = -1;

	};

}