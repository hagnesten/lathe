#include "models/wires/formulas/formulas.h"
#include "stock/strings/writer/writer.h"
#include "shade/expressions/expressions.h"
#include "shade/parser/parser.h"

bool models::formulas_say ( const stock::list < shade::error >& errors, stock::text& why ) {

	if ( errors.empty ( ) )
		return true;

	why = errors [ 0 ].message;

	return false;

}

bool models::formulas_name_fits ( const stock::text& name, stock::text& why ) {

	if ( !( name == "formula" ) && !( name == "file" ) && !( name == "function" ) )
		return true;

	why = stock::writer ( ).add ( "an input cannot be called " ).add ( name ).take ( );

	return false;

}

shade::node* models::formulas_parse ( const stock::text& formula, shade::store& memory, shade::problems& report ) {

	stock::list < shade::token > tokens;
	shade::parser from;

	shade::lex ( formula.get ( ), formula.size ( ), 0, report, tokens );
	from.tokens = tokens.data ( );
	from.count = tokens.count ( );
	from.letters = formula.get ( );
	from.memory = &memory;
	from.report = &report;

	shade::node* made = shade::parse_expression ( from );

	if ( !shade::parse_is ( from, shade::token_kind::END ) )
		shade::parse_problem ( from, "the end of the formula" );

	return made;

}

bool models::formulas_gather ( const shade::node* from, stock::list < stock::text >& names, stock::text& why ) {

	for ( const shade::node* one = from; one; one = one->next ) {

		if ( one->kind == shade::node_kind::ASSIGN || one->kind == shade::node_kind::STEP ) {

			why = stock::text ( "a formula gives a value and cannot set one" );

			return false;

		}

		if ( one->kind == shade::node_kind::NAME ) {

			stock::text name ( one->name.letters, one->name.size );

			if ( !formulas_name_fits ( name, why ) )
				return false;

			if ( names.find ( name ) < 0 )
				names.push ( name );

		}

		if ( !formulas_gather ( one->first, names, why ) || !formulas_gather ( one->second, names, why ) || !formulas_gather ( one->third, names, why ) || !formulas_gather ( one->fourth, names, why ) )
			return false;

	}

	return true;

}

bool models::formulas_names ( const stock::text& formula, stock::list < stock::text >& names, stock::text& why ) {

	shade::store memory;
	shade::problems report;
	stock::list < shade::source > files;
	stock::list < shade::error > errors;

	names.clear ( );
	report.into = &errors;
	report.files = &files;
	files.push ( shade::source { shade::slice_of ( "" ), formula.get ( ), formula.size ( ) } );

	if ( formula.size ( ) > FORMULAS_LETTERS_MOST ) {

		why = stock::writer ( ).add ( "a formula has at most " ).number ( FORMULAS_LETTERS_MOST ).add ( " letters" ).take ( );

		return false;

	}

	const shade::node* tree = formulas_parse ( formula, memory, report );

	if ( !formulas_say ( errors, why ) || !formulas_gather ( tree, names, why ) )
		return false;

	if ( names.count ( ) <= CHECKER_PARAMETERS_MOST )
		return true;

	why = stock::writer ( ).add ( "a formula has at most " ).number ( CHECKER_PARAMETERS_MOST ).add ( " names" ).take ( );

	return false;

}

bool models::formulas_width ( const stock::text& formula, const stock::list < stock::text >& names, const stock::list < int32_t >& widths, int32_t& width, stock::text& why ) {

	shade::store memory;
	shade::problems report;
	shade::checker state;
	shade::scope frame;
	stock::list < shade::source > files;
	stock::list < shade::error > errors;

	report.into = &errors;
	report.files = &files;
	files.push ( shade::source { shade::slice_of ( "" ), formula.get ( ), formula.size ( ) } );
	shade::checker_begin ( state, memory, report, nullptr );
	state.current = memory.make < shade::function > ( );
	shade::scope_open ( state, frame );

	for ( int32_t i = 0; i < names.count ( ); i++ )
		shade::scope_add ( state, shade::variable_new ( state, memory.keep ( names [ i ].get ( ), names [ i ].size ( ) ), shade::type_number ( state.types, shade::scalar::FLOAT, widths [ i ] ), shade::variable_kind::PARAMETER, shade::spot { } ) );

	shade::node* tree = formulas_parse ( formula, memory, report );
	const shade::type* made = shade::check_expression ( state, tree );

	shade::scope_close ( state );

	if ( !formulas_say ( errors, why ) )
		return false;

	if ( ( made->kind == shade::type_kind::SCALAR || made->kind == shade::type_kind::VECTOR ) && made->of != shade::scalar::BOOL ) {

		width = made->rows;

		return true;

	}

	why = stock::text ( made->of == shade::scalar::BOOL ? "a formula gives numbers; write a test as a > b ? 1.0 : 0.0" : "a formula gives one to four numbers" );

	return false;

}

int32_t models::formulas_written_width ( const shade::type_table& types, const shade::node* written ) {

	const shade::type* found = shade::type_plain_named ( types, written->name );
	bool fits = found && !written->first && ( found->kind == shade::type_kind::SCALAR || found->kind == shade::type_kind::VECTOR ) && found->of == shade::scalar::FLOAT;

	return fits ? found->rows : 0;

}

bool models::formulas_function ( const stock::text& source, const stock::text& wanted, formula_shape& out, stock::text& why ) {

	shade::store memory;
	shade::problems report;
	shade::type_table types;
	stock::list < shade::source > files;
	stock::list < shade::error > errors;
	const shade::node* found = nullptr;

	out = formula_shape ( );
	report.into = &errors;
	report.files = &files;
	files.push ( shade::source { shade::slice_of ( "" ), source.get ( ), source.size ( ) } );
	shade::types_begin ( types, memory );

	const shade::node* tree = shade::parse ( source.get ( ), source.size ( ), 0, memory, report );

	if ( !errors.empty ( ) ) {

		why = stock::writer ( ).add ( "line " ).number ( errors [ 0 ].line ).add ( ": " ).add ( errors [ 0 ].message ).take ( );

		return false;

	}

	for ( const shade::node* one = tree; one && !found; one = one->next )
		if ( one->kind == shade::node_kind::FUNCTION && one->operation == shade::token_kind::END && ( wanted.empty ( ) || shade::slice_is ( one->name, wanted.get ( ) ) ) )
			found = one;

	if ( !found ) {

		why = wanted.empty ( ) ? stock::text ( "it has no function" ) : stock::writer ( ).add ( "it has no function called " ).add ( wanted ).take ( );

		return false;

	}

	out.name.set ( found->name.letters, found->name.size );

	formula_port result;

	result.name = stock::text ( "result" );
	result.width = formulas_written_width ( types, found->first );
	result.given = false;

	if ( result.width > 0 )
		out.ports.push ( result );

	for ( const shade::node* one = found->second; one; one = one->next ) {

		formula_port made;

		made.name.set ( one->name.letters, one->name.size );
		made.width = one->second ? 0 : formulas_written_width ( types, one->first );
		made.given = one->operation != shade::token_kind::OUT;

		if ( !formulas_name_fits ( made.name, why ) )
			return false;

		if ( made.width == 0 || one->operation == shade::token_kind::INOUT ) {

			why = stock::writer ( ).add ( out.name ).add ( " takes " ).add ( made.name ).add ( ", and a node only gives and takes float to float4" ).take ( );

			return false;

		}

		out.ports.push ( made );

	}

	if ( result.width > 0 )
		return true;

	why = stock::writer ( ).add ( out.name ).add ( " does not give float to float4 back" ).take ( );

	return false;

}