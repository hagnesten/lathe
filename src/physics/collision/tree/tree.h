#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "physics/geometry/frames/frames.h"

#define TREE_ABSENT -1
#define TREE_STACK 256

namespace physics {

	struct tree_node {

		bounds box;
		int32_t parent = TREE_ABSENT;
		int32_t first = TREE_ABSENT;
		int32_t second = TREE_ABSENT;
		int32_t height = -1;
		int32_t item = -1;

	};

	struct tree {

		stock::list < tree_node > nodes;
		int32_t root = TREE_ABSENT;
		int32_t free = TREE_ABSENT;
		int32_t leaves = 0;

	};

	struct tree_walk {

		int32_t stack [ TREE_STACK ];
		int32_t count = 0;

	};

	void tree_clear ( tree& of );

	int32_t tree_allocate ( tree& of );

	void tree_release ( tree& of, int32_t node );

	int32_t tree_insert ( tree& of, const bounds& fat, int32_t item );

	void tree_remove ( tree& of, int32_t leaf );

	bool tree_move ( tree& of, int32_t leaf, const bounds& tight, float margin );

	void tree_insert_leaf ( tree& of, int32_t leaf );

	void tree_remove_leaf ( tree& of, int32_t leaf );

	void tree_refit ( tree& of, int32_t from );

	int32_t tree_balance ( tree& of, int32_t a );

	void tree_query ( const tree& of, const bounds& area, stock::list < int32_t >& found );

	void tree_ray_start ( const tree& of, tree_walk& walk );

	int32_t tree_ray_next ( const tree& of, stock::vector3 from, stock::vector3 way, float reach, tree_walk& walk );

	void tree_ray ( const tree& of, stock::vector3 from, stock::vector3 way, float reach, stock::list < int32_t >& found );

	int32_t tree_height ( const tree& of );

	bool tree_valid ( const tree& of );

}