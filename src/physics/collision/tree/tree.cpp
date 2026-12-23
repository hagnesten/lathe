#include "physics/collision/tree/tree.h"
#include "stock/math/scalar/scalar.h"

void physics::tree_clear ( tree& of ) {

	of.nodes.clear ( );
	of.root = TREE_ABSENT;
	of.free = TREE_ABSENT;
	of.leaves = 0;

}

int32_t physics::tree_allocate ( tree& of ) {

	int32_t made = of.free;

	if ( made == TREE_ABSENT ) {

		of.nodes.push ( tree_node ( ) );
		made = of.nodes.count ( ) - 1;

	} else {

		of.free = of.nodes [ made ].parent;

	}

	of.nodes [ made ] = tree_node ( );
	of.nodes [ made ].height = 0;

	return made;

}

void physics::tree_release ( tree& of, int32_t node ) {

	of.nodes [ node ] = tree_node ( );
	of.nodes [ node ].parent = of.free;
	of.nodes [ node ].height = -1;
	of.free = node;

}

int32_t physics::tree_insert ( tree& of, const bounds& fat, int32_t item ) {

	int32_t leaf = tree_allocate ( of );

	of.nodes [ leaf ].box = fat;
	of.nodes [ leaf ].item = item;
	of.leaves++;
	tree_insert_leaf ( of, leaf );

	return leaf;

}

void physics::tree_remove ( tree& of, int32_t leaf ) {

	if ( leaf < 0 || leaf >= of.nodes.count ( ) || of.nodes [ leaf ].height != 0 )
		return;

	tree_remove_leaf ( of, leaf );
	tree_release ( of, leaf );
	of.leaves--;

}

bool physics::tree_move ( tree& of, int32_t leaf, const bounds& tight, float margin ) {

	if ( bounds_contains ( of.nodes [ leaf ].box, tight ) )
		return false;

	tree_remove_leaf ( of, leaf );
	of.nodes [ leaf ].box = bounds_grow ( tight, margin );
	tree_insert_leaf ( of, leaf );

	return true;

}

void physics::tree_insert_leaf ( tree& of, int32_t leaf ) {

	if ( of.root == TREE_ABSENT ) {

		of.root = leaf;
		of.nodes [ leaf ].parent = TREE_ABSENT;

		return;

	}

	bounds box = of.nodes [ leaf ].box;
	int32_t index = of.root;

	while ( of.nodes [ index ].height > 0 ) {

		const tree_node& node = of.nodes [ index ];
		int32_t first = node.first;
		int32_t second = node.second;
		float area = bounds_perimeter ( node.box );
		float combined = bounds_perimeter ( bounds_join ( node.box, box ) );
		float cost = 2.0f * combined;
		float inherited = 2.0f * ( combined - area );
		float cost_first = bounds_perimeter ( bounds_join ( box, of.nodes [ first ].box ) ) + inherited;
		float cost_second = bounds_perimeter ( bounds_join ( box, of.nodes [ second ].box ) ) + inherited;

		if ( of.nodes [ first ].height > 0 )
			cost_first -= bounds_perimeter ( of.nodes [ first ].box );

		if ( of.nodes [ second ].height > 0 )
			cost_second -= bounds_perimeter ( of.nodes [ second ].box );

		if ( cost < cost_first && cost < cost_second )
			break;

		index = cost_first < cost_second ? first : second;

	}

	int32_t sibling = index;
	int32_t old_parent = of.nodes [ sibling ].parent;
	int32_t made = tree_allocate ( of );

	of.nodes [ made ].parent = old_parent;
	of.nodes [ made ].box = bounds_join ( box, of.nodes [ sibling ].box );
	of.nodes [ made ].height = of.nodes [ sibling ].height + 1;
	of.nodes [ made ].first = sibling;
	of.nodes [ made ].second = leaf;
	of.nodes [ sibling ].parent = made;
	of.nodes [ leaf ].parent = made;

	if ( old_parent != TREE_ABSENT ) {

		if ( of.nodes [ old_parent ].first == sibling )
			of.nodes [ old_parent ].first = made;
		else
			of.nodes [ old_parent ].second = made;

	} else {

		of.root = made;

	}

	tree_refit ( of, of.nodes [ leaf ].parent );

}

