#include "shade/parser/parser.h"

shade::node* shade::parse ( const char* letters, int32_t size, int32_t file, store& memory, problems& report ) {

	stock::list < token > tokens;
	parser from;

	lex ( letters, size, file, report, tokens );
	from.tokens = tokens.data ( );
	from.count = tokens.count ( );
	from.letters = letters;
	from.file = file;
	from.memory = &memory;
	from.report = &report;

	return parse_tokens ( from );

}

shade::node* shade::parse_tokens ( parser& from ) {

	node* first = nullptr;
	node* last = nullptr;

	while ( !parse_is ( from, token_kind::END ) ) {

		int32_t began = from.at;
		node* made = parse_top ( from );

		if ( from.broken ) {

			parse_skip ( from, true );
			from.broken = false;

		}

		if ( from.at == began )
			from.at++;

		if ( !made || made->kind == node_kind::BROKEN )
			continue;

		if ( last )
			last->next = made;
		else
			first = made;

		last = made;

	}

	return first;

}

const shade::token& shade::parse_peek ( const parser& from, int32_t ahead ) {

	int32_t at = from.at + ahead;

	return from.tokens [ at < from.count ? at : from.count - 1 ];

}

bool shade::parse_is ( const parser& from, token_kind kind ) {

	return parse_peek ( from, 0 ).kind == kind;

}

bool shade::parse_accept ( parser& from, token_kind kind ) {

	if ( !parse_is ( from, kind ) )
		return false;

	from.at++;

	return true;

}

bool shade::parse_expect ( parser& from, token_kind kind ) {

	if ( from.broken )
		return false;

	if ( parse_accept ( from, kind ) )
		return true;

	const char* wanted [ ] = { "'('", "')'", "'{'", "'}'", "'['", "']'", "';'", "','", "'.'", "':'" };
	int32_t index = static_cast < int32_t > ( kind ) - static_cast < int32_t > ( token_kind::LEFT_PAREN );

	if ( index >= 0 && index < 10 )
		parse_problem ( from, wanted [ index ] );
	else if ( kind == token_kind::NAME )
		parse_problem ( from, "a name" );
	else if ( kind == token_kind::TEXT )
		parse_problem ( from, "a file name in quotes" );
	else
		parse_problem ( from, token_kind_text ( kind ) );

	return false;

}

void shade::parse_problem ( parser& from, const char* wanted ) {

	if ( from.broken )
		return;

	const token& found = parse_peek ( from, 0 );

	from.broken = true;

	if ( found.kind == token_kind::END )
		fail ( *from.report, spot { from.file, found.at }, "expected % but the file ended", wanted );
	else
		fail ( *from.report, spot { from.file, found.at }, "expected % but found '%'", wanted, slice { from.letters + found.at, found.size } );

}

shade::spot shade::parse_spot ( const parser& from ) {

	return spot { from.file, parse_peek ( from, 0 ).at };

}

shade::slice shade::parse_name ( parser& from ) {

	const token& found = parse_peek ( from, 0 );

	if ( found.kind != token_kind::NAME ) {

		parse_problem ( from, "a name" );

		return slice { };

	}

	from.at++;

	return slice { from.letters + found.at, found.size };

}

void shade::parse_skip ( parser& from, bool top ) {

	int32_t depth = 0;

	while ( !parse_is ( from, token_kind::END ) ) {

		token_kind kind = parse_peek ( from, 0 ).kind;

		if ( depth == 0 && kind == token_kind::SEMICOLON ) {

			from.at++;

			return;

		}

		if ( kind == token_kind::LEFT_BRACE ) {

			depth++;

		} else if ( kind == token_kind::RIGHT_BRACE ) {

			if ( depth == 0 ) {

				if ( top )
					from.at++;

				return;

			}

			depth--;

			if ( depth == 0 && top ) {

				from.at++;
				parse_accept ( from, token_kind::SEMICOLON );

				return;

			}

		} else if ( depth == 0 && top && ( kind == token_kind::STRUCTURE || kind == token_kind::UNIFORM || kind == token_kind::CONST || kind == token_kind::OPTION || kind == token_kind::IMPORT || kind == token_kind::VERTEX || kind == token_kind::PIXEL || kind == token_kind::COMPUTE || kind == token_kind::LEFT_BRACKET ) ) {

			return;

		}

		from.at++;

	}

}

