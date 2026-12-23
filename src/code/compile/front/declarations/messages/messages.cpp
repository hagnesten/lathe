#include "code/compile/front/declarations/messages/messages.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/conditional/conditional.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "stock/memory/bytes/bytes.h"

bool code::messages_ask ( translation& t, int32_t start, const char* word, int64_t size, ir_symbol& out ) {

	constant_trial trial;
	stock::list < operand > arguments;
	operand callee;
	operand made;

	t.at = start;
	constants_open ( t, start, trial );

	operand given = expressions_conditional ( t );
	const type_entry held = types_at ( t.types, types_unqualified ( t.types, given.type ) );

	callee.kind = operand_kind::OVERLOADS;
	callee.type = types_builtin ( type_kind::VOID );
	callee.symbol = held.kind == type_kind::RECORD ? scopes_find_here ( t, t.records [ held.entity ].members, names_intern ( t.names, word ) ) : -1;

	if ( callee.symbol >= 0 ) {

		callee.object = given.value;
		callee.object_type = given.type;
		made = calls_invoke ( t, callee, arguments, start );

	}

	if ( callee.symbol >= 0 && !expressions_is_bad ( made ) && size > 0 ) {

		int32_t letters = types_qualified ( t.types, types_builtin ( type_kind::CHAR ), TYPES_CONST );
		int32_t from = convert_materialize ( t, convert_to ( t, made, types_pointer ( t.types, letters ), start, false ) );

		lower_copy ( t, trial.address, from, size );
		out.size = size;

	} else if ( callee.symbol >= 0 && !expressions_is_bad ( made ) ) {

		int32_t count = convert_materialize ( t, convert_to ( t, made, types_size_type ( t.types ), start, false ) );

		lower_store ( t, trial.address, count );
		out.size = 8;

	}

	bool closed = constants_close ( t, trial, -1, out );

	return closed && out.size > 0;

}

void code::messages_read ( translation& t, bool wanted, stock::text& out ) {

	int32_t start = t.at;
	int32_t errors = t.errors;
	bool discard = t.discard;
	int64_t size = 0;
	ir_symbol count;
	ir_symbol letters;

	t.discard = true;
	expressions_conditional ( t );
	t.discard = discard;

	int32_t end = t.at;

	if ( wanted && t.errors == errors ) {

		bool known = messages_ask ( t, start, "size", 0, count );

		if ( known )
			stock::bytes_copy ( &size, count.bytes.data ( ), 8 );

		if ( known && size > 0 )
			known = messages_ask ( t, start, "data", size, letters );

		if ( known )
			out = stock::text ( reinterpret_cast < const char* > ( letters.bytes.data ( ) ), static_cast < int32_t > ( size ) );
		else if ( t.errors == errors )
			read_problem ( t, start, "the message of static_assert needs a string, or an object whose size ( ) and data ( ) are known while compiling" );

	}

	t.at = end;

}