void physics::tree_remove_leaf ( tree& of, int32_t leaf ) {

	if ( leaf == of.root ) {

		of.root = TREE_ABSENT;

		return;

	}

	int32_t parent = of.nodes [ leaf ].parent;
	int32_t grand = of.nodes [ parent ].parent;
	int32_t sibling = of.nodes [ parent ].first == leaf ? of.nodes [ parent ].second : of.nodes [ parent ].first;

	if ( grand != TREE_ABSENT ) {

		if ( of.nodes [ grand ].first == parent )
			of.nodes [ grand ].first = sibling;
		else
			of.nodes [ grand ].second = sibling;

		of.nodes [ sibling ].parent = grand;
		tree_release ( of, parent );
		tree_refit ( of, grand );

	} else {

		of.root = sibling;
		of.nodes [ sibling ].parent = TREE_ABSENT;
		tree_release ( of, parent );

	}

}

void physics::tree_refit ( tree& of, int32_t from ) {

	int32_t index = from;

	while ( index != TREE_ABSENT ) {

		index = tree_balance ( of, index );

		int32_t first = of.nodes [ index ].first;
		int32_t second = of.nodes [ index ].second;

		of.nodes [ index ].height = 1 + stock::max ( of.nodes [ first ].height, of.nodes [ second ].height );
		of.nodes [ index ].box = bounds_join ( of.nodes [ first ].box, of.nodes [ second ].box );
		index = of.nodes [ index ].parent;

	}

}

int32_t physics::tree_balance ( tree& of, int32_t a ) {

	if ( of.nodes [ a ].height < 2 )
		return a;

	int32_t b = of.nodes [ a ].first;
	int32_t c = of.nodes [ a ].second;
	int32_t lean = of.nodes [ c ].height - of.nodes [ b ].height;

	if ( lean > 1 ) {

		int32_t f = of.nodes [ c ].first;
		int32_t g = of.nodes [ c ].second;

		of.nodes [ c ].first = a;
		of.nodes [ c ].parent = of.nodes [ a ].parent;
		of.nodes [ a ].parent = c;

		if ( of.nodes [ c ].parent != TREE_ABSENT ) {

			if ( of.nodes [ of.nodes [ c ].parent ].first == a )
				of.nodes [ of.nodes [ c ].parent ].first = c;
			else
				of.nodes [ of.nodes [ c ].parent ].second = c;

		} else {

			of.root = c;

		}

		if ( of.nodes [ f ].height > of.nodes [ g ].height ) {

			of.nodes [ c ].second = f;
			of.nodes [ a ].second = g;
			of.nodes [ g ].parent = a;
			of.nodes [ a ].box = bounds_join ( of.nodes [ b ].box, of.nodes [ g ].box );
			of.nodes [ c ].box = bounds_join ( of.nodes [ a ].box, of.nodes [ f ].box );
			of.nodes [ a ].height = 1 + stock::max ( of.nodes [ b ].height, of.nodes [ g ].height );
			of.nodes [ c ].height = 1 + stock::max ( of.nodes [ a ].height, of.nodes [ f ].height );

		} else {

			of.nodes [ c ].second = g;
			of.nodes [ a ].second = f;
			of.nodes [ f ].parent = a;
			of.nodes [ a ].box = bounds_join ( of.nodes [ b ].box, of.nodes [ f ].box );
			of.nodes [ c ].box = bounds_join ( of.nodes [ a ].box, of.nodes [ g ].box );
			of.nodes [ a ].height = 1 + stock::max ( of.nodes [ b ].height, of.nodes [ f ].height );
			of.nodes [ c ].height = 1 + stock::max ( of.nodes [ a ].height, of.nodes [ g ].height );

		}

		return c;

	}

	if ( lean < -1 ) {

		int32_t d = of.nodes [ b ].first;
		int32_t e = of.nodes [ b ].second;

		of.nodes [ b ].first = a;
		of.nodes [ b ].parent = of.nodes [ a ].parent;
		of.nodes [ a ].parent = b;

		if ( of.nodes [ b ].parent != TREE_ABSENT ) {

			if ( of.nodes [ of.nodes [ b ].parent ].first == a )
				of.nodes [ of.nodes [ b ].parent ].first = b;
			else
				of.nodes [ of.nodes [ b ].parent ].second = b;

		} else {

			of.root = b;

		}

		if ( of.nodes [ d ].height > of.nodes [ e ].height ) {

			of.nodes [ b ].second = d;
			of.nodes [ a ].first = e;
			of.nodes [ e ].parent = a;
			of.nodes [ a ].box = bounds_join ( of.nodes [ c ].box, of.nodes [ e ].box );
			of.nodes [ b ].box = bounds_join ( of.nodes [ a ].box, of.nodes [ d ].box );
			of.nodes [ a ].height = 1 + stock::max ( of.nodes [ c ].height, of.nodes [ e ].height );
			of.nodes [ b ].height = 1 + stock::max ( of.nodes [ a ].height, of.nodes [ d ].height );

		} else {

			of.nodes [ b ].second = e;
			of.nodes [ a ].first = d;
			of.nodes [ d ].parent = a;
			of.nodes [ a ].box = bounds_join ( of.nodes [ c ].box, of.nodes [ d ].box );
			of.nodes [ b ].box = bounds_join ( of.nodes [ a ].box, of.nodes [ e ].box );
			of.nodes [ a ].height = 1 + stock::max ( of.nodes [ c ].height, of.nodes [ d ].height );
			of.nodes [ b ].height = 1 + stock::max ( of.nodes [ a ].height, of.nodes [ e ].height );

		}

		return b;

	}

	return a;

}

