#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "code/compile/front/types/types.h"
#include "code/compile/middle/ir/ir.h"


#define FUNCTION_CONST 0x0001u
#define FUNCTION_STATIC 0x0002u
#define FUNCTION_INLINE 0x0004u
#define FUNCTION_EXTERN_C 0x0008u
#define FUNCTION_EXPORT 0x0010u
#define FUNCTION_DEFINED 0x0020u
#define FUNCTION_CONSTEXPR 0x0040u
#define FUNCTION_DELETED 0x0080u
#define FUNCTION_DEFAULTED 0x0100u
#define FUNCTION_NO_BUILTIN 0x0200u
#define FUNCTION_CONSTEVAL 0x0400u
#define FUNCTION_INTERNAL 0x0800u
#define FUNCTION_OPERATOR 0x1000u
#define FUNCTION_CONSTRUCTOR 0x2000u
#define FUNCTION_DESTRUCTOR 0x4000u
#define FUNCTION_SPECIALIZED 0x8000u
#define FUNCTION_EXPLICIT 0x10000u
#define FUNCTION_VIRTUAL 0x20000u
#define FUNCTION_PURE 0x40000u
#define FUNCTION_NOEXCEPT 0x80000u
#define FUNCTION_IMPLICIT 0x100000u
#define FUNCTION_CONVERSION 0x200000u
#define FUNCTION_ON_LVALUE 0x400000u
#define FUNCTION_ON_TEMPORARY 0x800000u
#define FUNCTION_IMPORT 0x1000000u
#define FUNCTION_NAKED 0x2000000u
#define FUNCTION_VOLATILE 0x4000000u
#define FUNCTION_OVERRIDE 0x8000000u
#define FUNCTION_FINAL 0x10000000u
#define FUNCTION_USED 0x20000000u
#define FUNCTION_SELF 0x40000000u
#define FUNCTION_TRY 0x80000000u
#define FUNCTION_OBJECT ( FUNCTION_CONST | FUNCTION_VOLATILE | FUNCTION_ON_LVALUE | FUNCTION_ON_TEMPORARY | FUNCTION_SELF )
#define ENTITIES_NO_VFPTR -1
#define ENTITIES_GLOBAL_SCOPE 0
#define ENTITIES_NOEXCEPT_ASKED -2
#define ENTITIES_PUBLIC 0
#define ENTITIES_PROTECTED 1
#define ENTITIES_PRIVATE 2

namespace code {

	enum class symbol_kind : uint8_t {

		NONE,
		NAMESPACE,
		TYPE,
		VARIABLE,
		FUNCTION,
		ENUMERATOR,
		FIELD,
		TEMPLATE,
		VALUE,
		PACK,
		PARAMETER_PACK

	};

	enum class scope_kind : uint8_t {

		NAMESPACE,
		RECORD,
		ENUM,
		BINDINGS,
		PARAMETERS,
		BLOCK

	};

	enum class storage_kind : uint8_t {

		LOCAL,
		GLOBAL,
		PARAMETER,
		CAPTURE

	};

	enum class function_made : uint8_t {

		WRITTEN,
		DELETING,
		BUILD_WHOLE,
		BUILD_PART,
		DESTROY_WHOLE,
		STATIC_DESTROY,
		THROWN_COPY,
		THROWN_DESTROY,
		GLOBAL_START,
		MODULE_START,
		THREAD_START,
		THUNK,
		VIRTUAL_ENTRY,
		CLOSURE_POINTER,
		CLOSURE_ENTRY,
		MOVED_RESULT

	};

	struct fixed_value {

		int32_t type = 0;
		int32_t global = -1;
		int64_t number = 0;
		int64_t high = 0;
		stock::list < uint8_t > bytes;
		stock::list < ir_relocation > relocations;
		stock::text shown;
		int32_t symbol = -1;

	};

	struct symbol {

		symbol_kind kind = symbol_kind::NONE;
		int32_t name = -1;
		int32_t scope = -1;
		int32_t next = -1;
		int32_t type = 0;
		int32_t entity = -1;
		int64_t value = 0;
		int32_t first = 0;
		int32_t count = 0;
		int32_t friend_of = -1;
		int32_t align = 0;
		int32_t declared = -1;
		int32_t again = -1;
		bool exported = false;
		uint8_t access = ENTITIES_PUBLIC;

	};

	struct scope {

		scope_kind kind = scope_kind::NAMESPACE;
		int32_t parent = -1;
		int32_t name = -1;
		int32_t entity = -1;
		stock::list < int32_t > used;
		stock::list < int32_t > unsure;
		bool inline_namespace = false;
		bool internal = false;
		int32_t tags = -1;

	};

	struct bit_span {

		int32_t first = 0;
		int32_t count = 0;
		int32_t bytes = 0;

	};

	struct variable {