shade::node* shade::parse_top ( parser& from ) {

	slice tag;
	spot tag_where = parse_spot ( from );

	if ( parse_is ( from, token_kind::LEFT_BRACKET ) )
		tag = parse_tag ( from, tag_where );

	spot where = parse_spot ( from );
	token_kind kind = parse_peek ( from, 0 ).kind;
	node* made = nullptr;

	if ( tag.size > 0 && kind != token_kind::UNIFORM && kind != token_kind::NAME && !from.broken )
		fail ( *from.report, tag_where, "only resources take a frequency tag" );

	switch ( kind ) {

		case token_kind::IMPORT: {

			from.at++;
			made = node_new ( *from.memory, node_kind::IMPORT, where );

			const token& file = parse_peek ( from, 0 );

			if ( parse_expect ( from, token_kind::TEXT ) )
				made->name = slice { from.letters + file.at + 1, file.size - 2 };

			parse_expect ( from, token_kind::SEMICOLON );

			return made;

		}

		case token_kind::STRUCTURE:
		case token_kind::UNIFORM:

			from.at++;
			made = node_new ( *from.memory, kind == token_kind::STRUCTURE ? node_kind::STRUCTURE : node_kind::UNIFORM, where );
			made->label = tag;
			made->name = parse_name ( from );

			if ( !from.broken )
				made->first = parse_members ( from );

			parse_accept ( from, token_kind::SEMICOLON );

			return made;

		case token_kind::CONST:
		case token_kind::OPTION:

			from.at++;
			made = parse_field ( from, kind == token_kind::CONST ? node_kind::CONSTANT : node_kind::OPTION, false );
			made->where = where;

			if ( parse_expect ( from, token_kind::ASSIGN ) )
				made->third = parse_initializer ( from );

			parse_expect ( from, token_kind::SEMICOLON );

			return made;

		case token_kind::VERTEX:
		case token_kind::PIXEL:
		case token_kind::COMPUTE:

			from.at++;

			return parse_named ( from, kind, kind == token_kind::COMPUTE ? parse_arguments ( from ) : nullptr, tag, tag_where );

		case token_kind::NAME:
			return parse_named ( from, token_kind::END, nullptr, tag, tag_where );

		default:
			parse_problem ( from, "a declaration" );

			return nullptr;

	}

}

shade::slice shade::parse_tag ( parser& from, spot& where ) {

	parse_expect ( from, token_kind::LEFT_BRACKET );
	where = parse_spot ( from );

	slice tag = parse_name ( from );

	parse_expect ( from, token_kind::RIGHT_BRACKET );

	if ( parse_is ( from, token_kind::LEFT_BRACKET ) && !from.broken )
		fail ( *from.report, parse_spot ( from ), "a resource takes only one frequency tag" );

	while ( parse_accept ( from, token_kind::LEFT_BRACKET ) ) {

		parse_name ( from );
		parse_expect ( from, token_kind::RIGHT_BRACKET );

	}

	return tag;

}

shade::node* shade::parse_named ( parser& from, token_kind stage, node* group, slice tag, spot tag_where ) {

	node* written = parse_type ( from );
	spot where = parse_spot ( from );
	slice name = parse_name ( from );

	if ( from.broken )
		return nullptr;

	if ( stage != token_kind::END )
		return parse_function ( from, stage, group, written, name, where );

	if ( parse_is ( from, token_kind::LEFT_PAREN ) ) {

		if ( tag.size > 0 )
			fail ( *from.report, tag_where, "only resources take a frequency tag" );

		return parse_function ( from, stage, nullptr, written, name, where );

	}

	node* made = node_new ( *from.memory, node_kind::RESOURCE, where );
	node** next = &made->second;

	made->first = written;
	made->name = name;
	made->label = tag;

	while ( parse_is ( from, token_kind::LEFT_BRACKET ) && !from.broken ) {

		from.at++;
		*next = parse_expression ( from );
		parse_expect ( from, token_kind::RIGHT_BRACKET );

		if ( *next )
			next = &( *next )->next;

	}

	parse_expect ( from, token_kind::SEMICOLON );

	return made;

}

shade::node* shade::parse_type ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::TYPE, parse_spot ( from ) );

	made->name = parse_name ( from );

	if ( !from.broken && parse_accept ( from, token_kind::LESS ) ) {

		made->first = parse_type ( from );
		parse_expect ( from, token_kind::GREATER );

	}

	return made;

}

