#include "code/compile/front/translate/translate.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/system_layout/thunks/thunks.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/exceptions/thrown/thrown.h"

void code::translate_settings ( translation& t, const unit_settings& settings, problems& report, expand_settings& out ) {

	t.report = &report;
	t.starts_globals = settings.starts_globals;
	t.exceptions = settings.exceptions;
	t.module.system = settings.system;
	t.module.debug = settings.debug;
	t.module.in_memory = settings.debug && !settings.optimize;
	t.module.optimize = settings.optimize;

	out.folders = settings.folders;
	out.defines = settings.defines;
	out.language = settings.language;
	out.system = settings.system;
	out.hosted = settings.hosted;
	out.predefined = true;

	if ( settings.system == os::system_kind::WINDOWS )
		out.openings.push ( support_frames );

	if ( settings.exceptions ) {
		out.defines.push ( stock::text ( "__cpp_exceptions=199711L" ) );
		out.defines.push ( stock::text ( "__EXCEPTIONS=1" ) );

		if ( settings.system == os::system_kind::WINDOWS ) {

			out.openings.push ( support_text );
			out.defines.push ( stock::text ( "_CPPUNWIND=1" ) );

		}

	}

	out.digests = settings.debug && settings.system == os::system_kind::WINDOWS;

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
	bool linux = t.module.system == os::system_kind::LINUX;

	if ( t.source.out.empty ( ) )
		return false;

	for ( piece& one : t.source.out )
		if ( one.kind == token_kind::NAME )
			one.name = names_meaning ( one.name );

	t.tokens = t.source.out.data ( );
	t.token_count = t.source.out.count ( );
	t.at = 0;
	t.module.symbols.reserve ( 256 );
	types_start ( t.types, linux ? 8 : 4, linux ? 4 : 2 );
	scopes_start ( t );
	t.current = ENTITIES_GLOBAL_SCOPE;
	declarations_unit ( t );
	images_finish ( t );
	translate_drain ( t );
	member_pointers_settle ( t );
	t.module.directives = t.source.directives.take ( );

	return t.report->errors == before && !t.stopped;

}

void code::translate_function ( translation& t, int32_t index ) {

	bool linux = t.module.system == os::system_kind::LINUX;

	switch ( t.functions [ index ].made ) {

		case function_made::DELETING: linux ? structors_emit ( t, index ) : dynamic_emit_deleting ( t, index ); break;
		case function_made::BUILD_WHOLE:
		case function_made::BUILD_PART:
		case function_made::DESTROY_WHOLE: structors_emit ( t, index ); break;
		case function_made::STATIC_DESTROY: statics_emit_destroyer ( t, index ); break;
		case function_made::THROWN_COPY:
		case function_made::THROWN_DESTROY: thrown_emit ( t, index ); break;
		case function_made::GLOBAL_START: statics_emit_starter ( t, index ); break;
		case function_made::CLOSURE_ENTRY: closures_emit_entry ( t, index ); break;
		case function_made::THUNK: linux ? thunks_emit ( t, index ) : dynamic_forward ( t, index ); break;
		case function_made::VIRTUAL_ENTRY: member_pointers_emit_entry ( t, index ); break;
		default:

			if ( linux ) {

				images_keep ( t, index );
				structors_beside ( t, index );
				thunks_beside ( t, index );

			}

			return statements_function ( t, index );

	}

	t.functions [ index ].finished = true;

}

void code::translate_drain ( translation& t ) {

	for ( int32_t i = 0; i < t.queue.count ( ) && !t.stopped; i++ )
		if ( !t.functions [ t.queue [ i ] ].emitted && calls_has_body ( t, t.queue [ i ] ) )
			translate_function ( t, t.queue [ i ] );

}