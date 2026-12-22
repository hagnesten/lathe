#include "code/compile/front/system_names/tree/tree.h"

int32_t code::name_add ( name_tree& tree, bool kept ) {

	tree.nodes.emplace ( ).kept = kept;

	return tree.nodes.count ( ) - 1;

}

void code::name_letters ( name_tree& tree, int32_t node, const char* letters ) {

	tree.nodes [ node ].parts.emplace ( ).letters = stock::text ( letters );

}

void code::name_letters ( name_tree& tree, int32_t node, const stock::writer& letters ) {

	tree.nodes [ node ].parts.emplace ( ).letters = stock::text ( letters.get ( ), letters.size ( ) );

}

void code::name_source ( name_tree& tree, int32_t node, const char* letters ) {

	name_letters ( tree, node, stock::writer ( ).number ( stock::length ( letters ) ).add ( letters ) );

}

void code::name_child ( name_tree& tree, int32_t node, int32_t child ) {

	tree.nodes [ node ].parts.emplace ( ).node = child;

}

void code::name_prefix ( name_tree& tree, int32_t node, int32_t prefix ) {

	name_part& made = tree.nodes [ node ].parts.emplace ( );

	made.node = prefix;
	made.prefix = true;
	tree.nodes [ node ].nested = !tree.nodes [ prefix ].standard;

}

void code::name_template ( name_tree& tree, int32_t node, int32_t named ) {

	name_prefix ( tree, node, named );
	tree.nodes [ node ].nested = tree.nodes [ named ].nested;

}

const stock::text& code::name_whole ( name_tree& tree, int32_t node ) {

	if ( !tree.nodes [ node ].whole.empty ( ) )
		return tree.nodes [ node ].whole;

	const stock::list < name_part > parts = tree.nodes [ node ].parts;
	stock::writer made;

	if ( tree.nodes [ node ].holder >= 0 )
		made.letter ( 'Z' ).add ( name_whole ( tree, tree.nodes [ node ].holder ) ).letter ( 'E' );

	made.add ( tree.nodes [ node ].object );

	for ( const name_part& one : parts )
		made.add ( one.node >= 0 ? name_whole ( tree, one.node ) : one.letters );

	made.add ( tree.nodes [ node ].tail );
	tree.nodes [ node ].whole = made.take ( );

	return tree.nodes [ node ].whole;

}

int32_t code::name_holder ( const name_tree& tree, int32_t node ) {

	int32_t walk = node;

	while ( tree.nodes [ walk ].holder < 0 && !tree.nodes [ walk ].parts.empty ( ) && tree.nodes [ walk ].parts [ 0 ].prefix )
		walk = tree.nodes [ walk ].parts [ 0 ].node;

	return tree.nodes [ walk ].holder < 0 ? -1 : walk;

}

bool code::name_shortened ( name_tree& tree, int32_t node, stock::writer& out ) {

	const char* known [ 6 ] = { "St9allocator", "St12basic_string", "St12basic_stringIcSt11char_traitsIcESt9allocatorIcEE", "St13basic_istreamIcSt11char_traitsIcEE", "St13basic_ostreamIcSt11char_traitsIcEE", "St14basic_iostreamIcSt11char_traitsIcEE" };
	const char* letters [ 6 ] = { "Sa", "Sb", "Ss", "Si", "So", "Sd" };
	const char* digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	const stock::text& whole = name_whole ( tree, node );

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( whole == known [ i ] ) {

			out.add ( letters [ i ] );

			return true;

		}

	}

	int32_t found = 0;

	while ( found < tree.seen.count ( ) && !( tree.seen [ found ] == whole ) )
		found++;

	if ( found == tree.seen.count ( ) )
		return false;

	char spelled [ 8 ];
	int32_t count = 0;

	for ( int32_t left = found; left > 0; left = ( left - 1 ) / 36 )
		spelled [ count++ ] = digits [ ( left - 1 ) % 36 ];

	out.letter ( 'S' );

	while ( count > 0 )
		out.letter ( spelled [ --count ] );

	out.letter ( '_' );

	return true;

}

void code::name_write ( name_tree& tree, int32_t node, bool alone, stock::writer& out ) {

	const name_node one = tree.nodes [ node ];
	int32_t local = alone ? name_holder ( tree, node ) : -1;

	if ( one.kept && name_shortened ( tree, node, out ) )
		return;

	if ( local >= 0 ) {

		out.letter ( 'Z' );
		name_write ( tree, tree.nodes [ local ].holder, true, out );
		out.letter ( 'E' );

	}

	if ( alone && one.nested )
		out.letter ( 'N' ).add ( one.object );

	for ( const name_part& part : one.parts ) {

		if ( part.node >= 0 )
			name_write ( tree, part.node, !part.prefix, out );
		else
			out.add ( part.letters );

	}

	if ( alone && one.nested )
		out.letter ( 'E' );

	if ( local >= 0 )
		out.add ( tree.nodes [ local ].tail );

	if ( one.kept )
		tree.seen.push ( name_whole ( tree, node ) );

}