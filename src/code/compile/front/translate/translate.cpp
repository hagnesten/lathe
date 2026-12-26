#include "code/compile/front/translate/translate.h"
#include "code/compile/front/arm_system/arm_system.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/starting/starting.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/system_layout/thunks/thunks.h"
#include "code/compile/front/threading/threading.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/exceptions/thrown/thrown.h"

void code::translate_settings ( translation& t, const unit_settings& settings, problems& report, expand_settings& out ) {

	t.report = &report;
	t.starts_globals = settings.starts_globals;
	t.exceptions = settings.exceptions;
	t.unit_c_year = predefined_c_year ( settings.language );
	t.module.system = settings.system;
	t.module.processor = settings.processor;
	t.module.debug = settings.debug;
	t.module.in_memory = settings.debug && !settings.optimize;
	t.module.optimize = settings.optimize;
	t.module.hosted = settings.hosted;

	out.folders = settings.folders;
	out.defines = settings.defines;
	out.undefines = settings.undefines;
	out.includes = settings.includes;
	out.modules = settings.modules;
	out.language = settings.language;
	out.system = settings.system;
	out.processor = settings.processor;
	out.hosted = settings.hosted;
	out.strict = settings.strict;
	out.predefined = true;

	if ( settings.system == os::system_kind::WINDOWS )
		out.openings.push ( settings.processor == os::processor_kind::ARM64 ? support_arm_frames : support_frames );

	if ( settings.system == os::system_kind::WINDOWS && settings.processor == os::processor_kind::ARM64 )
		out.openings.push ( arm_system_text );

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

void code::translate_name ( translation& t, piece& one, stock::list < int32_t >& plain ) {

	int32_t c_year = t.source.files [ one.file ].path == EXPAND_OPENING ? 0 : t.unit_c_year;
	int32_t written = one.name;
	const char* mark = c_year == 0 ? names_operator ( written ) : nullptr;

	if ( mark ) {

		one.kind = token_kind::MARK;
		one.letters = mark;
		one.size = stock::length ( mark );
		one.mark = mark_of ( mark );
		one.name = -1;

		return;

	}

	one.name = names_meaning ( written, c_year );

	if ( c_year == 0 || one.name != written || one.name < 0 || one.name >= KEYWORD_COUNT || names_reserved_in_c ( one.name, c_year, t.module.system ) )
		return;

	if ( plain [ one.name ] < 0 )
		plain [ one.name ] = names_plain ( t.names, one.name );

	one.name = plain [ one.name ];

}

void code::translate_language ( translation& t, int32_t token ) {

	t.c_year = token < t.opening_tokens ? 0 : t.unit_c_year;

}

bool code::translate_run ( translation& t ) {

	int32_t before = t.report->errors;
	bool linux = t.module.system == os::system_kind::LINUX;

	if ( t.source.out.empty ( ) )
		return false;

	stock::list < int32_t > plain;

	plain.fill ( KEYWORD_COUNT, -1 );

	for ( piece& one : t.source.out )
		if ( one.kind == token_kind::NAME )
			translate_name ( t, one, plain );

	complex_opening ( t );

	while ( t.unit_c_year > 0 && t.opening_tokens < t.source.out.count ( ) && t.source.files [ t.source.out [ t.opening_tokens ].file ].path == EXPAND_OPENING )
		t.opening_tokens++;

	t.tokens = t.source.out.data ( );
	t.token_count = t.source.out.count ( );
	t.at = 0;
	t.module.symbols.reserve ( 256 );
	types_start ( t.types, linux ? 8 : 4, linux ? 4 : 2, linux && t.module.processor == os::processor_kind::ARM64 );
	t.types.long_real_size = linux ? 16 : 8;
	scopes_start ( t );
	t.current = ENTITIES_GLOBAL_SCOPE;
	starting_begin ( t );
	declarations_unit ( t );
	images_finish ( t );
	translate_drain ( t );
	member_pointers_settle ( t );
	t.module.directives = t.source.directives.take ( );

	return t.report->errors == before && !t.stopped;

}

void code::translate_function ( translation& t, int32_t index ) {

	bool linux = t.module.system == os::system_kind::LINUX;

	translate_language ( t, t.functions [ index ].place );

	switch ( t.functions [ index ].made ) {

		case function_made::DELETING: linux ? structors_emit ( t, index ) : dynamic_emit_deleting ( t, index ); break;
		case function_made::BUILD_WHOLE:
		case function_made::BUILD_PART:
		case function_made::DESTROY_WHOLE: structors_emit ( t, index ); break;
		case function_made::STATIC_DESTROY: statics_emit_destroyer ( t, index ); break;
		case function_made::THROWN_COPY:
		case function_made::THROWN_DESTROY: thrown_emit ( t, index ); break;
		case function_made::GLOBAL_START: statics_emit_starter ( t, index ); break;
		case function_made::MODULE_START: starting_emit ( t, index ); break;
		case function_made::THREAD_START: threading_emit ( t, index ); break;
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