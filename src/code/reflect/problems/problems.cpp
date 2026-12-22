#include "code/reflect/problems/problems.h"

void code::problems::add ( problem_level level, const char* file, int32_t line, int32_t column, const char* message ) {

	if ( level == problem_level::ERROR )
		errors++;
	else if ( level == problem_level::WARNING )
		warnings++;
	else
		notes++;

	if ( items.count ( ) >= REFLECT_PROBLEMS_MOST ) {

		dropped++;

		return;

	}

	problem& made = items.emplace ( );

	made.level = level;
	made.file = stock::text ( file ? file : "" );
	made.line = line;
	made.column = column;
	made.message = stock::text ( message ? message : "" );

}

void code::problems::add ( problem_level level, const char* file, int32_t line, int32_t column, const stock::writer& message ) {

	add ( level, file, line, column, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

}

void code::problems::join ( const problems& from ) {

	for ( const problem& one : from.items )
		add ( one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

	dropped += from.dropped;

}

int32_t code::problems::count ( ) const {

	return items.count ( );

}

bool code::problems::has ( const char* part ) const {

	for ( const problem& each : items )
		if ( each.message.find ( part ) >= 0 )
			return true;

	return false;

}

void code::problems::clear ( ) {

	items.clear ( );
	errors = 0;
	warnings = 0;
	notes = 0;
	dropped = 0;

}

const char* code::problem_level_name ( problem_level level ) {

	if ( level == problem_level::ERROR )
		return "error";

	if ( level == problem_level::WARNING )
		return "warning";

	return "note";

}

void code::problems_write ( const problems& from, stock::writer& out ) {

	for ( const problem& each : from.items ) {

		out.add ( each.file ).letter ( ':' ).number ( each.line ).letter ( ':' ).number ( each.column ).add ( ": " );
		out.add ( problem_level_name ( each.level ) ).add ( ": " ).add ( each.message ).letter ( '\n' );

	}

	if ( from.dropped > 0 )
		out.number ( from.dropped ).add ( " more problems left out\n" );

}