#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

#define TREE_ENDING ".tree"
#define TREE_BYTES_MOST 65536
#define TREE_LIMBS 3
#define TREE_CHOICES 8
#define TREE_FIELDS 37
#define TREE_LIMB_FIELDS 19
#define TREE_FIELDS_ALL ( TREE_FIELDS + TREE_LIMBS * TREE_LIMB_FIELDS )
#define TREE_KINDS 8
#define TREE_LEVELS 4
#define TREE_VARIANTS_MOST 1000000
#define TREE_VARIANT "variant"
#define TREE_LEVEL "level"
#define TREE_TRUNK 1
#define TREE_BRANCH 2
#define TREE_TWIG 4
#define TREE_SIDE ( TREE_BRANCH | TREE_TWIG )
#define TREE_EVERY ( TREE_TRUNK | TREE_SIDE )

namespace models {

	enum class tree_crown : int32_t {

		EVEN,
		CONE,
		BALL,
		DOME,
		FLAME,
		COLUMN,
		FLAT,
		VASE

	};

	enum class tree_leaf_shape : int32_t {

		OVAL,
		ROUND,
		LOBED,
		POINTED,
		NEEDLE,
		BLADE

	};

	enum class tree_bark : int32_t {

		RIDGED,
		PLATED,
		BANDED,
		RINGED,
		SMOOTH

	};

	enum class tree_kind : uint8_t {

		NUMBER,
		METERS,
		WHOLE,
		CHOICE,
		COLOR,
		PICTURE

	};

	struct tree_limb {

		int32_t count = 0;
		int32_t ring = 1;
		float start = 0.0f;
		float end = 1.0f;
		float length = 0.4f;
		float length_vary = 0.15f;
		float angle = 60.0f;
		float angle_tip = 40.0f;
		float angle_vary = 6.0f;
		float turn = 137.5f;
		float turn_vary = 12.0f;
		float flat = 0.0f;
		float bend = 0.0f;
		float gnarl = 10.0f;
		float rise = 0.0f;
		float thick = 0.6f;
		float taper = 0.9f;
		int32_t sides = 6;
		int32_t steps = 6;

	};

	struct tree_recipe {

		int32_t seed = 1;
		float vary = 0.15f;
		float age = 1.0f;
		float height = 8.0f;
		float width = 0.35f;
		float flare = 0.6f;
		float depth = 0.3f;
		int32_t crown = static_cast < int32_t > ( tree_crown::BALL );
		float clear = 0.0f;
		tree_limb limbs [ TREE_LIMBS ];
		int32_t leaf_count = 10;
		int32_t leaf_inner = 0;
		int32_t leaf_ring = 1;
		float leaf_start = 0.2f;
		float leaf_size = 0.35f;
		float leaf_width = 0.8f;
		float leaf_vary = 0.25f;
		float leaf_bend = 0.0f;
		float leaf_angle = 50.0f;
		float leaf_turn = 137.5f;
		float leaf_flat = 0.0f;
		float leaf_droop = 0.1f;
		float leaf_soft = 0.7f;
		float leaf_fall = 0.0f;
		int32_t leaf_shape = static_cast < int32_t > ( tree_leaf_shape::OVAL );
		int32_t leaf_sprig = 7;
		float leaf_length = 0.42f;
		float leaf_color [ 3 ] = { 0.26f, 0.42f, 0.12f };
		float leaf_mix [ 3 ] = { 0.42f, 0.5f, 0.16f };
		float leaf_rough = 0.85f;
		stock::text leaf_picture;
		int32_t bark = static_cast < int32_t > ( tree_bark::RIDGED );
		float bark_color [ 3 ] = { 0.36f, 0.28f, 0.21f };
		float bark_size = 0.7f;
		float bark_deep = 0.6f;
		float bark_rough = 0.9f;
		stock::text bark_picture;
		stock::text bark_bumps;

	};

	struct tree_row {

		const char* name = nullptr;
		tree_kind kind = tree_kind::NUMBER;
		int32_t offset = 0;
		int32_t limbs = 0;
		float least = 0.0f;
		float most = 0.0f;
		const char* tip = nullptr;
		const char* choices [ TREE_CHOICES ] = { };

	};

	struct tree_field {

		const tree_row* row = nullptr;
		int32_t limb = -1;
		int32_t offset = 0;

	};

	struct tree_grower {

		const char* name = nullptr;
		const char* recipe = nullptr;

	};

	struct tree_asked {

		int32_t variant = 0;
		int32_t level = 0;

	};

	extern const tree_row tree_rows [ TREE_FIELDS ];

	extern const tree_row tree_limb_rows [ TREE_LIMB_FIELDS ];

	extern const tree_grower tree_growers [ TREE_KINDS ];

	const char* trees_limb_name ( int32_t limb );

	tree_field trees_field ( int32_t at );

	stock::text trees_field_name ( int32_t at );

	int32_t trees_field_find ( const stock::text& name );

	int32_t trees_choices ( const tree_row& row );

	int32_t trees_numbers ( const tree_row& row );

	bool trees_field_read ( const stock::lines_document& read, int32_t line, int32_t at, tree_recipe& out );

	void trees_field_write ( const tree_recipe& from, int32_t at, stock::lines_writer& out );

	stock::text trees_field_value ( const tree_recipe& from, int32_t at );

	stock::text trees_field_takes ( int32_t at );

	bool trees_field_put ( tree_recipe& into, const stock::text& name, const stock::text& value, stock::text& why );

	void trees_field_copy ( const tree_recipe& from, int32_t at, tree_recipe& into );

	bool trees_field_same ( const tree_recipe& a, const tree_recipe& b, int32_t at );

	bool trees_parse ( const char* letters, int32_t size, tree_recipe& out, stock::text& why );

	stock::text trees_text ( const tree_recipe& from );

	bool trees_grower ( const stock::text& name, tree_recipe& out );

	bool trees_is ( const stock::text& path );

	bool trees_ask ( const stock::text& words, tree_recipe& into, tree_asked& asked, stock::text& why );

	bool trees_whole ( const stock::text& value, int32_t least, int32_t most, int32_t& out );

	stock::text trees_path ( const stock::text& bare, const tree_recipe& own, const tree_recipe& wanted, const tree_asked& asked );

	void trees_vary ( tree_recipe& into, int32_t variant );

}