		int32_t name = -1;
		int32_t type = 0;
		int32_t declared = 0;
		storage_kind storage = storage_kind::LOCAL;
		int32_t address = -1;
		int32_t symbol = -1;
		int32_t emission = -1;
		int32_t place = 0;
		bool reference = false;
		bool known = false;
		bool extern_c = false;
		bool imported = false;
		bool identity = false;
		int32_t starter = -1;
		int32_t thread_start = -1;
		int32_t thread_guard = -1;
		int32_t within = -1;
		int32_t within_field = -1;
		bool thread_unsure = false;
		int32_t scope = ENTITIES_GLOBAL_SCOPE;
		int32_t instance = 0;
		uint8_t access = ENTITIES_PUBLIC;
		int64_t number = 0;
		double real = 0.0;
		int64_t long_low = 0;
		int64_t long_high = 0;
		bit_span bits;
		int32_t tags = -1;
		int32_t reg = -1;

	};

	struct empty_part {

		int32_t record = -1;
		int64_t offset = 0;

	};

	struct table_place {

		int64_t offset = 0;
		int64_t point = 0;
		int32_t vbase = -1;
		int64_t inner = 0;
		int32_t pointer = -1;
		bool twin = false;

	};

	struct moved_call {

		int64_t offset = 0;
		int64_t from = 0;
		int64_t back = 0;
		int64_t back_from = 0;

	};

	struct field {

		int32_t name = -1;
		int32_t type = 0;
		int64_t offset = 0;
		int32_t record = -1;
		int32_t required = 1;
		int32_t align = 0;
		int32_t init_first = -1;
		int32_t init_end = -1;
		int32_t place = 0;
		uint8_t access = ENTITIES_PUBLIC;
		bool is_mutable = false;
		bool overlaps = false;
		bool is_bits = false;
		bit_span bits;
		int32_t holder = -1;
		int32_t inner = -1;

	};

	struct capture {

		int32_t name = -1;
		int32_t named = -1;
		int32_t variable = -1;
		int32_t field = -1;
		int32_t place = 0;
		int32_t starts_at = -1;
		int32_t element = -1;
		int32_t length = 0;
		bool reference = false;
		bool object = false;

	};

	struct befriended {

		int32_t record = -1;
		int32_t scope = -1;
		int32_t name = -1;
		int32_t type = 0;
		bool is_class = false;

	};

	struct pack_index {

		int32_t symbol = -1;
		int32_t index = 0;

	};

	enum class owner_kind : uint8_t {

		NONE,
		VARIABLE,
		FIELD,
		ARGUMENT

	};

	struct lambda_owner {

		owner_kind kind = owner_kind::NONE;
		int32_t index = -1;
		int32_t scope = -1;
		int32_t name = -1;
		int32_t instance = 0;
		int32_t lambdas = 0;

	};

	struct record {

		int32_t name = -1;
		int32_t scope = -1;
		int32_t members = -1;
		int32_t type = 0;
		bool is_union = false;
		bool is_final = false;
		bool is_class = false;
		bool is_interface = false;
		uint8_t access = ENTITIES_PUBLIC;
		bool complete = false;
		bool defining = false;
		bool is_lambda = false;
		int32_t owner = -1;
		bool inherits = false;
		bool user_constructor = false;
		bool user_destructor = false;
		bool user_copy = false;
		bool user_assign = false;
		bool provided_constructor = false;
		bool leads_zero = false;
		bool ends_zero = false;
		bool internal = false;
		bool holds_offsets = false;
		bool imported = false;
		bool open_ended = false;
		stock::list < int32_t > fields;
		stock::list < int32_t > placed;
		stock::list < int32_t > aliases;
		stock::list < int32_t > bases;
		stock::list < int64_t > base_offsets;
		stock::list < uint8_t > base_virtual;
		stock::list < uint8_t > base_access;
		stock::list < befriended > friends;
		stock::list < int32_t > vbases;
		stock::list < int64_t > vbase_offsets;
		stock::list < uint8_t > vbase_hidden;
		stock::list < int32_t > vbtable_order;
		stock::list < int64_t > vbptr_offsets;
		stock::list < int32_t > vbptr_classes;
		stock::list < int32_t > vbptr_symbols;
		stock::list < int32_t > slots;
		stock::list < int32_t > virtuals;
		stock::list < table_place > tables;
		stock::list < int64_t > table_offsets;
		stock::list < int32_t > table_vbases;
		stock::list < int32_t > table_classes;
		stock::list < int32_t > table_firsts;
		stock::list < int32_t > table_symbols;
		stock::list < int32_t > table_slots;
		stock::list < int64_t > table_adjusts;
		stock::list < int32_t > conversions;
		stock::list < int32_t > conversion_templates;
		int64_t vfptr = ENTITIES_NO_VFPTR;
		int64_t vbptr = ENTITIES_NO_VFPTR;
		int32_t vbptr_base = -1;
		int32_t primary = -1;
		int32_t lead = -1;
		bool lead_virtual = false;
		bool abstract = false;
		stock::list < empty_part > empties;
		int32_t own_empties = 0;
		int64_t data_size = 0;
		int32_t vtable = -1;
		int32_t pointer_table = -1;
		int32_t destroying = -1;
		int32_t implied = -1;
		int32_t deleting = -1;
		int64_t size = 0;
		int32_t align = 1;
		int64_t nv_size = 0;
		int32_t nv_align = 1;
		int32_t complex_part = 0;
		int32_t vector_part = 0;
		int32_t required = 1;
		int32_t pack = 0;
		int32_t hiding = 0;
		int32_t marks_first = -1;
		int32_t whole_first = -1;
		int32_t uuid = -1;
		bool lanes = false;
		int32_t template_index = -1;
		int32_t arguments_first = 0;
		int32_t arguments_count = 0;
		int32_t source = -1;
		bool pending = false;
		bool specialized = false;
		int32_t call_operator = -1;
		int32_t call_template = -1;
		stock::list < capture > captures;
		stock::list < pack_index > packs;
		int32_t place = 0;
		int32_t ordinal = 0;
		int32_t tags = -1;

	};