shade::node* shade::parse_field ( parser& from, node_kind kind, bool parameter ) {

	node* made = node_new ( *from.memory, kind, parse_spot ( from ) );

	if ( parameter && parse_is ( from, token_kind::NAME ) && parse_peek ( from, 1 ).kind == token_kind::NAME && parse_peek ( from, 2 ).kind == token_kind::NAME ) {

		const token& word = parse_peek ( from, 0 );
		slice written { from.letters + word.at, word.size };

		if ( slice_is ( written, "out" ) )
			made->operation = token_kind::OUT;
		else if ( slice_is ( written, "inout" ) )
			made->operation = token_kind::INOUT;

		if ( made->operation != token_kind::END || slice_is ( written, "in" ) )
			from.at++;

	}

	made->first = parse_type ( from );
	made->where = parse_spot ( from );
	made->name = parse_name ( from );

	node* last = nullptr;

	while ( !from.broken && parse_accept ( from, token_kind::LEFT_BRACKET ) ) {

		node* size = parse_expression ( from );

		parse_expect ( from, token_kind::RIGHT_BRACKET );

		if ( last )
			last->next = size;
		else
			made->second = size;

		last = size;

	}

	if ( !from.broken && parse_accept ( from, token_kind::COLON ) )
		made->label = parse_name ( from );

	return made;

}

shade::node* shade::parse_members ( parser& from ) {

	node* first = nullptr;
	node* last = nullptr;

	if ( !parse_expect ( from, token_kind::LEFT_BRACE ) )
		return nullptr;

	while ( !parse_is ( from, token_kind::RIGHT_BRACE ) && !parse_is ( from, token_kind::END ) ) {

		int32_t began = from.at;
		node* made = parse_field ( from, node_kind::FIELD, false );

		parse_expect ( from, token_kind::SEMICOLON );

		if ( from.broken ) {

			parse_skip ( from, false );
			from.broken = false;

			if ( from.at == began )
				from.at++;

			continue;

		}

		if ( last )
			last->next = made;
		else
			first = made;

		last = made;

	}

	parse_expect ( from, token_kind::RIGHT_BRACE );

	return first;

}

shade::node* shade::parse_function ( parser& from, token_kind stage, node* group, node* returns, slice name, spot where ) {

	node* made = node_new ( *from.memory, node_kind::FUNCTION, where );
	node* last = nullptr;

	made->name = name;
	made->operation = stage;
	made->first = returns;
	made->fourth = group;
	parse_expect ( from, token_kind::LEFT_PAREN );

	if ( !from.broken && !parse_is ( from, token_kind::RIGHT_PAREN ) ) {

		do {

			node* parameter = parse_field ( from, node_kind::FIELD, true );

			if ( last )
				last->next = parameter;
			else
				made->second = parameter;

			last = parameter;

		} while ( !from.broken && parse_accept ( from, token_kind::COMMA ) );

	}

	parse_expect ( from, token_kind::RIGHT_PAREN );

	if ( !from.broken && parse_accept ( from, token_kind::COLON ) )
		made->label = parse_name ( from );

	if ( from.broken )
		return made;

	if ( !parse_is ( from, token_kind::LEFT_BRACE ) ) {

		parse_problem ( from, "the function's body in { }" );

		return made;

	}

	made->third = parse_block ( from );

	return made;

}

shade::node* shade::parse_block ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::BLOCK, parse_spot ( from ) );
	node* last = nullptr;

	if ( !parse_expect ( from, token_kind::LEFT_BRACE ) )
		return made;

	while ( !parse_is ( from, token_kind::RIGHT_BRACE ) && !parse_is ( from, token_kind::END ) ) {

		int32_t began = from.at;
		node* statement = parse_statement ( from );

		if ( from.broken ) {

			parse_skip ( from, false );
			from.broken = false;

			if ( from.at == began && !parse_is ( from, token_kind::RIGHT_BRACE ) )
				from.at++;

		}

		if ( !statement || statement->kind == node_kind::BROKEN )
			continue;

		if ( last )
			last->next = statement;
		else
			made->first = statement;

		last = statement;

	}

	parse_expect ( from, token_kind::RIGHT_BRACE );

	return made;

}

shade::node* shade::parse_statement ( parser& from ) {

	if ( from.depth >= PARSER_DEPTH_MOST ) {

		if ( !from.broken )
			fail ( *from.report, parse_spot ( from ), "this is nested too deeply" );

		from.broken = true;

		return nullptr;

	}

	from.depth++;

	node* made = parse_statement_kind ( from );

	from.depth--;

	return made;

}

