#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/system_names/shapes/shapes.h"

void code::linked_function ( translation& t, int32_t function_index, structor_form form, stock::writer& out ) {

	name_tree tree;

	int32_t node = entity_function ( t, tree, function_index, form );

	name_write ( tree, node, true, out );

}

void code::linked_variable ( translation& t, int32_t variable_index, const char* prefix, stock::writer& out ) {

	const variable& one = t.variables [ variable_index ];
	name_tree tree;

	if ( one.extern_c || ( one.scope == ENTITIES_GLOBAL_SCOPE && one.instance == 0 ) ) {

		out.add ( names_letters ( t.names, one.name ) );

		return;

	}

	int32_t node = entity_variable ( t, tree, variable_index );

	out.add ( prefix );
	name_write ( tree, node, true, out );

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