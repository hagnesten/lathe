#include "shade/syntax/syntax.h"
#include "shade/types/types.h"

shade::node* shade::node_new ( store& memory, node_kind kind, spot where ) {

	node* made = memory.make < node > ( );

	made->kind = kind;
	made->where = where;

	return made;

}

int32_t shade::nodes_count ( const node* first ) {

	int32_t count = 0;

	for ( const node* each = first; each; each = each->next )
		count++;

	return count;

}

shade::node* shade::nodes_last ( node* first ) {

	if ( !first )
		return nullptr;

	while ( first->next )
		first = first->next;

	return first;

}

const char* shade::node_kind_name ( node_kind of ) {

	const char* names [ static_cast < int32_t > ( node_kind::COUNT ) ] = { "broken", "import", "struct", "uniform", "resource", "constant", "option", "function", "type", "field", "block", "declare", "expression", "if", "for", "while", "do", "break", "continue", "return", "discard", "empty", "number", "truth", "name", "unary", "binary", "assign", "choose", "call", "index", "member", "step", "list", "value", "variable", "swizzle", "convert", "construct", "intrinsic", "invoke" };

	return names [ static_cast < int32_t > ( of ) ];

}

void shade::syntax_write ( stock::writer& out, const node* from ) {

	if ( !from ) {

		out.add ( "-" );

		return;

	}

	out.letter ( '(' ).add ( node_kind_name ( from->kind ) );

	if ( from->kind == node_kind::NUMBER ) {

		if ( from->real )
			out.letter ( ' ' ).fixed ( static_cast < double > ( __builtin_bit_cast ( float, from->bits ) ), 3 );
		else
			out.letter ( ' ' ).natural ( from->bits ).add ( from->whole_unsigned ? "u" : "" );

	}

	if ( from->kind == node_kind::TRUTH )
		out.add ( from->bits ? " true" : " false" );

	if ( from->operation != token_kind::END )
		out.letter ( ' ' ).add ( token_kind_text ( from->operation ) );

	if ( from->kind == node_kind::STEP )
		out.add ( from->prefix ? " before" : " after" );

	if ( from->constant )
		out.add ( " const" );

	if ( from->name.size > 0 )
		out.letter ( ' ' ).add ( from->name.letters, from->name.size );

	if ( from->label.size > 0 )
		out.add ( " :" ).add ( from->label.letters, from->label.size );

	if ( from->of && from->kind != node_kind::TYPE ) {

		out.add ( " <" );
		type_write ( out, from->of );
		out.letter ( '>' );

	}

	const node* parts [ 4 ] = { from->first, from->second, from->third, from->fourth };
	int32_t last = 3;

	while ( last >= 0 && !parts [ last ] )
		last--;

	for ( int32_t i = 0; i <= last; i++ ) {

		out.letter ( ' ' );

		if ( parts [ i ] && parts [ i ]->next ) {

			out.letter ( '[' );
			syntax_write_all ( out, parts [ i ] );
			out.letter ( ']' );

		} else {

			syntax_write ( out, parts [ i ] );

		}

	}

	out.letter ( ')' );

}

void shade::syntax_write_all ( stock::writer& out, const node* first ) {

	for ( const node* each = first; each; each = each->next ) {

		if ( each != first )
			out.letter ( ' ' );

		syntax_write ( out, each );

	}

}