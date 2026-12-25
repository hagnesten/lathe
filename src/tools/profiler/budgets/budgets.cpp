#include "tools/profiler/budgets/budgets.h"
#include "stock/strings/writer/writer.h"

int32_t tools::budgets_tag ( const stock::text& name ) {

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ )
		if ( name == stock::memory_tag_name ( static_cast < stock::memory_tag > ( t ) ) )
			return t;

	return -1;

}

int64_t tools::budgets_most ( const memory_budgets& of, int32_t tag ) {

	return tag >= 0 && tag < BUDGETS_TAGS ? of.megabytes [ tag ] * BUDGETS_MEGABYTE : 0;

}

bool tools::budgets_over ( const memory_budgets& of, int32_t tag, int64_t bytes ) {

	int64_t most = budgets_most ( of, tag );

	return most > 0 && bytes > most;

}

void tools::budgets_write ( const memory_budgets& of, stock::lines_writer& out ) {

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ ) {

		if ( of.megabytes [ t ] == 0 )
			continue;

		stock::lines_word ( out, BUDGETS_WORD );
		stock::lines_word ( out, stock::memory_tag_name ( static_cast < stock::memory_tag > ( t ) ) );
		stock::lines_integer ( out, of.megabytes [ t ] );
		stock::lines_end ( out );

	}

}

bool tools::budgets_read ( const stock::lines_document& document, int32_t line, memory_budgets& out, stock::text& why ) {

	const stock::lines_token* named = stock::lines_token_at ( document, line, 1 );
	const stock::lines_token* most = stock::lines_token_at ( document, line, 2 );
	int32_t tag = named ? budgets_tag ( stock::text ( stock::lines_letters ( document, named ), named->text_size ) ) : -1;

	if ( tag < 0 || !most || !most->whole || most->integer < 1 || most->integer > BUDGETS_LARGEST || stock::lines_tokens ( document, line ) != 3 ) {

		why = stock::writer ( ).add ( "expected memory with a kind of memory and the megabytes it may use, from 1 to " ).number ( BUDGETS_LARGEST ).take ( );

		return false;

	}

	out.megabytes [ tag ] = static_cast < int32_t > ( most->integer );

	return true;

}

bool tools::budgets_set ( memory_budgets& out, const stock::text& field, const stock::text& value, stock::text& why ) {

	int32_t before = stock::length ( BUDGETS_FIELD );
	int32_t tag = field.starts ( BUDGETS_FIELD ) ? budgets_tag ( field.part ( before, field.size ( ) - before ) ) : -1;
	int64_t most = 0;

	if ( tag < 0 ) {

		stock::writer kinds;

		kinds.add ( "the kinds of memory are" );

		for ( int32_t t = 0; t < BUDGETS_TAGS; t++ )
			kinds.add ( t == 0 ? " " : ", " ).add ( stock::memory_tag_name ( static_cast < stock::memory_tag > ( t ) ) );

		why = kinds.take ( );

		return false;

	}

	bool fine = !value.empty ( ) && value.size ( ) <= 7;

	for ( int32_t i = 0; fine && i < value.size ( ); i++ ) {

		char letter = value.get ( ) [ i ];

		fine = letter >= '0' && letter <= '9';
		most = most * 10 + ( letter - '0' );

	}

	if ( !fine || most > BUDGETS_LARGEST ) {

		why = stock::writer ( ).add ( "a budget is a whole number of megabytes up to " ).number ( BUDGETS_LARGEST ).add ( ", and 0 for none" ).take ( );

		return false;

	}

	out.megabytes [ tag ] = static_cast < int32_t > ( most );

	return true;

}

void tools::budgets_look ( const memory_budgets& of, budget_watch& watch, const int64_t* bytes, stock::list < stock::text >& said ) {

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ ) {

		int64_t most = budgets_most ( of, t );
		bool over = budgets_over ( of, t, bytes [ t ] );
		bool under = most == 0 || bytes [ t ] < most - most / 20;

		if ( over && !watch.over [ t ] ) {

			stock::writer line;

			line.add ( "The " ).add ( stock::memory_tag_name ( static_cast < stock::memory_tag > ( t ) ) ).add ( " memory is at " ).bytes ( bytes [ t ] ).add ( ", over its budget of " ).bytes ( most );
			said.push ( line.take ( ) );
			watch.over [ t ] = true;

		} else if ( under ) {

			watch.over [ t ] = false;

		}

	}

}