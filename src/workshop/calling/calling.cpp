#include "workshop/calling/calling.h"
#include "workshop/actions/actions.h"

workshop::action_line::action_line ( const char* name ) {

	words.add ( name );

}

workshop::action_line& workshop::action_line::text ( const char* name, const stock::text& value ) {

	words.letter ( ' ' ).add ( name ).letter ( '=' ).add ( actions_quoted ( value ) );

	return *this;

}

workshop::action_line& workshop::action_line::text ( const char* name, const char* value ) {

	return text ( name, stock::text ( value ) );

}

workshop::action_line& workshop::action_line::entity ( const char* name, uint64_t id ) {

	words.letter ( ' ' ).add ( name ).add ( "=@" ).natural ( id );

	return *this;

}

workshop::action_line& workshop::action_line::natural ( const char* name, uint64_t value ) {

	words.letter ( ' ' ).add ( name ).letter ( '=' ).natural ( value );

	return *this;

}

workshop::action_line& workshop::action_line::number ( const char* name, int64_t value ) {

	words.letter ( ' ' ).add ( name ).letter ( '=' ).number ( value );

	return *this;

}

workshop::action_line& workshop::action_line::real ( const char* name, double value ) {

	words.letter ( ' ' ).add ( name ).letter ( '=' ).real ( value );

	return *this;

}

workshop::action_line& workshop::action_line::real ( const char* name, float value ) {

	words.letter ( ' ' ).add ( name ).letter ( '=' ).real ( value );

	return *this;

}

workshop::action_line& workshop::action_line::truth ( const char* name, bool value ) {

	words.letter ( ' ' ).add ( name ).add ( value ? "=true" : "=false" );

	return *this;

}

stock::text workshop::action_line::take ( ) const {

	return words.take ( );

}