shade::node* shade::parse_statement_kind ( parser& from ) {

	token_kind kind = parse_peek ( from, 0 ).kind;

	switch ( kind ) {

		case token_kind::LEFT_BRACE: return parse_block ( from );
		case token_kind::IF: return parse_if ( from );
		case token_kind::FOR: return parse_for ( from );
		case token_kind::WHILE: return parse_while ( from );
		case token_kind::DO: return parse_do ( from );
		case token_kind::BREAK: return parse_mark ( from, node_kind::BREAK );
		case token_kind::CONTINUE: return parse_mark ( from, node_kind::CONTINUE );
		case token_kind::DISCARD: return parse_mark ( from, node_kind::DISCARD );
		case token_kind::RETURN: return parse_return ( from );
		case token_kind::SEMICOLON: return parse_mark ( from, node_kind::EMPTY );

		case token_kind::CONST:

			from.at++;

			return parse_declare ( from, true );

		default:
			return kind == token_kind::NAME && parse_peek ( from, 1 ).kind == token_kind::NAME ? parse_declare ( from, false ) : parse_plain ( from );

	}

}

shade::node* shade::parse_if ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::IF, parse_spot ( from ) );

	from.at++;
	made->first = parse_test ( from );

	if ( !from.broken )
		made->second = parse_statement ( from );

	if ( !from.broken && parse_accept ( from, token_kind::ELSE ) )
		made->third = parse_statement ( from );

	return made;

}

shade::node* shade::parse_for ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::FOR, parse_spot ( from ) );

	from.at++;
	parse_expect ( from, token_kind::LEFT_PAREN );

	if ( from.broken )
		return made;

	if ( parse_accept ( from, token_kind::CONST ) )
		made->first = parse_declare ( from, true );
	else if ( parse_is ( from, token_kind::NAME ) && parse_peek ( from, 1 ).kind == token_kind::NAME )
		made->first = parse_declare ( from, false );
	else if ( !parse_accept ( from, token_kind::SEMICOLON ) )
		made->first = parse_plain ( from );

	if ( !from.broken && !parse_is ( from, token_kind::SEMICOLON ) )
		made->second = parse_expression ( from );

	parse_expect ( from, token_kind::SEMICOLON );

	if ( !from.broken && !parse_is ( from, token_kind::RIGHT_PAREN ) )
		made->third = parse_expression ( from );

	parse_expect ( from, token_kind::RIGHT_PAREN );

	if ( !from.broken )
		made->fourth = parse_statement ( from );

	return made;

}

shade::node* shade::parse_while ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::WHILE, parse_spot ( from ) );

	from.at++;
	made->first = parse_test ( from );

	if ( !from.broken )
		made->fourth = parse_statement ( from );

	return made;

}

shade::node* shade::parse_do ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::DO, parse_spot ( from ) );

	from.at++;
	made->fourth = parse_statement ( from );

	if ( from.broken )
		return made;

	parse_expect ( from, token_kind::WHILE );
	made->first = parse_test ( from );
	parse_expect ( from, token_kind::SEMICOLON );

	return made;

}

shade::node* shade::parse_return ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::RETURN, parse_spot ( from ) );

	from.at++;

	if ( !parse_is ( from, token_kind::SEMICOLON ) )
		made->first = parse_expression ( from );

	parse_expect ( from, token_kind::SEMICOLON );

	return made;

}

shade::node* shade::parse_mark ( parser& from, node_kind kind ) {

	node* made = node_new ( *from.memory, kind, parse_spot ( from ) );

	from.at++;

	if ( kind != node_kind::EMPTY )
		parse_expect ( from, token_kind::SEMICOLON );

	return made;

}

shade::node* shade::parse_plain ( parser& from ) {

	node* made = node_new ( *from.memory, node_kind::EXPRESSION, parse_spot ( from ) );

	made->first = parse_expression ( from );
	parse_expect ( from, token_kind::SEMICOLON );

	return made;

}

shade::node* shade::parse_test ( parser& from ) {

	parse_expect ( from, token_kind::LEFT_PAREN );

	node* made = parse_expression ( from );

	parse_expect ( from, token_kind::RIGHT_PAREN );

	return made;

}

