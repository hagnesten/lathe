#include "code/reflect/declarations/declarations.h"
#include "code/reflect/constants/constants.h"
#include "stock/strings/writer/writer.h"

bool code::declare_read ( const source_file& file, declared_unit& into, problems& report ) {

	declare_reader reader;
	int32_t errors = report.errors;

	reader.file = &file;
	reader.letters = file.text ( );
	reader.tokens = file.tokens.data ( );
	reader.count = file.tokens.count ( );
	reader.report = &report;
	reader.into = &into;

	while ( reader.at < reader.count ) {

		int32_t before = reader.at;

		declare_scope ( reader, nullptr, stock::text ( ) );

		if ( reader.at < reader.count && declare_at_mark ( reader, "}" ) ) {

			declare_problem ( reader, "a closing brace with nothing open" );
			reader.at++;

		}

		if ( reader.at == before )
			reader.at++;

	}

	return report.errors == errors;

}

bool code::declare_at_mark ( const declare_reader& reader, const char* mark, int32_t ahead ) {

	int32_t at = reader.at + ahead;

	return at < reader.count && reader.tokens [ at ].kind == token_kind::MARK && token_mark ( reader.tokens [ at ], mark );

}

bool code::declare_at_name ( const declare_reader& reader, const char* name, int32_t ahead ) {

	int32_t at = reader.at + ahead;

	return at < reader.count && reader.tokens [ at ].kind == token_kind::NAME && token_is ( reader.letters, reader.tokens [ at ], name );

}

bool code::declare_is_name ( const declare_reader& reader, int32_t ahead ) {

	int32_t at = reader.at + ahead;

	return at < reader.count && reader.tokens [ at ].kind == token_kind::NAME;

}

stock::text code::declare_text ( const declare_reader& reader, int32_t index ) {

	if ( index < 0 || index >= reader.count )
		return stock::text ( );

	return token_text ( reader.letters, reader.tokens [ index ] );

}