void physics::tree_query ( const tree& of, const bounds& area, stock::list < int32_t >& found ) {

	int32_t stack [ TREE_STACK ];
	int32_t count = 0;

	if ( of.root == TREE_ABSENT )
		return;

	stack [ count++ ] = of.root;

	while ( count > 0 ) {

		const tree_node& node = of.nodes [ stack [ --count ] ];

		if ( !bounds_overlap ( node.box, area ) )
			continue;

		if ( node.height == 0 ) {

			found.push ( node.item );

			continue;

		}

		if ( count + 2 > TREE_STACK )
			continue;

		stack [ count++ ] = node.first;
		stack [ count++ ] = node.second;

	}

}

void physics::tree_ray_start ( const tree& of, tree_walk& walk ) {

	walk.count = 0;

	if ( of.root != TREE_ABSENT )
		walk.stack [ walk.count++ ] = of.root;

}

int32_t physics::tree_ray_next ( const tree& of, stock::vector3 from, stock::vector3 way, float reach, tree_walk& walk ) {

	while ( walk.count > 0 ) {

		const tree_node& node = of.nodes [ walk.stack [ --walk.count ] ];

		if ( !bounds_ray ( node.box, from, way, reach ) )
			continue;

		if ( node.height == 0 )
			return node.item;

		if ( walk.count + 2 > TREE_STACK )
			continue;

		const bounds& first = of.nodes [ node.first ].box;
		const bounds& second = of.nodes [ node.second ].box;
		bool ahead = stock::dot ( way, second.least + second.most - first.least - first.most ) >= 0.0f;

		walk.stack [ walk.count++ ] = ahead ? node.second : node.first;
		walk.stack [ walk.count++ ] = ahead ? node.first : node.second;

	}

	return TREE_ABSENT;

}

void physics::tree_ray ( const tree& of, stock::vector3 from, stock::vector3 way, float reach, stock::list < int32_t >& found ) {

	tree_walk walk;

	tree_ray_start ( of, walk );

	for ( int32_t item = tree_ray_next ( of, from, way, reach, walk ); item != TREE_ABSENT; item = tree_ray_next ( of, from, way, reach, walk ) )
		found.push ( item );

}

int32_t physics::tree_height ( const tree& of ) {

	return of.root == TREE_ABSENT ? 0 : of.nodes [ of.root ].height;

}

bool physics::tree_valid ( const tree& of ) {

	int32_t leaves = 0;

	for ( int32_t i = 0; i < of.nodes.count ( ); i++ ) {

		const tree_node& node = of.nodes [ i ];

		if ( node.height < 0 )
			continue;

		if ( i != of.root && ( node.parent < 0 || ( of.nodes [ node.parent ].first != i && of.nodes [ node.parent ].second != i ) ) )
			return false;

		if ( node.height == 0 ) {

			leaves++;

			continue;

		}

		const tree_node& first = of.nodes [ node.first ];
		const tree_node& second = of.nodes [ node.second ];

		if ( first.parent != i || second.parent != i || node.height != 1 + stock::max ( first.height, second.height ) )
			return false;

		if ( !bounds_contains ( node.box, first.box ) || !bounds_contains ( node.box, second.box ) )
			return false;

	}

	return leaves == of.leaves;

}