shade::node* shade::parse_declare ( parser& from, bool constant ) {

	node* made = node_new ( *from.memory, node_kind::DECLARE, parse_spot ( from ) );
	node* written = parse_type ( from );
	node* last = nullptr;

	made->constant = constant;

	do {

		node* field = node_new ( *from.memory, node_kind::FIELD, parse_spot ( from ) );
		node* size_last = nullptr;

		field->first = written;
		field->constant = constant;
		field->name = parse_name ( from );

		while ( !from.broken && parse_accept ( from, token_kind::LEFT_BRACKET ) ) {

			node* size = parse_expression ( from );

			parse_expect ( from, token_kind::RIGHT_BRACKET );

			if ( size_last )
				size_last->next = size;
			else
				field->second = size;

			size_last = size;

		}

		if ( !from.broken && parse_accept ( from, token_kind::ASSIGN ) )
			field->third = parse_initializer ( from );

		if ( last )
			last->next = field;
		else
			made->first = field;

		last = field;

	} while ( !from.broken && parse_accept ( from, token_kind::COMMA ) );

	parse_expect ( from, token_kind::SEMICOLON );

	return made;

}

shade::node* shade::parse_initializer ( parser& from ) {

	if ( !parse_is ( from, token_kind::LEFT_BRACE ) )
		return parse_assignment ( from );

	node* made = node_new ( *from.memory, node_kind::LIST, parse_spot ( from ) );
	node* last = nullptr;

	if ( from.depth >= PARSER_DEPTH_MOST ) {

		if ( !from.broken )
			fail ( *from.report, made->where, "this is nested too deeply" );

		from.broken = true;

		return made;

	}

	from.depth++;
	from.at++;

	while ( !from.broken && !parse_is ( from, token_kind::RIGHT_BRACE ) ) {

		node* item = parse_initializer ( from );

		if ( last )
			last->next = item;
		else
			made->first = item;

		last = item;

		if ( !parse_accept ( from, token_kind::COMMA ) )
			break;

	}

	parse_expect ( from, token_kind::RIGHT_BRACE );
	from.depth--;

	return made;

}

shade::node* shade::parse_expression ( parser& from ) {

	return parse_assignment ( from );

}

shade::node* shade::parse_assignment ( parser& from ) {

	node* left = parse_choose ( from );
	token_kind kind = parse_peek ( from, 0 ).kind;

	if ( from.broken || kind < token_kind::ASSIGN || kind > token_kind::SHIFT_RIGHT_ASSIGN )
		return left;

	node* made = node_new ( *from.memory, node_kind::ASSIGN, parse_spot ( from ) );

	from.at++;
	made->operation = kind;
	made->first = left;
	made->second = parse_assignment ( from );

	return made;

}

shade::node* shade::parse_choose ( parser& from ) {

	node* test = parse_binary ( from, 1 );

	if ( from.broken || !parse_is ( from, token_kind::QUESTION ) )
		return test;

	node* made = node_new ( *from.memory, node_kind::CHOOSE, parse_spot ( from ) );

	from.at++;
	made->first = test;
	made->second = parse_expression ( from );
	parse_expect ( from, token_kind::COLON );

	if ( !from.broken )
		made->third = parse_choose ( from );

	return made;

}

int32_t shade::parse_binding ( token_kind kind ) {

	switch ( kind ) {

		case token_kind::BAR_BAR:
			return 1;

		case token_kind::AND_AND:
			return 2;

		case token_kind::BAR:
			return 3;

		case token_kind::CARET:
			return 4;

		case token_kind::AMPERSAND:
			return 5;

		case token_kind::EQUAL_EQUAL:
		case token_kind::BANG_EQUAL:
			return 6;

		case token_kind::LESS:
		case token_kind::GREATER:
		case token_kind::LESS_EQUAL:
		case token_kind::GREATER_EQUAL:
			return 7;

		case token_kind::SHIFT_LEFT:
		case token_kind::SHIFT_RIGHT:
			return 8;

		case token_kind::PLUS:
		case token_kind::MINUS:
			return 9;

		case token_kind::STAR:
		case token_kind::SLASH:
		case token_kind::PERCENT:
			return 10;

		default:
			return 0;

	}

}

shade::node* shade::parse_binary ( parser& from, int32_t least ) {

	node* left = parse_unary ( from );

	while ( !from.broken ) {

		token_kind kind = parse_peek ( from, 0 ).kind;
		int32_t binding = parse_binding ( kind );

		if ( binding == 0 || binding < least )
			break;

		node* made = node_new ( *from.memory, node_kind::BINARY, parse_spot ( from ) );

		from.at++;
		made->operation = kind;
		made->first = left;
		made->second = parse_binary ( from, binding + 1 );
		left = made;

	}

	return left;

}