stock::text code::declare_span ( const declare_reader& reader, int32_t from, int32_t to ) {

	stock::writer out;

	for ( int32_t i = from; i < to && i < reader.count; i++ ) {

		if ( i > from )
			out.letter ( ' ' );

		out.add ( reader.letters + reader.tokens [ i ].at, reader.tokens [ i ].size );

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

void code::declare_problem ( declare_reader& reader, const char* message ) {

	const token* at = reader.at < reader.count ? &reader.tokens [ reader.at ] : ( reader.count > 0 ? &reader.tokens [ reader.count - 1 ] : nullptr );

	reader.report->add ( problem_level::ERROR, reader.file->name.get ( ), at ? at->line : 0, at ? at->column : 0, message );

}

void code::declare_skip_group ( declare_reader& reader ) {

	int32_t depth = 0;

	while ( reader.at < reader.count ) {

		const token& one = reader.tokens [ reader.at ];

		if ( one.kind == token_kind::MARK ) {

			if ( token_mark ( one, "(" ) || token_mark ( one, "[" ) || token_mark ( one, "{" ) )
				depth++;
			else if ( token_mark ( one, ")" ) || token_mark ( one, "]" ) || token_mark ( one, "}" ) )
				depth--;

		}

		reader.at++;

		if ( depth <= 0 )
			return;

	}

}

void code::declare_skip_angles ( declare_reader& reader ) {

	int32_t depth = 0;

	while ( reader.at < reader.count ) {

		if ( declare_at_mark ( reader, "(" ) || declare_at_mark ( reader, "[" ) || declare_at_mark ( reader, "{" ) ) {

			declare_skip_group ( reader );

			continue;

		}

		if ( declare_at_mark ( reader, "<" ) )
			depth++;
		else if ( declare_at_mark ( reader, ">" ) )
			depth--;
		else if ( declare_at_mark ( reader, ">>" ) )
			depth -= 2;
		else if ( declare_at_mark ( reader, ";" ) || declare_at_mark ( reader, "}" ) )
			return;

		reader.at++;

		if ( depth <= 0 )
			return;

	}

}

void code::declare_skip_statement ( declare_reader& reader ) {

	while ( reader.at < reader.count ) {

		if ( declare_at_mark ( reader, ";" ) ) {

			reader.at++;

			return;

		}

		if ( declare_at_mark ( reader, "}" ) )
			return;

		if ( declare_at_mark ( reader, "(" ) || declare_at_mark ( reader, "[" ) || declare_at_mark ( reader, "{" ) ) {

			declare_skip_group ( reader );

			continue;

		}

		reader.at++;

	}

}

void code::declare_skip_declaration ( declare_reader& reader ) {

	while ( reader.at < reader.count ) {

		if ( declare_at_mark ( reader, ";" ) ) {

			reader.at++;

			return;

		}

		if ( declare_at_mark ( reader, "}" ) )
			return;

		if ( declare_at_mark ( reader, "{" ) ) {

			declare_skip_group ( reader );

			if ( declare_at_mark ( reader, ";" ) )
				reader.at++;

			return;

		}

		if ( declare_at_mark ( reader, "(" ) || declare_at_mark ( reader, "[" ) ) {

			declare_skip_group ( reader );

			continue;

		}

		reader.at++;

	}

}

void code::declare_scope ( declare_reader& reader, declaration* holder, const stock::text& outer ) {

	if ( ++reader.depth > DECLARE_DEPTH_MOST ) {

		declare_problem ( reader, "declarations nest too deeply" );
		reader.depth--;
		reader.at = reader.count;

		return;

	}

	stock::list < declared_attribute > pending;

	while ( reader.at < reader.count && !declare_at_mark ( reader, "}" ) ) {

		int32_t before = reader.at;

		if ( declare_at_mark ( reader, ";" ) ) {

			reader.at++;
			pending.clear ( );

			continue;

		}

		if ( declare_at_mark ( reader, "[" ) && declare_at_mark ( reader, "[", 1 ) ) {

			declare_attributes ( reader, pending );

			continue;

		}

		if ( declare_at_name ( reader, "inline" ) && declare_at_name ( reader, "namespace", 1 ) )
			reader.at++;

		if ( declare_at_name ( reader, "namespace" ) ) {

			reader.at++;

			stock::text name;

			if ( declare_is_name ( reader ) )
				name = declare_qualified ( reader );

			if ( !declare_at_mark ( reader, "{" ) || holder ) {

				declare_skip_statement ( reader );

				continue;

			}

			reader.at++;

			stock::writer full;

			if ( !reader.spaces.empty ( ) && !name.empty ( ) )
				full.add ( reader.spaces.back ( ) ).add ( "::" );

			full.add ( name.empty ( ) && !reader.spaces.empty ( ) ? reader.spaces.back ( ) : name );
			reader.spaces.push ( stock::text ( full.get ( ), full.size ( ) ) );
			declare_scope ( reader, nullptr, stock::text ( ) );
			reader.spaces.pop ( );

			if ( declare_at_mark ( reader, "}" ) )
				reader.at++;
			else
				declare_problem ( reader, "a namespace is never closed" );

			pending.clear ( );

			continue;

		}

		if ( declare_at_name ( reader, "template" ) ) {

			reader.at++;

			if ( declare_at_mark ( reader, "<" ) )
				declare_skip_angles ( reader );

			if ( !reader.into->every_template )
				declare_skip_declaration ( reader );

			pending.clear ( );

			continue;

		}

		if ( holder && ( declare_at_name ( reader, "public" ) || declare_at_name ( reader, "private" ) || declare_at_name ( reader, "protected" ) ) && declare_at_mark ( reader, ":", 1 ) ) {

			reader.at += 2;

			continue;

		}

		if ( declare_at_name ( reader, "extern" ) && reader.at + 1 < reader.count && reader.tokens [ reader.at + 1 ].kind == token_kind::STRING && declare_at_mark ( reader, "{", 2 ) ) {

			reader.at += 2;
			declare_scope ( reader, nullptr, stock::text ( ) );

			if ( declare_at_mark ( reader, "}" ) )
				reader.at++;

			continue;

		}

		if ( declare_at_name ( reader, "using" ) || declare_at_name ( reader, "typedef" ) || declare_at_name ( reader, "static_assert" ) || declare_at_name ( reader, "friend" ) ) {

			declare_skip_statement ( reader );
			pending.clear ( );

			continue;

		}

		if ( declare_at_name ( reader, "struct" ) || declare_at_name ( reader, "class" ) || declare_at_name ( reader, "union" ) ) {

			int32_t look = 1;

			while ( declare_at_mark ( reader, "[", look ) ) {

				int32_t depth = 0;

				do {

					depth += declare_at_mark ( reader, "[", look ) ? 1 : declare_at_mark ( reader, "]", look ) ? -1 : 0;
					look++;

				} while ( depth > 0 && reader.at + look < reader.count );

			}

			int32_t after = look;

			while ( declare_is_name ( reader, after ) || declare_at_mark ( reader, "::", after ) )
				after++;

			if ( declare_at_mark ( reader, "{", after ) || declare_at_mark ( reader, ":", after ) || ( declare_at_mark ( reader, "[", 1 ) && declare_at_mark ( reader, "[", 2 ) ) ) {

				declare_struct ( reader, pending, outer );
				pending.clear ( );

				continue;

			}

		}

		if ( declare_at_name ( reader, "enum" ) ) {

			int32_t look = 1;

			while ( look < 64 && reader.at + look < reader.count && !declare_at_mark ( reader, ";", look ) && !declare_at_mark ( reader, "{", look ) && !declare_at_mark ( reader, "}", look ) )
				look++;

			if ( declare_at_mark ( reader, "{", look ) ) {

				declare_enum ( reader, pending, outer );
				pending.clear ( );

				continue;

			}

			declare_skip_statement ( reader );
			pending.clear ( );

			continue;

		}

		declare_member_or_function ( reader, pending, holder, outer );
		pending.clear ( );

		if ( reader.at == before )
			reader.at++;

	}

	reader.depth--;

}

bool code::declare_attributes ( declare_reader& reader, stock::list < declared_attribute >& out ) {

	while ( declare_at_mark ( reader, "[" ) && declare_at_mark ( reader, "[", 1 ) ) {

		reader.at += 2;

		if ( declare_at_name ( reader, "using" ) ) {

			while ( reader.at < reader.count && !declare_at_mark ( reader, ":" ) && !declare_at_mark ( reader, "]" ) )
				reader.at++;

			if ( declare_at_mark ( reader, ":" ) )
				reader.at++;

		}

		while ( reader.at < reader.count && !declare_at_mark ( reader, "]" ) ) {

			int32_t before = reader.at;

			if ( declare_at_mark ( reader, "," ) ) {

				reader.at++;

				continue;

			}

			declared_attribute made;
			const token& first = reader.tokens [ reader.at ];
			bool ours = false;

			made.line = first.line;
			made.column = first.column;

			if ( declare_at_name ( reader, "lathe" ) && declare_at_mark ( reader, "::", 1 ) && declare_is_name ( reader, 2 ) ) {

				made.name = declare_text ( reader, reader.at + 2 );
				reader.at += 3;
				ours = true;

			} else if ( declare_is_name ( reader ) ) {

				declare_qualified ( reader );

			} else {

				reader.at++;

			}

			if ( declare_at_mark ( reader, "(" ) ) {

				if ( ours )
					declare_attribute_arguments ( reader, made );
				else
					declare_skip_group ( reader );

			}

			if ( ours )
				out.push ( stock::move ( made ) );

			if ( reader.at == before )
				reader.at++;

		}

		if ( declare_at_mark ( reader, "]" ) && declare_at_mark ( reader, "]", 1 ) ) {

			reader.at += 2;

		} else {

			declare_problem ( reader, "an attribute list is never closed with ]]" );

			return false;

		}

	}

	return true;

}

void code::declare_attribute_arguments ( declare_reader& reader, declared_attribute& into ) {

	int32_t open = reader.at;

	reader.at++;

	while ( reader.at < reader.count && !declare_at_mark ( reader, ")" ) ) {

		int32_t before = reader.at;

		if ( declare_at_mark ( reader, "," ) ) {

			reader.at++;

			continue;

		}

		declared_argument argument;
		const token& one = reader.tokens [ reader.at ];

		if ( one.kind == token_kind::STRING ) {

			string_value ( reader.letters + one.at, one.size, argument.name );
			reader.at++;

		} else if ( one.kind == token_kind::NAME ) {

			argument.name = declare_qualified ( reader );

			if ( declare_at_mark ( reader, "(" ) ) {

				reader.at++;

				while ( reader.at < reader.count && !declare_at_mark ( reader, ")" ) ) {

					int32_t inner = reader.at;
					const token& value = reader.tokens [ reader.at ];

					if ( declare_at_mark ( reader, "," ) ) {

						reader.at++;

						continue;

					}

					if ( value.kind == token_kind::STRING ) {

						stock::text decoded;

						string_value ( reader.letters + value.at, value.size, decoded );
						argument.values.push ( decoded );
						reader.at++;

					} else if ( value.kind == token_kind::NAME ) {

						argument.values.push ( declare_qualified ( reader ) );

					} else if ( declare_at_mark ( reader, "-" ) && reader.at + 1 < reader.count && reader.tokens [ reader.at + 1 ].kind == token_kind::NUMBER ) {

						argument.values.push ( declare_span ( reader, reader.at, reader.at + 2 ) );
						reader.at += 2;

					} else {

						argument.values.push ( declare_text ( reader, reader.at ) );
						reader.at++;

					}

					if ( reader.at == inner )
						reader.at++;

				}

				if ( declare_at_mark ( reader, ")" ) )
					reader.at++;

			}

		} else if ( declare_at_mark ( reader, "-" ) && reader.at + 1 < reader.count && reader.tokens [ reader.at + 1 ].kind == token_kind::NUMBER ) {

			argument.name = stock::writer ( ).letter ( '-' ).add ( declare_text ( reader, reader.at + 1 ) ).take ( );
			reader.at += 2;

		} else {

			argument.name = declare_text ( reader, reader.at );
			reader.at++;

		}

		into.arguments.push ( stock::move ( argument ) );

		if ( reader.at == before )
			reader.at++;

	}

	if ( declare_at_mark ( reader, ")" ) ) {

		reader.at++;

	} else {

		reader.at = open;
		declare_problem ( reader, "an attribute's arguments are never closed" );
		declare_skip_group ( reader );

	}

}

stock::text code::declare_qualified ( declare_reader& reader ) {

	stock::writer out;

	if ( declare_at_mark ( reader, "::" ) ) {

		out.add ( "::" );
		reader.at++;

	}

	while ( declare_is_name ( reader ) ) {

		out.add ( reader.letters + reader.tokens [ reader.at ].at, reader.tokens [ reader.at ].size );
		reader.at++;

		if ( declare_at_mark ( reader, "::" ) && declare_is_name ( reader, 1 ) ) {

			out.add ( "::" );
			reader.at++;

			continue;

		}

		break;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

int32_t code::declare_type ( declare_reader& reader ) {

	if ( ++reader.depth > DECLARE_DEPTH_MOST ) {

		reader.depth--;
		declare_problem ( reader, "a type nests too deeply" );

		return -1;

	}

	type_ref made;
	stock::writer name;
	const char* basics [ 13 ] = { "unsigned", "signed", "short", "long", "int", "char", "float", "double", "bool", "void", "wchar_t", "char8_t", "char16_t" };

	while ( declare_at_name ( reader, "const" ) || declare_at_name ( reader, "volatile" ) || declare_at_name ( reader, "typename" ) || declare_at_name ( reader, "struct" ) || declare_at_name ( reader, "enum" ) || declare_at_name ( reader, "class" ) ) {

		made.is_const = made.is_const || declare_at_name ( reader, "const" );
		reader.at++;

	}

	bool basic = false;

	for ( bool more = true; more; ) {

		more = false;

		for ( const char* word : basics ) {

			if ( declare_at_name ( reader, word ) ) {

				if ( basic )
					name.letter ( ' ' );

				name.add ( word );
				reader.at++;
				basic = true;
				more = true;

				break;

			}

		}

	}

	if ( !basic ) {

		if ( !declare_is_name ( reader ) && !declare_at_mark ( reader, "::" ) ) {

			reader.depth--;

			return -1;

		}

		name.add ( declare_qualified ( reader ) );

		if ( declare_at_mark ( reader, "<" ) ) {

			reader.at++;

			while ( reader.at < reader.count && !declare_template_close ( reader ) ) {

				int32_t before = reader.at;

				if ( declare_at_mark ( reader, "," ) || ( reader.into->every_template && declare_at_mark ( reader, "..." ) ) ) {

					reader.at++;

					continue;

				}

				int32_t argument = -1;

				if ( reader.tokens [ reader.at ].kind == token_kind::NUMBER ) {

					type_ref number;

					number.name = declare_text ( reader, reader.at );
					reader.at++;
					reader.into->types.push ( stock::move ( number ) );
					argument = reader.into->types.count ( ) - 1;

				} else {

					argument = declare_type ( reader );

				}

				if ( argument >= 0 )
					made.arguments.push ( argument );

				if ( reader.at == before ) {

					declare_problem ( reader, "a template argument the reader cannot follow" );
					declare_skip_statement ( reader );
					reader.depth--;

					return -1;

				}

			}

			if ( declare_at_mark ( reader, "::" ) && declare_is_name ( reader, 1 ) ) {

				name.add ( "::" );
				reader.at++;
				name.add ( declare_qualified ( reader ) );

			}

		}

	}

	while ( true ) {

		if ( declare_at_name ( reader, "const" ) || declare_at_name ( reader, "volatile" ) ) {

			made.is_const = made.is_const || declare_at_name ( reader, "const" );
			reader.at++;

		} else if ( declare_at_mark ( reader, "*" ) ) {

			made.is_pointer = true;
			reader.at++;

		} else if ( declare_at_mark ( reader, "&" ) || declare_at_mark ( reader, "&&" ) ) {

			made.is_reference = true;
			reader.at++;

		} else {

			break;

		}

	}

	made.name = stock::text ( name.get ( ), name.size ( ) );
	reader.into->types.push ( stock::move ( made ) );
	reader.depth--;

	return reader.into->types.count ( ) - 1;

}

bool code::declare_template_close ( declare_reader& reader ) {

	if ( reader.pending_closes > 0 ) {

		reader.pending_closes--;

		if ( reader.pending_closes == 0 )
			reader.at++;

		return true;

	}

	if ( declare_at_mark ( reader, ">" ) ) {

		reader.at++;

		return true;

	}

	if ( declare_at_mark ( reader, ">>" ) ) {

		reader.pending_closes = 1;

		return true;

	}

	return declare_at_mark ( reader, ";" ) || declare_at_mark ( reader, "{" ) || declare_at_mark ( reader, "}" ) || declare_at_mark ( reader, ")" );

}

void code::declare_struct ( declare_reader& reader, stock::list < declared_attribute >& attributes, const stock::text& outer ) {

	declaration made;
	const token& start = reader.tokens [ reader.at ];

	made.kind = declared_kind::STRUCT;
	made.file = reader.file->name;
	made.line = start.line;
	made.column = start.column;
	made.attributes = stock::move ( attributes );
	reader.at++;
	declare_attributes ( reader, made.attributes );

	stock::text name = declare_qualified ( reader );
	stock::writer full;

	if ( !outer.empty ( ) )
		full.add ( outer ).add ( "::" );

	full.add ( name );
	made.name = stock::text ( full.get ( ), full.size ( ) );
	made.space = reader.spaces.empty ( ) ? stock::text ( ) : reader.spaces.back ( );

	if ( declare_at_name ( reader, "final" ) )
		reader.at++;

	if ( declare_at_mark ( reader, ":" ) ) {

		made.has_bases = true;

		while ( reader.at < reader.count && !declare_at_mark ( reader, "{" ) && !declare_at_mark ( reader, ";" ) ) {

			if ( declare_at_mark ( reader, "<" ) )
				declare_skip_angles ( reader );
			else
				reader.at++;

		}

	}

	if ( !declare_at_mark ( reader, "{" ) ) {

		declare_skip_statement ( reader );

		return;

	}

	reader.at++;

	int32_t index = reader.into->declarations.count ( );

	reader.into->declarations.push ( stock::move ( made ) );

	declaration holder = stock::move ( reader.into->declarations [ index ] );

	declare_scope ( reader, &holder, holder.name );
	reader.into->declarations [ index ] = stock::move ( holder );

	if ( declare_at_mark ( reader, "}" ) ) {

		reader.at++;

	} else {

		declare_problem ( reader, "a struct is never closed" );

		return;

	}

	while ( reader.at < reader.count && !declare_at_mark ( reader, ";" ) && !declare_at_mark ( reader, "}" ) )
		reader.at++;

	if ( declare_at_mark ( reader, ";" ) )
		reader.at++;

}

void code::declare_enum ( declare_reader& reader, stock::list < declared_attribute >& attributes, const stock::text& outer ) {

	declaration made;
	const token& start = reader.tokens [ reader.at ];

	made.kind = declared_kind::ENUM;
	made.file = reader.file->name;
	made.line = start.line;
	made.column = start.column;
	made.attributes = stock::move ( attributes );
	reader.at++;

	if ( declare_at_name ( reader, "class" ) || declare_at_name ( reader, "struct" ) )
		reader.at++;

	declare_attributes ( reader, made.attributes );

	stock::writer full;

	if ( !outer.empty ( ) )
		full.add ( outer ).add ( "::" );

	full.add ( declare_qualified ( reader ) );
	made.name = stock::text ( full.get ( ), full.size ( ) );
	made.space = reader.spaces.empty ( ) ? stock::text ( ) : reader.spaces.back ( );

	if ( declare_at_mark ( reader, ":" ) ) {

		reader.at++;

		int32_t base = declare_type ( reader );

		if ( base >= 0 )
			made.underlying = reader.into->types [ base ].name;

	}

	if ( !declare_at_mark ( reader, "{" ) ) {

		declare_skip_statement ( reader );

		return;

	}

	reader.at++;

	int64_t next = 0;

	while ( reader.at < reader.count && !declare_at_mark ( reader, "}" ) ) {

		int32_t before = reader.at;

		if ( declare_at_mark ( reader, "," ) ) {

			reader.at++;

			continue;

		}

		if ( !declare_is_name ( reader ) ) {

			declare_problem ( reader, "an enumerator needs a name" );
			reader.at++;

			continue;

		}

		declared_value value;

		value.name = declare_text ( reader, reader.at );
		reader.at++;
		declare_attributes ( reader, made.attributes );

		if ( declare_at_mark ( reader, "=" ) ) {

			reader.at++;

			int32_t from = reader.at;
			int32_t depth = 0;

			while ( reader.at < reader.count && !( depth == 0 && ( declare_at_mark ( reader, "," ) || declare_at_mark ( reader, "}" ) ) ) ) {

				depth += declare_at_mark ( reader, "(" ) ? 1 : declare_at_mark ( reader, ")" ) ? -1 : 0;
				reader.at++;

			}

			constant_names names;

			names.context = &made;
			names.value = declare_enum_value;

			constant_result result = constant_evaluate ( reader.letters, reader.tokens + from, reader.at - from, &names );

			if ( result.state == constant_state::CONSTANT )
				next = result.value.value;
			else
				declare_problem ( reader, "an enumerator's value is not a constant the reader can work out" );

		}

		value.value = next++;
		made.values.push ( stock::move ( value ) );

		if ( reader.at == before )
			reader.at++;

	}

	if ( declare_at_mark ( reader, "}" ) )
		reader.at++;
	else
		declare_problem ( reader, "an enum is never closed" );

	if ( declare_at_mark ( reader, ";" ) )
		reader.at++;

	reader.into->declarations.push ( stock::move ( made ) );

}

void code::declare_member_or_function ( declare_reader& reader, stock::list < declared_attribute >& attributes, declaration* holder, const stock::text& outer ) {

	bool is_static = false;
	bool is_virtual = false;
	bool is_fixed = false;
	bool is_elsewhere = false;
	const char* specifiers [ 12 ] = { "static", "constexpr", "inline", "virtual", "mutable", "explicit", "consteval", "constinit", "thread_local", "extern", "friend", "register" };

	for ( bool more = true; more; ) {

		more = false;

		for ( const char* word : specifiers ) {

			if ( declare_at_name ( reader, word ) ) {

				is_static = is_static || stock::equal ( word, "static" );
				is_virtual = is_virtual || stock::equal ( word, "virtual" );
				is_fixed = is_fixed || stock::equal ( word, "constexpr" );
				is_elsewhere = is_elsewhere || stock::equal ( word, "extern" );
				reader.at++;
				more = true;

				break;

			}

		}

	}

	if ( holder && is_virtual )
		holder->has_virtual = true;

	bool special = declare_at_mark ( reader, "~" ) || declare_at_name ( reader, "operator" ) || ( holder && declare_is_name ( reader ) && declare_at_mark ( reader, "(", 1 ) && holder->name.ends ( declare_text ( reader, reader.at ).get ( ) ) );

	if ( special ) {

		if ( holder )
			holder->has_functions = true;

		declare_skip_declaration ( reader );

		return;

	}

	const token& start = reader.at < reader.count ? reader.tokens [ reader.at ] : reader.tokens [ reader.count - 1 ];
	int32_t type = declare_type ( reader );

	if ( type < 0 ) {

		declare_skip_declaration ( reader );

		return;

	}

	if ( declare_at_name ( reader, "operator" ) || !declare_is_name ( reader ) ) {

		if ( holder && declare_at_mark ( reader, "(" ) )
			holder->has_functions = true;

		declare_skip_declaration ( reader );

		return;

	}

	stock::text name = declare_qualified ( reader );

	if ( declare_at_mark ( reader, "(" ) ) {

		if ( holder )
			holder->has_functions = true;

		if ( holder && !reader.into->every_function ) {

			declare_skip_declaration ( reader );

			return;

		}

		declaration made;

		made.kind = declared_kind::FUNCTION;
		made.name = name;

		if ( holder )
			made.space = holder->name;
		else if ( !reader.spaces.empty ( ) )
			made.space = reader.spaces.back ( );

		made.returns = type;
		made.file = reader.file->name;
		made.line = start.line;
		made.column = start.column;
		made.attributes = stock::move ( attributes );
		declare_parameters ( reader, made );
		declare_skip_declaration ( reader );

		if ( holder )
			reader.into->methods.push ( stock::move ( made ) );
		else if ( !made.attributes.empty ( ) || reader.into->every_function )
			reader.into->declarations.push ( stock::move ( made ) );

		return;

	}

	is_fixed = is_fixed || reader.into->types [ type ].is_const;

	if ( !holder ) {

		bool variable = declare_at_mark ( reader, "=" ) || declare_at_mark ( reader, ";" ) || declare_at_mark ( reader, "{" ) || declare_at_mark ( reader, "[" ) || declare_at_mark ( reader, "," );

		if ( variable && !is_fixed && !is_elsewhere && name.find ( "::" ) < 0 ) {

			declared_member loose;

			loose.name = name;
			loose.type = type;
			loose.is_static = is_static;
			loose.attributes = attributes;
			loose.line = start.line;
			loose.column = start.column;
			reader.into->loose.push ( stock::move ( loose ) );

		}

		declare_skip_declaration ( reader );

		return;

	}

	while ( true ) {

		declared_member member;

		member.name = name;
		member.type = type;
		member.is_static = is_static;
		member.is_fixed = is_fixed;
		member.attributes = attributes;
		member.line = start.line;
		member.column = start.column;

		while ( declare_at_mark ( reader, "[" ) && !declare_at_mark ( reader, "[", 1 ) ) {

			int32_t from = reader.at + 1;
			int32_t bound = declare_array_bound ( reader );

			member.count *= bound > 0 ? bound : 1;

			if ( reader.at > from )
				member.bounds.push ( declare_span ( reader, from, reader.at - 1 ) );

		}

		declare_attributes ( reader, member.attributes );

		if ( declare_at_mark ( reader, ":" ) ) {

			member.is_bit_field = true;
			reader.at++;

			while ( reader.at < reader.count && !declare_at_mark ( reader, "," ) && !declare_at_mark ( reader, ";" ) && !declare_at_mark ( reader, "=" ) && !declare_at_mark ( reader, "{" ) )
				reader.at++;

		}

		if ( declare_at_mark ( reader, "=" ) ) {

			reader.at++;

			int32_t from = reader.at;

			while ( reader.at < reader.count && !declare_at_mark ( reader, "," ) && !declare_at_mark ( reader, ";" ) && !declare_at_mark ( reader, "}" ) ) {

				if ( declare_at_mark ( reader, "(" ) || declare_at_mark ( reader, "[" ) || declare_at_mark ( reader, "{" ) )
					declare_skip_group ( reader );
				else
					reader.at++;

			}

			member.has_default = true;
			member.default_text = declare_span ( reader, from, reader.at );

		} else if ( declare_at_mark ( reader, "{" ) ) {

			int32_t from = reader.at;

			declare_skip_group ( reader );
			member.has_default = true;
			member.default_text = declare_span ( reader, from, reader.at );

		}

		holder->members.push ( stock::move ( member ) );

		if ( declare_at_mark ( reader, "," ) && declare_is_name ( reader, 1 ) ) {

			reader.at++;
			name = declare_text ( reader, reader.at );
			reader.at++;

			continue;

		}

		break;

	}

	declare_skip_statement ( reader );

}

void code::declare_parameters ( declare_reader& reader, declaration& into ) {

	int32_t open = reader.at;

	reader.at++;

	while ( reader.at < reader.count && !declare_at_mark ( reader, ")" ) ) {

		int32_t before = reader.at;

		if ( declare_at_mark ( reader, "," ) ) {

			reader.at++;

			continue;

		}

		stock::list < declared_attribute > ignored;

		declare_attributes ( reader, ignored );

		declared_parameter parameter;

		parameter.type = declare_type ( reader );

		if ( declare_is_name ( reader ) ) {

			parameter.name = declare_text ( reader, reader.at );
			reader.at++;

		}

		if ( declare_at_mark ( reader, "=" ) ) {

			parameter.has_default = true;
			reader.at++;

			int32_t sign = declare_at_mark ( reader, "-" ) ? 1 : 0;

			bool alone = declare_at_mark ( reader, ",", sign + 1 ) || declare_at_mark ( reader, ")", sign + 1 );

			if ( alone && !sign && reader.tokens [ reader.at ].kind == token_kind::STRING )
				parameter.has_words = string_value ( reader.letters + reader.tokens [ reader.at ].at, reader.tokens [ reader.at ].size, parameter.fallback );
			else if ( alone )
				parameter.fallback = stock::writer ( ).add ( sign ? "-" : "" ).add ( declare_text ( reader, reader.at + sign ) ).take ( );

		}

		while ( reader.at < reader.count && !declare_at_mark ( reader, "," ) && !declare_at_mark ( reader, ")" ) ) {

			if ( declare_at_mark ( reader, "(" ) || declare_at_mark ( reader, "[" ) || declare_at_mark ( reader, "{" ) )
				declare_skip_group ( reader );
			else
				reader.at++;

		}

		if ( parameter.type >= 0 && !( reader.into->types [ parameter.type ].name == "void" && parameter.name.empty ( ) ) )
			into.parameters.push ( stock::move ( parameter ) );

		if ( reader.at == before )
			reader.at++;

	}

	if ( declare_at_mark ( reader, ")" ) ) {

		reader.at++;

	} else {

		reader.at = open;
		declare_problem ( reader, "a parameter list is never closed" );
		reader.at = reader.count;

	}

}

int32_t code::declare_array_bound ( declare_reader& reader ) {

	int32_t open = reader.at;

	reader.at++;

	int32_t from = reader.at;
	int32_t depth = 0;

	while ( reader.at < reader.count && !( depth == 0 && declare_at_mark ( reader, "]" ) ) ) {

		depth += declare_at_mark ( reader, "[" ) || declare_at_mark ( reader, "(" ) ? 1 : declare_at_mark ( reader, "]" ) || declare_at_mark ( reader, ")" ) ? -1 : 0;
		reader.at++;

	}

	if ( reader.at >= reader.count ) {

		reader.at = open;
		declare_problem ( reader, "an array size is never closed" );
		reader.at = reader.count;

		return 0;

	}

	constant_result result = constant_evaluate ( reader.letters, reader.tokens + from, reader.at - from, nullptr );

	reader.at++;

	if ( result.state != constant_state::CONSTANT || result.value.value <= 0 || result.value.value > 1000000 ) {

		if ( reader.into->every_template )
			return 0;

		int32_t back = reader.at;

		reader.at = open;
		declare_problem ( reader, "an array size the reader cannot work out; write a whole number or a constant expression" );
		reader.at = back;

		return 0;

	}

	return static_cast < int32_t > ( result.value.value );

}

code::constant_state code::declare_enum_value ( void* context, const char* name, int32_t size, int32_t depth, constant& out ) {

	const declaration* made = static_cast < const declaration* > ( context );

	for ( const declared_value& value : made->values ) {

		if ( value.name.size ( ) == size && stock::bytes_equal ( value.name.get ( ), name, size ) ) {

			out.value = value.value;
			out.is_unsigned = false;

			return constant_state::CONSTANT;

		}

	}

	return constant_state::NOT_CONSTANT;

}

bool code::declare_has_attribute ( const stock::list < declared_attribute >& attributes, const char* name ) {

	return declare_find_attribute ( attributes, name ) != nullptr;

}

const code::declared_attribute* code::declare_find_attribute ( const stock::list < declared_attribute >& attributes, const char* name ) {

	for ( const declared_attribute& one : attributes )
		if ( one.name == name )
			return &one;

	return nullptr;

}

const code::declaration* code::declare_find ( const declared_unit& unit, const char* name ) {

	for ( const declaration& one : unit.declarations )
		if ( one.name == name )
			return &one;

	return nullptr;

}