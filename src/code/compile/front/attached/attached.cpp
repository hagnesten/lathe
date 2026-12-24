#include "code/compile/front/attached/attached.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/imports/imports.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"

bool code::attached_hidden ( const translation& t, int32_t symbol ) {

	if ( t.source.modules.count ( ) < 2 )
		return false;

	const code::symbol& one = t.symbols [ symbol ];

	if ( one.declared < 0 || one.kind == symbol_kind::NAMESPACE || one.scope < 0 || t.scopes [ one.scope ].kind != scope_kind::NAMESPACE )
		return false;

	int32_t asking = imports_module_of ( t.source, t.at );

	if ( imports_sees ( t.source, asking, one.declared, one.exported ) || ( one.again >= 0 && imports_sees ( t.source, asking, one.again, one.exported ) ) )
		return false;

	return asking == 0 || t.instantiating < 0 || !imports_sees ( t.source, 0, one.declared, one.exported );

}

int32_t code::attached_next ( const translation& t, int32_t symbol ) {

	int32_t next = t.symbols [ symbol ].next;

	while ( next >= 0 && attached_hidden ( t, next ) )
		next = t.symbols [ next ].next;

	return next;

}

bool code::attached_joins ( const translation& t, int32_t symbol ) {

	if ( t.source.modules.count ( ) < 2 || t.symbols [ symbol ].declared < 0 )
		return true;

	int32_t home = attached_module ( t, t.symbols [ symbol ].declared );
	int32_t asking = attached_module ( t, t.at );

	if ( home < 0 || asking < 0 )
		return home == asking;

	return imports_primary ( t.source.modules [ home ].name ) == imports_primary ( t.source.modules [ asking ].name );

}

int32_t code::attached_module ( const translation& t, int32_t place ) {

	int32_t home = imports_attached ( t.source, place );

	if ( home < 0 )
		return -1;

	int32_t low = 0;
	int32_t high = t.loose.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( t.loose [ middle ].end <= place )
			low = middle + 1;
		else
			high = middle;

	}

	return low < t.loose.count ( ) && t.loose [ low ].first <= place ? -1 : home;

}

int32_t code::attached_function ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.record >= 0 )
		return attached_module ( t, t.records [ one.record ].place );

	if ( one.scope == ENTITIES_GLOBAL_SCOPE && one.name >= 0 ) {

		const char* letters = names_letters ( t.names, one.name );

		if ( stock::starts ( letters, "operator new" ) || stock::starts ( letters, "operator delete" ) )
			return -1;

	}

	return attached_module ( t, one.template_index >= 0 ? t.templates [ one.template_index ].place : one.place );

}

bool code::attached_member ( const translation& t, int32_t record_index ) {

	const record& holder = t.records [ record_index ];

	return !holder.is_lambda && attached_module ( t, holder.place ) >= 0 && scopes_function_of ( t, holder.scope ) < 0 && !scopes_templated ( t, record_index );

}

bool code::attached_elsewhere ( const translation& t, int32_t place ) {

	return t.source.modules.count ( ) > 1 && imports_module_of ( t.source, place ) > 0;

}

void code::attached_skip ( translation& t ) {

	while ( !read_end ( t ) && !read_mark ( t, ";" ) && !read_mark ( t, "," ) ) {

		if ( read_mark ( t, "(" ) || read_mark ( t, "{" ) || read_mark ( t, "[" ) )
			t.at = read_close_of ( t, t.at );

		t.at++;

	}

}

void code::attached_loosen ( translation& t, int32_t first, int32_t end ) {

	if ( imports_attached ( t.source, first ) >= 0 && ( t.loose.empty ( ) || t.loose.back ( ).end <= first ) )
		t.loose.push ( { first, end } );

}

void code::attached_export ( translation& t ) {

	int32_t home = imports_attached ( t.source, t.at );

	if ( home < 0 || !t.source.modules [ home ].interface )
		read_problem ( t, t.at, "export belongs in a module interface, after its export module line" );
	else if ( t.exporting > 0 )
		read_problem ( t, t.at, "this is exported already" );

	t.at++;
	t.exporting++;

	if ( read_take_mark ( t, "{" ) ) {

		while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

			int32_t before = t.at;

			declarations_one ( t, false );

			if ( t.at == before )
				t.at++;

		}

		read_expect ( t, "}" );

	} else {

		declarations_one ( t, false );

	}

	t.exporting--;

}

void code::attached_again ( translation& t, int32_t symbol ) {

	code::symbol& one = t.symbols [ symbol ];

	if ( t.source.modules.count ( ) > 1 && attached_hidden ( t, symbol ) )
		one.again = t.at;

	one.exported = one.exported || t.exporting > 0;

}

void code::attached_ending ( const translation& t, int32_t home, stock::writer& out ) {

	if ( home >= 0 )
		out.add ( "::<!" ).add ( imports_primary ( t.source.modules [ home ].name ) ).letter ( '>' );

}