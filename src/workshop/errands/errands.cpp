#include "workshop/errands/errands.h"
#include "workshop/scripting/scripting.h"
#include "workshop/aiming/aiming.h"
#include "play/telling/telling.h"
#include "world/lines/lines.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"

workshop::errand_visit::~errand_visit ( ) {

	for ( stock::text* one : answers )
		stock::destroy ( one );

}

void workshop::errands_answer ( errand_visit& visit, const stock::text& words ) {

	stock::text* kept = stock::create < stock::text > ( stock::memory_tag::EDITOR );

	*kept = words;
	visit.answers.push ( kept );

}

bool workshop::errands_follow ( action_registry& registry, stock::text& trouble ) {

	trouble = stock::text ( );

	if ( registry.followed == code::errands_changes ( ) )
		return false;

	registry.followed = code::errands_changes ( );

	for ( int32_t i = registry.actions.count ( ) - 1; i >= 0; i-- )
		if ( registry.actions [ i ].taught )
			registry.actions.remove ( i );

	for ( int32_t i = 0; i < code::errands_count ( ); i++ ) {

		const code::errand* one = code::errands_at ( i );
		action_definition made;

		if ( !( one->run || one->aims ) || code::errands_find ( one->name ) != one )
			continue;

		errands_define ( *one, made );

		stock::text why = actions_fault ( registry, made );

		if ( !why.empty ( ) ) {

			if ( trouble.empty ( ) )
				trouble = stock::writer ( ).add ( "the game's action " ).add ( one->name ).add ( " was left out: " ).add ( why ).take ( );

			continue;

		}

		registry.actions.push ( made );

	}

	return true;

}

void workshop::errands_define ( const code::errand& from, action_definition& out ) {

	out.name = from.name;
	out.title = from.title;
	out.description = from.tip.empty ( ) ? stock::text ( "An action from this game's code." ) : from.tip;
	out.menu = stock::writer ( ).add ( from.menu.empty ( ) ? stock::text ( "Game" ) : from.menu ).letter ( '/' ).add ( from.title ).take ( );
	out.shortcut = from.keys;
	out.standard = from.keys;
	out.keywords = stock::text ( "game code" );
	out.needs = ACTION_NEEDS_DOCUMENT;
	out.taught = true;
	out.run = errands_run;

	if ( from.aims ) {

		out.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW | ACTION_NEEDS_STOPPED;
		out.journaled = false;
		out.run = aiming_hold;

	}

	for ( const code::errand_ask& ask : from.asks ) {

		action_argument argument;

		argument.name = ask.name;
		argument.fallback = ask.fallback;
		argument.required = ask.required;

		switch ( ask.kind ) {

			case lathe::errand_kind::NUMBER:

				argument.kind = argument_kind::NUMBER;

				break;

			case lathe::errand_kind::WHOLE:

				argument.kind = argument_kind::WHOLE;
				argument.least = -2147483648.0;
				argument.most = 2147483647.0;

				break;

			case lathe::errand_kind::TRUTH:

				argument.kind = argument_kind::TRUTH;

				break;

			case lathe::errand_kind::TEXT:

				argument.kind = argument_kind::TEXT;

				break;

		}

		out.arguments.push ( argument );

	}

}

bool workshop::errands_run ( action_context& at, const action_values& given, action_result& out ) {

	const code::errand* found = code::errands_find ( at.running );

	if ( !found || !at.registry ) {

		out.message = stock::text ( "the game's code no longer has this action; build it again" );

		return false;

	}

	if ( at.scripts >= SCRIPTING_DEEPEST ) {

		out.message = stock::text ( "actions are running each other too deep; does one run itself?" );

		return false;

	}

	code::errand one = *found;
	stock::list < lathe::errand_value > values;

	for ( const code::errand_ask& ask : one.asks ) {

		lathe::errand_value& value = values.emplace ( );
		const char* words = given.get ( ask.name.get ( ) );
		stock::text read ( words ? words : "" );

		if ( ask.kind == lathe::errand_kind::TEXT )
			value.text = words ? words : "";
		else if ( ask.kind == lathe::errand_kind::TRUTH )
			value.number = read == "true" ? 1.0 : 0.0;
		else
			stock::scan_real ( read.get ( ), read.size ( ), value.number );

	}

	lathe::desk_calls calls;

	errands_calls ( calls );

	errand_visit visit;
	lathe::desk desk;
	scene_opener opener = at.opener;
	code_builder build = at.build;

	visit.at = &at;
	visit.selection = at.selection;
	desk.calls = &calls;
	desk.self = &visit;
	at.opener = nullptr;
	at.build = nullptr;
	at.scripts++;

	one.run ( desk, values.data ( ) );

	at.scripts--;
	at.opener = opener;
	at.build = build;

	if ( visit.refused )
		out.message = visit.refusal;
	else if ( visit.said.size ( ) > 0 )
		out.message = visit.said.take ( );
	else
		out.message = stock::writer ( ).add ( one.title ).add ( " ran" ).take ( );

	out.value = visit.refused || visit.answers.empty ( ) ? stock::text ( ) : *visit.answers.back ( );

	return !visit.refused;

}

