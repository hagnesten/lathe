#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"
#include "shade/store/store.h"
#include "shade/problems/problems.h"
#include "shade/lexer/lexer.h"

namespace shade {

	struct variable;

	struct function;

	enum class node_kind : int32_t {

		BROKEN,
		IMPORT,
		STRUCTURE,
		UNIFORM,
		RESOURCE,
		CONSTANT,
		OPTION,
		FUNCTION,
		TYPE,
		FIELD,
		BLOCK,
		DECLARE,
		EXPRESSION,
		IF,
		FOR,
		WHILE,
		DO,
		BREAK,
		CONTINUE,
		RETURN,
		DISCARD,
		EMPTY,
		NUMBER,
		TRUTH,
		NAME,
		UNARY,
		BINARY,
		ASSIGN,
		CHOOSE,
		CALL,
		INDEX,
		MEMBER,
		STEP,
		LIST,
		VALUE,
		VARIABLE,
		SWIZZLE,
		CONVERT,
		CONSTRUCT,
		INTRINSIC,
		INVOKE,
		COUNT

	};

	struct node {

		node_kind kind = node_kind::BROKEN;
		spot where;
		slice name;
		slice label;
		token_kind operation = token_kind::END;
		node* first = nullptr;
		node* second = nullptr;
		node* third = nullptr;
		node* fourth = nullptr;
		node* next = nullptr;
		uint32_t bits = 0;
		bool real = false;
		bool whole_unsigned = false;
		bool prefix = false;
		bool literal = false;
		bool constant = false;
		const type* of = nullptr;
		variable* refers = nullptr;
		function* callee = nullptr;
		int32_t intrinsic = 0;
		int32_t index = 0;
		int32_t lanes [ 4 ] = { 0, 0, 0, 0 };
		int32_t lane_count = 0;
		uint32_t* words = nullptr;

	};

	node* node_new ( store& memory, node_kind kind, spot where );

	int32_t nodes_count ( const node* first );

	node* nodes_last ( node* first );

	const char* node_kind_name ( node_kind of );

	void syntax_write ( stock::writer& out, const node* from );

	void syntax_write_all ( stock::writer& out, const node* first );

}