	struct enumeration {

		int32_t name = -1;
		int32_t scope = -1;
		int32_t members = -1;
		int32_t type = 0;
		int32_t underlying = 0;
		int32_t promoted = 0;
		stock::list < int32_t > values;
		bool scoped = false;
		bool fixed = false;
		bool complete = false;
		int32_t place = 0;
		int32_t ordinal = 0;
		int32_t tags = -1;

	};

	struct token_span {

		int32_t first = -1;
		int32_t end = -1;

	};

	struct parameter_pack {

		int32_t first = 0;
		int32_t count = 0;
		int32_t name = -1;

	};

	struct hidden_reach {

		int64_t before = 0;
		int64_t pointer = 0;
		int32_t entry = 0;

	};

	struct function {

		int32_t name = -1;
		int32_t scope = -1;
		int32_t context = -1;
		int32_t defaults_context = -1;
		int32_t record = -1;
		int32_t type = 0;
		uint32_t flags = 0;
		int32_t body_first = -1;
		int32_t body_end = -1;
		int32_t parameters_first = -1;
		int32_t noexcept_first = -1;
		token_span needs;
		stock::list < int32_t > parameter_names;
		stock::list < int32_t > parameter_types;
		stock::list < int32_t > spelled_types;
		int32_t spelled_result = 0;
		stock::list < int32_t > defaults_first;
		stock::list < int32_t > defaults_end;
		int32_t template_index = -1;
		int32_t arguments_first = 0;
		int32_t arguments_count = 0;
		int32_t symbol = -1;
		int32_t place = 0;
		int32_t closure = -1;
		int32_t inits_first = -1;
		int32_t inits_end = -1;
		stock::list < parameter_pack > packs;
		function_made made = function_made::WRITTEN;
		uint8_t access = ENTITIES_PUBLIC;
		int32_t target = -1;
		int64_t adjust = 0;
		hidden_reach hidden;
		moved_call move;
		int32_t whole = -1;
		int32_t part = -1;
		int32_t this_table = -1;
		stock::text section;
		stock::text label;
		stock::text reason;
		int32_t asked_by = -1;
		int32_t asked_at = 0;
		bool settled = false;
		bool apart = false;
		int32_t lacks = 0;
		bool requested = false;
		bool emitted = false;
		bool finished = false;
		bool completed = false;
		int32_t tags = -1;

	};

	struct template_parameter {

		bool is_type = true;
		bool is_template = false;
		bool pack = false;
		int32_t name = -1;
		int32_t value_type = 0;
		int32_t type_first = -1;
		int32_t type_end = -1;
		int32_t default_first = -1;
		int32_t default_end = -1;
		int32_t default_names = -1;
		int32_t constraint = -1;
		int32_t constraint_first = -1;
		int32_t constraint_end = -1;

	};

	struct template_instance {

		int32_t key = 0;
		int32_t entity = -1;

	};

	struct template_entry {

		bool renamed = false;
		int32_t within = -1;
		bool is_function = false;
		int32_t nested = -1;
		bool is_alias = false;
		bool is_variable = false;
		bool is_concept = false;
		bool is_lambda = false;
		bool is_class = false;
		bool is_union = false;
		bool is_final = false;
		uint8_t access = ENTITIES_PUBLIC;
		int32_t bases_first = -1;
		int32_t marks_first = -1;
		token_span needs;
		token_span needs_after;
		int32_t parameters_first = -1;
		int32_t name = -1;
		int32_t scope = -1;
		stock::list < template_parameter > parameters;
		int32_t first = -1;
		int32_t end = -1;
		int32_t primary = -1;
		stock::list < int32_t > partials;
		stock::list < int32_t > guides;
		stock::list < int32_t > built;
		bool scanned = false;
		stock::list < int32_t > outsides;
		stock::list < int32_t > records;
		int32_t parameter = -1;
		bool variadic = false;
		int32_t pattern_first = -1;
		int32_t pattern_end = -1;
		stock::list < template_instance > instances;
		int32_t record = -1;
		int32_t home = -1;
		int32_t place = 0;
		int32_t definition = -1;
		uint32_t object_flags = 0;
		bool is_static = false;
		bool has_body = false;
		bool checks = false;
		int32_t tags = -1;

	};

}