stock::text workshop::errands_value ( const world::world& in, const lathe::report_value& one ) {

	stock::writer out;

	if ( one.kind == lathe::report_kind::ENTITY )
		return out.letter ( '@' ).natural ( world::scene_key ( in, { one.which.index, one.which.generation } ) ).take ( );

	if ( one.kind == lathe::report_kind::PLACE ) {

		for ( int32_t i = 0; i < one.count; i++ )
			out.add ( i > 0 ? " " : "" ).real ( one.place [ i ] );

		return out.take ( );

	}

	play::telling_write_value ( in, one, out );

	return out.take ( );

}

stock::text workshop::errands_command ( const world::world& in, const char* command, const lathe::report_value* given, int32_t count ) {

	stock::writer out;
	int32_t next = 0;

	for ( int32_t i = 0; command [ i ]; i++ ) {

		if ( command [ i ] != '{' || command [ i + 1 ] != '}' || next >= count ) {

			out.letter ( command [ i ] );

			continue;

		}

		stock::text value = errands_value ( in, given [ next++ ] );
		bool whole = i > 0 && command [ i - 1 ] == '=' && ( !command [ i + 2 ] || command [ i + 2 ] == ' ' );

		out.add ( whole ? actions_quoted ( value ) : value );
		i++;

	}

	return out.take ( );

}

void workshop::errands_calls ( lathe::desk_calls& out ) {

	out.run = errands_desk_run;
	out.answer = errands_desk_answer;
	out.selected_count = errands_desk_count;
	out.selected = errands_desk_selected;
	out.say = errands_desk_say;
	out.refuse = errands_desk_refuse;
	out.owner = errands_desk_owner;

}

uint64_t workshop::errands_desk_owner ( void* self ) {

	return static_cast < errand_visit* > ( self )->owner;

}

bool workshop::errands_desk_run ( void* self, const char* command, const lathe::report_value* given, int32_t count ) {

	errand_visit& visit = *static_cast < errand_visit* > ( self );

	if ( visit.refused ) {

		errands_answer ( visit, visit.refusal );

		return false;

	}

	stock::text line = errands_command ( *visit.at->doc->in, command ? command : "", given, count );
	action_result done = actions_command ( *visit.at->registry, *visit.at, line.get ( ) );

	errands_answer ( visit, done.fine && !done.value.empty ( ) ? done.value : done.message );

	return done.fine;

}

const char* workshop::errands_desk_answer ( void* self ) {

	const errand_visit& visit = *static_cast < errand_visit* > ( self );

	return visit.answers.empty ( ) ? "" : visit.answers.back ( )->get ( );

}

int32_t workshop::errands_desk_count ( void* self ) {

	return static_cast < errand_visit* > ( self )->selection.count ( );

}

uint64_t workshop::errands_desk_selected ( void* self, int32_t index ) {

	const stock::list < uint64_t >& selection = static_cast < errand_visit* > ( self )->selection;

	return index >= 0 && index < selection.count ( ) ? selection [ index ] : 0;

}

void workshop::errands_desk_say ( void* self, const char* words, const lathe::report_value* given, int32_t count ) {

	errand_visit& visit = *static_cast < errand_visit* > ( self );

	if ( visit.said.size ( ) > 0 )
		visit.said.add ( ", " );

	play::telling_write ( *visit.at->doc->in, words ? words : "", given, count, visit.said );

}

void workshop::errands_desk_refuse ( void* self, const char* words, const lathe::report_value* given, int32_t count ) {

	errand_visit& visit = *static_cast < errand_visit* > ( self );

	if ( visit.refused )
		return;

	stock::writer said;

	play::telling_write ( *visit.at->doc->in, words && words [ 0 ] ? words : "the game's code refused", given, count, said );
	visit.refused = true;
	visit.refusal = said.take ( );

}