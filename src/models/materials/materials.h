#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/names/names.h"
#include "stock/formats/lines/lines.h"

#define MATERIAL_ENDING ".material"
#define MATERIAL_BYTES_MOST 65536
#define MATERIAL_PARENTS_MOST 16
#define MATERIAL_PICTURES 8
#define MATERIAL_MASK 5
#define MATERIAL_COVER 6
#define MATERIAL_WORN 7
#define MATERIAL_LAYERS 3
#define MATERIAL_CHOICES 3
#define MATERIAL_FIELDS 53
#define MATERIAL_KNOBS_MOST 64

namespace models {

	enum class material_blend : int32_t {

		SOLID,
		SEE_THROUGH,
		ADD

	};

	enum class material_sides : int32_t {

		FRONT,
		BOTH

	};

	enum class material_edges : int32_t {

		REPEAT,
		CLAMP

	};

	enum class material_flat : int32_t {

		OWN,
		MATERIAL

	};

	enum class material_packing : int32_t {

		SMALL,
		FINE,
		PLAIN

	};

	enum class material_kind : uint8_t {

		NUMBER,
		COLOR,
		PICTURE,
		LAYER,
		SHADING,
		CHOICE

	};

	struct material_link {

		stock::text part;
		stock::text value;

	};

	struct material_shared {

		stock::name name;
		float values [ 4 ] = { };

	};

	struct material_knob {

		stock::text name;
		stock::text picture;
		float values [ 4 ] = { };
		int32_t count = 0;

	};

	struct material {

		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		float bump_scale = 1.0f;
		float glow [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float glow_strength = 1.0f;
		float shade_strength = 1.0f;
		float tiling [ 2 ] = { 1.0f, 1.0f };
		float offset [ 2 ] = { 0.0f, 0.0f };
		float cutout = 0.0f;
		float coat = 0.0f;
		float coat_rough = 0.0f;
		float cloth [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float cloth_rough = 0.5f;
		float through [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float soft [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float soft_depth = 0.01f;
		float soft_spread = 0.0f;
		float stretch = 0.0f;
		float stretch_turn = 0.0f;
		float hair = 0.0f;
		float hair_lift = 3.0f;
		float iris = 0.0f;
		float iris_deep = 0.5f;
		float glass = 0.0f;
		float bend = 1.5f;
		float thick = 0.1f;
		float sway = 0.0f;
		float flutter = 0.0f;
		material_blend blend = material_blend::SOLID;
		material_sides sides = material_sides::FRONT;
		material_edges edges = material_edges::REPEAT;
		material_packing packing = material_packing::FINE;
		material_flat flat_picture = material_flat::OWN;
		stock::text pictures [ MATERIAL_PICTURES ];
		stock::text layers [ MATERIAL_LAYERS ];
		float layer_edge = 0.0f;
		float worn_edge = 0.1f;
		float vary_size = 0.0f;
		float vary_turn = 0.0f;
		float vary_place = 0.0f;
		stock::text from;
		stock::text code;
		stock::text shading;
		stock::text moving;
		float moving_reach = 1.0f;
		stock::list < material_knob > knobs;
		stock::list < material_link > links;
		stock::list < material > over;
		uint64_t set = 0;

	};

	struct material_field {

		const char* name = nullptr;
		material_kind kind = material_kind::NUMBER;
		int32_t offset = 0;
		int32_t count = 1;
		float least = 0.0f;
		float most = 0.0f;
		const char* tip = nullptr;
		const char* choices [ MATERIAL_CHOICES ] = { };

	};

	extern const material_field material_fields [ MATERIAL_FIELDS ];

	bool material_is ( const stock::text& path );

	bool material_names_file ( material_kind kind );

	bool material_special ( const material& of );

	bool material_spreads ( const material& of );

	bool material_glass ( const material& of );

	bool material_solid ( const material& of );

	bool material_layered ( const material& of );

	bool material_linked ( const material& of );

	stock::text& material_path ( material& of, const material_field& field );

	const stock::text& material_path ( const material& of, const material_field& field );

	int32_t material_field_find ( const char* name );

	bool material_field_read ( const stock::lines_document& read, int32_t line, int32_t field, material& out );

	void material_field_write ( const material& from, int32_t field, stock::lines_writer& out );

	void material_field_copy ( const material& from, int32_t field, material& into );

	const material_link* material_link_find ( const material& from, const stock::text& part );

	void material_link_put ( material& into, const stock::text& part, const stock::text& value );

	int32_t material_link_read ( const stock::lines_document& read, int32_t line, material& out );

	void material_link_write ( const material& from, const stock::text& part, stock::lines_writer& out );

	void material_share ( material& into, const material_shared* shared, int32_t count );

	const material_knob* material_knob_find ( const material& from, const stock::text& name );

	void material_knob_put ( material& into, const material_knob& one );

	bool material_knob_read ( const stock::lines_document& read, int32_t line, material& out );

	void material_knob_write ( const material& look, const material_knob& from, stock::lines_writer& out );

	bool material_parse ( const char* letters, int32_t size, material& out, stock::text& why );

	stock::text material_text ( const material& from );

	bool material_inherit ( const stock::text& root, const stock::text& path, material& out, stock::list < stock::text >& chain, stock::text& why );

	bool material_layers_load ( const stock::text& root, material& out, stock::list < stock::text >& files, stock::text& why );

	bool material_load ( const stock::text& root, const stock::text& path, material& out, stock::list < stock::text >& files, stock::text& why );

}