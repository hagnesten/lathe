#include "code/compile/front/translate/translate.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/statics/statics.h"

void code::translate_settings ( translation& t, const unit_settings& settings, problems& report, expand_settings& out ) {

	t.report = &report;
	t.starts_globals = settings.starts_globals;

	out.folders = settings.folders;
	out.defines = settings.defines;
	out.predefined = true;

}

bool code::translate_file ( const stock::text& path, const unit_settings& settings, translation& t, problems& report ) {

	expand_settings expanding;

	translate_settings ( t, settings, report, expanding );

	if ( !expand_path ( path, expanding, t.names, t.source, report ) )
		return false;

	return translate_run ( t );

}

bool code::translate_text ( const char* name, const char* letters, int32_t size, const unit_settings& settings, translation& t, problems& report ) {

	expand_settings expanding;

	translate_settings ( t, settings, report, expanding );

	if ( !expand_text ( name, letters, size, expanding, t.names, t.source, report ) )
		return false;

	return translate_run ( t );

}

bool code::translate_run ( translation& t ) {

	int32_t before = t.report->errors;

	if ( t.source.out.empty ( ) )
		return false;

	for ( piece& one : t.source.out )
		if ( one.kind == token_kind::NAME )
			one.name = names_meaning ( one.name );

	t.tokens = t.source.out.data ( );
	t.token_count = t.source.out.count ( );
	t.at = 0;
	t.module.symbols.reserve ( 256 );
	types_start ( t.types );
	scopes_start ( t );
	t.current = ENTITIES_GLOBAL_SCOPE;
	declarations_unit ( t );
	translate_drain ( t );
	t.module.directives = t.source.directives.take ( );

	return t.report->errors == before && !t.stopped;

}

void code::translate_drain ( translation& t ) {

	for ( int32_t i = 0; i < t.queue.count ( ) && !t.stopped; i++ ) {

		int32_t index = t.queue [ i ];

		if ( t.functions [ index ].emitted || ( t.functions [ index ].body_first < 0 && t.functions [ index ].made == function_made::WRITTEN ) )
			continue;

		if ( t.functions [ index ].made == function_made::DELETING )
			dynamic_emit_deleting ( t, index );
		else if ( t.functions [ index ].made == function_made::STATIC_DESTROY )
			statics_emit_destroyer ( t, index );
		else if ( t.functions [ index ].made == function_made::GLOBAL_START )
			statics_emit_starter ( t, index );
		else if ( t.functions [ index ].made == function_made::CLOSURE_ENTRY )
			closures_emit_entry ( t, index );
		else if ( t.functions [ index ].made == function_made::THUNK )
			dynamic_forward ( t, index );
		else if ( t.functions [ index ].made == function_made::VIRTUAL_ENTRY )
			member_pointers_emit_entry ( t, index );
		else
			statements_function ( t, index );

	}

}