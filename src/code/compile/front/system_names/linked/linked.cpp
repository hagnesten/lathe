#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/system_names/shapes/shapes.h"
#include "stock/math/scalar/scalar.h"

void code::linked_function ( translation& t, int32_t function_index, structor_form form, stock::writer& out ) {

	name_tree tree;

	int32_t node = entity_function ( t, tree, function_index, form );

	name_write ( tree, node, true, out );

}

void code::linked_variable ( translation& t, int32_t variable_index, const char* prefix, stock::writer& out ) {

	const variable one = t.variables [ variable_index ];
	name_tree tree;

	if ( one.extern_c || ( one.scope == ENTITIES_GLOBAL_SCOPE && one.instance == 0 && one.tags < 0 && attached_module ( t, one.place ) < 0 && entity_variable_tags ( t, variable_index ).empty ( ) ) ) {

		out.add ( names_letters ( t.names, one.name ) );

		return;

	}

	int32_t node = entity_variable ( t, tree, variable_index );

	out.add ( prefix );
	name_write ( tree, node, true, out );

}

void code::linked_offset ( char letter, int64_t offset, int64_t from, stock::writer& out ) {

	const int64_t numbers [ 2 ] = { offset, from };

	out.letter ( letter );

	for ( int32_t i = 0; i < ( letter == 'v' ? 2 : 1 ); i++ ) {

		if ( numbers [ i ] < 0 )
			out.letter ( 'n' );

		out.number ( stock::abs ( numbers [ i ] ) ).letter ( '_' );

	}

}

void code::linked_thunk ( translation& t, int32_t function_index, const moved_call& move, stock::writer& out ) {

	bool returns = move.back != 0 || move.back_from != 0;

	out.add ( returns ? "_ZTc" : "_ZT" );
	linked_offset ( move.from != 0 ? 'v' : 'h', move.offset, move.from, out );

	if ( returns )
		linked_offset ( move.back_from != 0 ? 'v' : 'h', move.back, move.back_from, out );

	linked_function ( t, function_index, structors_form ( t, function_index ), out );

}

void code::linked_building ( translation& t, int32_t whole, int64_t start, int32_t part, stock::writer& out ) {

	name_tree tree;
	int32_t node = name_add ( tree, false );

	name_child ( tree, node, shape_type ( t, tree, whole ) );
	name_letters ( tree, node, stock::writer ( ).number ( start ).letter ( '_' ) );
	name_child ( tree, node, shape_type ( t, tree, part ) );
	out.add ( "_ZTC" );
	name_write ( tree, node, false, out );

}

void code::linked_type ( translation& t, int32_t type, const char* prefix, stock::writer& out ) {

	name_tree tree;

	int32_t node = shape_type ( t, tree, type );

	out.add ( prefix );
	name_write ( tree, node, true, out );

}

void code::linked_object ( translation& t, int32_t index, stock::writer& out ) {

	name_tree tree;

	int32_t node = name_add ( tree, false );

	shape_object ( t, tree, node, fixed_value ( t.fixed_values [ index ] ), false );
	out.add ( "_ZTAX" );
	name_write ( tree, node, true, out );
	out.letter ( 'E' );

}