shade::node* shade::parse_unary ( parser& from ) {

	spot where = parse_spot ( from );
	token_kind kind = parse_peek ( from, 0 ).kind;
	node* made = nullptr;

	if ( from.depth >= PARSER_DEPTH_MOST ) {

		if ( !from.broken )
			fail ( *from.report, where, "this is nested too deeply" );

		from.broken = true;

		return node_new ( *from.memory, node_kind::BROKEN, where );

	}

	from.depth++;

	if ( kind == token_kind::MINUS || kind == token_kind::PLUS || kind == token_kind::BANG || kind == token_kind::TILDE ) {

		from.at++;
		made = node_new ( *from.memory, node_kind::UNARY, where );
		made->operation = kind;
		made->first = parse_unary ( from );

	} else if ( kind == token_kind::PLUS_PLUS || kind == token_kind::MINUS_MINUS ) {

		from.at++;
		made = node_new ( *from.memory, node_kind::STEP, where );
		made->operation = kind;
		made->prefix = true;
		made->first = parse_unary ( from );

	} else {

		made = parse_postfix ( from );

	}

	from.depth--;

	return made;

}

shade::node* shade::parse_postfix ( parser& from ) {

	node* base = parse_primary ( from );

	while ( !from.broken ) {

		spot where = parse_spot ( from );

		if ( parse_accept ( from, token_kind::LEFT_BRACKET ) ) {

			node* made = node_new ( *from.memory, node_kind::INDEX, where );

			made->first = base;
			made->second = parse_expression ( from );
			parse_expect ( from, token_kind::RIGHT_BRACKET );
			base = made;

		} else if ( parse_accept ( from, token_kind::DOT ) ) {

			node* made = node_new ( *from.memory, node_kind::MEMBER, parse_spot ( from ) );

			made->first = base;
			made->name = parse_name ( from );
			base = made;

		} else if ( parse_is ( from, token_kind::PLUS_PLUS ) || parse_is ( from, token_kind::MINUS_MINUS ) ) {

			node* made = node_new ( *from.memory, node_kind::STEP, where );

			made->operation = parse_peek ( from, 0 ).kind;
			made->first = base;
			from.at++;
			base = made;

		} else {

			break;

		}

	}

	return base;

}

shade::node* shade::parse_primary ( parser& from ) {

	const token& found = parse_peek ( from, 0 );
	spot where = parse_spot ( from );
	node* made = nullptr;

	switch ( found.kind ) {

		case token_kind::WHOLE:
		case token_kind::REAL:
			made = node_new ( *from.memory, node_kind::NUMBER, where );
			made->bits = found.bits;
			made->real = found.kind == token_kind::REAL;
			made->whole_unsigned = found.whole_unsigned;
			made->literal = true;
			from.at++;

			return made;

		case token_kind::TRUE:
		case token_kind::FALSE:
			made = node_new ( *from.memory, node_kind::TRUTH, where );
			made->bits = found.kind == token_kind::TRUE ? 1 : 0;
			from.at++;

			return made;

		case token_kind::NAME:
			from.at++;
			made = node_new ( *from.memory, node_kind::NAME, where );
			made->name = slice { from.letters + found.at, found.size };

			if ( parse_is ( from, token_kind::LEFT_PAREN ) ) {

				made->kind = node_kind::CALL;
				made->first = parse_arguments ( from );

			}

			return made;

		case token_kind::LEFT_PAREN:
			from.at++;
			made = parse_expression ( from );
			parse_expect ( from, token_kind::RIGHT_PAREN );

			return made;

		default:
			parse_problem ( from, "an expression" );

			return node_new ( *from.memory, node_kind::BROKEN, where );

	}

}

shade::node* shade::parse_arguments ( parser& from ) {

	node* first = nullptr;
	node* last = nullptr;

	if ( !parse_expect ( from, token_kind::LEFT_PAREN ) )
		return nullptr;

	if ( parse_accept ( from, token_kind::RIGHT_PAREN ) )
		return nullptr;

	do {

		node* made = parse_assignment ( from );

		if ( last )
			last->next = made;
		else
			first = made;

		last = made;

	} while ( !from.broken && parse_accept ( from, token_kind::COMMA ) );

	parse_expect ( from, token_kind::RIGHT_PAREN );

	return first;

}