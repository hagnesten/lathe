#pragma once

#include "code/compile/front/unit/unit.h"

#define OVERLOADS_NONE -1
#define OVERLOADS_TIE -2
#define OVERLOADS_MOST_NESTING 16

namespace code {

	struct argument_fit {

		int32_t rank = -1;
		int32_t second = 0;
		int32_t through = -1;
		int32_t reached = 0;
		type_kind reference = type_kind::NONE;
		bool temporary = false;
		bool from_pointer = false;
		bool ignored = false;
		bool list = false;
		int64_t counted = -1;

	};

	struct overload_candidate {

		int32_t function = -1;
		int32_t template_index = -1;
		uint32_t rewritten = 0;
		bool swapped = false;
		bool has_object = false;
		stock::list < argument_fit > fits;

	};

	struct overload_set {

		stock::list < overload_candidate > candidates;
		int32_t considered = 0;

	};

	argument_fit overloads_standard_fit ( translation& t, const operand& given, int32_t parameter );

	argument_fit overloads_reference_fit ( translation& t, const operand& given, int32_t parameter );

	void overloads_converted_fit ( translation& t, int32_t conversion, int32_t parameter, argument_fit& out );

	argument_fit overloads_user_fit ( translation& t, const operand& given, int32_t parameter );

	bool overloads_takes_list ( translation& t, const operand& given, int32_t record_index );

	argument_fit overloads_braced_fit ( translation& t, const operand& given, int32_t parameter );

	argument_fit overloads_fit ( translation& t, const operand& given, int32_t parameter );

	int32_t overloads_holder ( const translation& t, int32_t record_index, int32_t function_index );

	argument_fit overloads_object_fit ( translation& t, const operand& object, int32_t function_index );

	int32_t overloads_compare_fits ( translation& t, const argument_fit& a, const argument_fit& b );

	int32_t overloads_compare ( translation& t, const overload_candidate& a, const overload_candidate& b );

	int32_t overloads_from_template ( translation& t, int32_t template_index, const operand& callee, const operand* arguments, int32_t count, int32_t place );

	bool overloads_viable ( translation& t, int32_t function_index, const operand* object, const operand* arguments, int32_t count, stock::list < argument_fit >& fits );

	bool overloads_object_in_list ( const translation& t, const symbol& one );

	bool overloads_same_c ( const translation& t, int32_t one_index, int32_t other_index );

	void overloads_gather ( translation& t, const operand& callee, const operand* object, const operand* arguments, int32_t count, int32_t place, const stock::list < int32_t >& befriending, overload_set& into );

	void overloads_space ( const translation& t, int32_t scope, stock::list < int32_t >& spaces );

	void overloads_spaces ( const translation& t, int32_t type, stock::list < int32_t >& spaces, stock::list < int32_t >& classes, int32_t nesting );

	void overloads_gather_associated ( translation& t, const operand& callee, const operand* arguments, int32_t count, int32_t place, overload_set& into );

	void overloads_gather_operator ( translation& t, uint32_t mark, const operand* operands, int32_t count, int32_t place, bool rewritten, bool swapped, overload_set& into );

	int32_t overloads_best ( translation& t, const overload_set& from );

	bool overloads_implicit_object ( const translation& t, operand& object );

	void overloads_write_arguments ( const translation& t, const operand* arguments, int32_t count, stock::writer& out );

}