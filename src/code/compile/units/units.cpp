#include "code/compile/units/units.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/back/generate/generate.h"
#include "code/compile/debug/codeview/codeview.h"
#include "code/compile/debug/dwarf/dwarf.h"
#include "code/compile/debug/frames/frames.h"
#include "code/compile/link/objects/objects.h"
#include "stock/memory/allocator/allocator.h"

bool code::units_finish ( translation& t, const char* source, const unit_settings& settings, coff_object& out, problems& report ) {

	generated_unit made;
	stock::writer why;

	if ( !generate_unit ( t.module, made, why ) ) {

		const ir_symbol& at = t.module.symbols [ made.failed ];

		report.add ( problem_level::ERROR, at.file >= 0 ? expand_file_path ( t.source, at.file ) : source, at.line, 0, stock::writer ( ).add ( "code generation failed: " ).add ( why.get ( ), why.size ( ) ) );

		return false;

	}

	stock::list < int32_t > placed;

	objects_from_unit ( t.module, made, source, out, placed );

	if ( t.module.system == os::system_kind::LINUX )
		frames_load ( made, placed, out );

	if ( t.module.debug ) {

		unit_facts facts;

		facts_gather ( t, made, facts );
		facts.folder = settings.folder;

		if ( t.module.system == os::system_kind::LINUX )
			dwarf_write ( facts, made, t.module, placed, out );
		else
			codeview_write ( facts, made, t.module, placed, out );

	}

	return true;

}

bool code::units_compile_file ( const stock::text& path, const unit_settings& settings, coff_object& out, stock::list < stock::text >& files, problems& report ) {

	translation* t = stock::create < translation > ( stock::memory_tag::CODE );
	bool fine = translate_file ( path, settings, *t, report );

	files.clear ( );

	for ( const expand_file& one : t->source.files )
		if ( !one.path.empty ( ) && one.path [ 0 ] != '<' )
			files.push ( one.path );

	fine = fine && units_finish ( *t, path.get ( ), settings, out, report );
	stock::destroy ( t );

	return fine;

}

bool code::units_compile_text ( const char* name, const char* letters, int32_t size, const unit_settings& settings, coff_object& out, problems& report ) {

	translation* t = stock::create < translation > ( stock::memory_tag::CODE );
	bool fine = translate_text ( name, letters, size, settings, *t, report );

	fine = fine && units_finish ( *t, name, settings, out, report );
	stock::destroy ( t );

	return fine;

}

void code::units_escape ( const stock::text& path, stock::writer& out ) {

	for ( int32_t i = 0; i < path.size ( ); i++ ) {

		char letter = path [ i ];

		if ( letter == ' ' || letter == '#' )
			out.letter ( '\\' );

		if ( letter == '$' )
			out.letter ( '$' );

		out.letter ( letter );

	}

}

void code::units_depends ( const stock::text& object, const stock::list < stock::text >& files, stock::writer& out ) {

	units_escape ( object, out );
	out.letter ( ':' );

	for ( const stock::text& one : files ) {

		out.add ( " \\\n  " );
		units_escape ( one, out );

	}

	out.letter ( '\n' );

}