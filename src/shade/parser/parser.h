#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "shade/store/store.h"
#include "shade/problems/problems.h"
#include "shade/lexer/lexer.h"
#include "shade/syntax/syntax.h"

#define PARSER_DEPTH_MOST 160

namespace shade {

	struct parser {

		const token* tokens = nullptr;
		int32_t count = 0;
		int32_t at = 0;
		const char* letters = nullptr;
		int32_t file = 0;
		int32_t depth = 0;
		bool broken = false;
		store* memory = nullptr;
		problems* report = nullptr;

	};

	node* parse ( const char* letters, int32_t size, int32_t file, store& memory, problems& report );

	node* parse_tokens ( parser& from );

	const token& parse_peek ( const parser& from, int32_t ahead );

	bool parse_is ( const parser& from, token_kind kind );

	bool parse_accept ( parser& from, token_kind kind );

	bool parse_expect ( parser& from, token_kind kind );

	void parse_problem ( parser& from, const char* wanted );

	spot parse_spot ( const parser& from );

	slice parse_name ( parser& from );

	void parse_skip ( parser& from, bool top );

	node* parse_top ( parser& from );

	slice parse_tag ( parser& from, spot& where );

	node* parse_named ( parser& from, token_kind stage, node* group, slice tag, spot tag_where );

	node* parse_type ( parser& from );

	node* parse_field ( parser& from, node_kind kind, bool parameter );

	node* parse_members ( parser& from );

	node* parse_function ( parser& from, token_kind stage, node* group, node* returns, slice name, spot where );

	node* parse_block ( parser& from );

	node* parse_statement ( parser& from );

	node* parse_statement_kind ( parser& from );

	node* parse_if ( parser& from );

	node* parse_for ( parser& from );

	node* parse_while ( parser& from );

	node* parse_do ( parser& from );

	node* parse_return ( parser& from );

	node* parse_mark ( parser& from, node_kind kind );

	node* parse_plain ( parser& from );

	node* parse_test ( parser& from );

	node* parse_declare ( parser& from, bool constant );

	node* parse_initializer ( parser& from );

	node* parse_expression ( parser& from );

	node* parse_assignment ( parser& from );

	node* parse_choose ( parser& from );

	int32_t parse_binding ( token_kind kind );

	node* parse_binary ( parser& from, int32_t least );

	node* parse_unary ( parser& from );

	node* parse_postfix ( parser& from );

	node* parse_primary ( parser& from );

	node* parse_arguments ( parser& from );

}