#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/text/text.h"
#include "models/trees/recipes/recipes.h"

#define TREE_LIMBS_MOST 40000
#define TREE_LEAVES_MOST 200000
#define TREE_AGE_LEAST 0.02f
#define TREE_THIN_LEAST 0.0004f
#define TREE_SHED_FROM 0.35f
#define TREE_SHED_FADE 0.12f
#define TREE_FLARE_REACH 0.12f
#define TREE_LEAF_OPENS 5.0f
#define TREE_LEAF_INNER_FROM 0.34f
#define TREE_LIMB_LEAST 0.02f

namespace models {

	struct tree_ring {

		stock::vector3 place;
		stock::vector3 ahead;
		stock::vector3 side;
		float radius = 0.0f;
		float along = 0.0f;

	};

	struct tree_wood {

		int32_t level = 0;
		int32_t parent = -1;
		int32_t first_ring = 0;
		int32_t rings = 0;
		float on_parent = 0.0f;
		float age = 1.0f;
		float length = 0.0f;
		float grown = 0.0f;
		float share = 0.0f;
		float phase = 0.0f;
		float lean = 0.0f;
		uint64_t seed = 0;

	};

	struct tree_leaf {

		stock::vector3 place;
		stock::vector3 ahead;
		stock::vector3 across;
		int32_t wood = -1;
		float along = 0.0f;
		float size = 0.0f;
		float share = 0.0f;

	};

	struct tree_grown {

		stock::list < tree_ring > rings;
		stock::list < tree_wood > woods;
		stock::list < tree_leaf > leaves;
		stock::vector3 middle;
		stock::vector3 reach;
		float top = 0.0f;

	};

	struct tree_joint {

		stock::vector3 place;
		stock::vector3 ahead;
		stock::vector3 side;
		float radius = 0.0f;

	};

	bool trees_grow ( const tree_recipe& by, tree_grown& out, stock::text& why );

	void trees_grow_trunks ( const tree_recipe& by, tree_grown& out );

	bool trees_grow_limbs ( const tree_recipe& by, int32_t level, tree_grown& out, stock::text& why );

	bool trees_grow_leaves ( const tree_recipe& by, tree_grown& out, stock::text& why );

	void trees_grow_wood ( const tree_recipe& by, tree_wood& wood, tree_joint from, float radius, tree_grown& out );

	stock::vector3 trees_steer ( const tree_limb& by, stock::random_state& drawn, stock::vector3 ahead, stock::vector3 side, float step );

	tree_joint trees_joint ( const tree_grown& in, const tree_wood& wood, float along );

	stock::vector3 trees_outward ( const tree_joint& at, float around, float flat );

	stock::vector3 trees_across ( stock::vector3 ahead, stock::vector3 side );

	float trees_crown ( tree_crown shape, float height );

	float trees_grown_share ( float age );

	float trees_born ( float place );

	float trees_age_after ( float age, float born );

	float trees_kept ( float clear, float height, float age );

	void trees_measure ( tree_grown& out );

	int32_t trees_last_level ( const tree_recipe& by );

}