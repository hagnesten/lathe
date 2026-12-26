#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "shade/store/store.h"
#include "shade/problems/problems.h"
#include "shade/syntax/syntax.h"
#include "shade/types/types.h"
#include "shade/program/program.h"

#define CHECKER_PARAMETERS_MOST 16
#define CHECKER_DEPTH_MOST 128

#define CHECKER_OWN_TAG "own"

namespace shade {

	enum class variable_kind : int32_t {

		LOCAL,
		PARAMETER,
		RESOURCE,
		CONSTANT,
		OPTION,
		OWN,
		INPUT,
		OUTPUT

	};

	enum class frequency : int32_t {

		FRAME,
		PASS,
		MATERIAL,
		DRAW

	};

	enum class passing : int32_t {

		IN,
		OUT,
		INOUT

	};

	struct variable {

		slice name;
		const type* of = nullptr;
		variable_kind kind = variable_kind::LOCAL;
		passing mode = passing::IN;
		bool constant = false;
		bool known = false;
		uint32_t value = 0;
		node* declared = nullptr;
		frequency tag = frequency::MATERIAL;
		resource_kind resource = resource_kind::UNIFORM;
		built_in built = built_in::NONE;
		int32_t set = -1;
		int32_t binding = -1;
		int32_t location = -1;
		int32_t target = -1;
		bool used = false;
		uint32_t id = 0;
		variable* next = nullptr;
		spot where;

	};

	struct function {

		slice name;
		const type* returns = nullptr;
		variable* parameters [ CHECKER_PARAMETERS_MOST ] = { };
		int32_t parameter_count = 0;
		node* body = nullptr;
		node* declared = nullptr;
		bool entry = false;
		stage of = stage::VERTEX;
		built_in return_built = built_in::NONE;
		int32_t group [ 3 ] = { 1, 1, 1 };
		bool pixel_only = false;
		bool busy = false;
		bool done = false;
		bool used = false;
		uint32_t id = 0;
		function* next = nullptr;
		spot where;

	};

	struct scope {

		scope* outer = nullptr;
		variable* first = nullptr;

	};

	struct checker {

		store* memory = nullptr;
		problems* report = nullptr;
		type_table types;
		type* structures = nullptr;
		function* functions = nullptr;
		variable* globals = nullptr;
		scope* inner = nullptr;
		function* current = nullptr;
		int32_t loops = 0;
		int32_t depth = 0;
		const stock::list < option >* options = nullptr;
		int32_t resources_made = 0;
		stock::list < function* > calls_from;
		stock::list < function* > calls_to;
		bool guarded = false;

	};

	void checker_begin ( checker& state, store& memory, problems& report, const stock::list < option >* options );

	bool check_program ( checker& state, node* tree );

	void declare_top ( checker& state, node* top );

	void declare_global ( checker& state, variable* made );

	void declare_record ( checker& state, node* top );

	void declare_fields ( checker& state, node* top, type& into );

	void declare_own ( checker& state, node* top );

	void declare_resource ( checker& state, node* top );

	void declare_constant ( checker& state, node* top );

	const type* type_from ( checker& state, node* written, node* sizes );

	const type* type_named ( checker& state, slice name, node* inner, spot where );

	int32_t array_size ( checker& state, node* size );

	variable* variable_new ( checker& state, slice name, const type* of, variable_kind kind, spot where );

	void scope_open ( checker& state, scope& frame );

	void scope_close ( checker& state );

	void scope_add ( checker& state, variable* made );

	variable* scope_find ( checker& state, slice name );

	variable* global_find ( checker& state, slice name );

	function* function_find ( checker& state, slice name );

	void declare_function ( checker& state, node* declared );

	void check_function ( checker& state, function* each );

	void check_statement ( checker& state, node* statement );

	void check_test ( checker& state, node*& slot, const char* problem );

	void check_return ( checker& state, node* statement );

	void check_declare ( checker& state, node* declared );

	void check_initial ( checker& state, node*& slot, const type* of );

	void check_entry_shape ( checker& state, function* each );

	void spread_pixel_only ( checker& state, function* each );

	built_in built_in_named ( slice name );

	int32_t target_named ( slice name );

	frequency frequency_named ( checker& state, slice tag, spot where );

	bool option_given ( checker& state, slice name, uint32_t& value );

}