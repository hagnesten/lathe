#include "models/mtlx/surfaces/surfaces.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const models::mtlx_shader_row models::mtlx_shader_rows [ MTLX_SHADERS ] = {
	{ "standard_surface", mtlx_standard },
	{ "open_pbr_surface", mtlx_open_surface },
	{ "gltf_pbr", mtlx_shared },
	{ "UsdPreviewSurface", mtlx_preview },
	{ "surface_unlit", mtlx_unlit }
};

void models::mtlx_looks ( const mtlx_document& from, stock::list < mtlx_look >& out ) {

	out.clear ( );

	for ( const mtlx_node& one : from.top.nodes ) {

		const mtlx_input* surface = mtlx_input_find ( one.inputs, "surfaceshader" );

		if ( !( one.kind == "surfacematerial" ) || out.count ( ) >= MTLX_LOOKS_MOST )
			continue;

		mtlx_look& made = out.emplace ( );

		made.name = one.name;
		mtlx_look_make ( from, surface ? *surface : mtlx_input ( ), made );

	}

	if ( !out.empty ( ) )
		return;

	for ( const mtlx_node& one : from.top.nodes ) {

		if ( !( one.type == "surfaceshader" ) || out.count ( ) >= MTLX_LOOKS_MOST )
			continue;

		mtlx_look& made = out.emplace ( );
		mtlx_input surface;

		surface.node = one.name;
		made.name = one.name;
		mtlx_look_make ( from, surface, made );

	}

}

const models::mtlx_node* models::mtlx_shader_find ( mtlx_weave& weave, const mtlx_input& from, int32_t& frame ) {

	mtlx_input at = from;

	for ( int32_t step = 0; step < MTLX_CHAIN_MOST; step++ ) {

		const mtlx_node* found = nullptr;
		mtlx_frame inner;
		stock::text output = at.output;

		if ( !at.graph.empty ( ) ) {

			inner.graph = mtlx_graph_find ( *weave.from, at.graph );
			inner.outer = 0;

		} else {

			found = mtlx_node_find ( *weave.frames [ frame ].graph, at.node );

			if ( !found )
				return nullptr;

			for ( const mtlx_shader_row& one : mtlx_shader_rows )
				if ( found->kind == one.kind )
					return found;

			const mtlx_definition* definition = mtlx_definition_find ( *weave.from, *found );

			inner.graph = definition ? mtlx_body ( *weave.from, *definition ) : nullptr;
			inner.definition = definition;
			inner.user = found;
			inner.outer = frame;

			if ( !inner.graph && found->kind == "mix" ) {

				mtlx_note ( weave, "of the surfaces mixed in ", found->name, " only the lower one is used" );
				at = mtlx_settle ( weave, frame, *found, "bg" );

				continue;

			}

		}

		if ( !inner.graph )
			return found;

		const mtlx_input* next = nullptr;

		for ( const mtlx_input& one : inner.graph->outputs )
			if ( !next || one.name == output )
				next = &one;

		if ( !next )
			return nullptr;

		frame = mtlx_frame_of ( weave, inner );
		at = *next;

	}

	return nullptr;

}

void models::mtlx_look_make ( const mtlx_document& from, const mtlx_input& surface, mtlx_look& out ) {

	mtlx_weave weave;
	int32_t frame = 0;

	mtlx_begin ( from, weave );

	const mtlx_node* found = mtlx_shader_find ( weave, surface, frame );
	mtlx_finish finish = mtlx_plain_finish ( );
	stock::text output;
	bool known = false;

	for ( const mtlx_shader_row& one : mtlx_shader_rows ) {

		if ( !found || !( found->kind == one.kind ) )
			continue;

		mtlx_call at = { weave, frame, *found, output };

		one.run ( at, finish );
		known = true;

	}

	if ( !known )
		out.why = found ? stock::writer ( ).add ( "its surface is a " ).add ( found->kind ).add ( "; standard_surface, open_pbr_surface, gltf_pbr, UsdPreviewSurface and surface_unlit can be read" ).take ( ) : stock::text ( "it has no surface" );
	else
		mtlx_finish_write ( weave, finish, out );

	if ( known && !weave.why.empty ( ) )
		out.why = weave.why;

	out.notes = weave.notes;

}

models::mtlx_finish models::mtlx_plain_finish ( ) {

	mtlx_finish made;

	made.color = mtlx_numbers ( 1.0f, 1.0f, 1.0f );
	made.opacity = mtlx_number ( 1.0f );
	made.rough = mtlx_number ( 0.5f );
	made.bump = mtlx_numbers ( 0.0f, 0.0f, 1.0f );
	made.glow = mtlx_numbers ( 0.0f, 0.0f, 0.0f );
	made.shade = mtlx_number ( 1.0f );
	made.cloth = made.glow;
	made.cloth_rough = mtlx_number ( 0.5f );
	made.through = made.glow;
	made.soft = made.glow;
	made.soft_depth = mtlx_number ( 0.01f );
	made.bend = mtlx_number ( 1.5f );
	made.thick = mtlx_number ( 0.1f );

	return made;

}

void models::mtlx_tint ( const mtlx_call& at, mtlx_finish& out, const mtlx_value& amount, const mtlx_value& color ) {

	if ( !amount.fixed ) {

		mtlx_note ( at.weave, "how much light passes through ", at.of.name, " differs from place to place, which a material cannot do; it is solid" );

		return;

	}

	out.glass = amount;
	out.color = mtlx_mix ( at.weave, out.color, color, amount );

}

void models::mtlx_soften ( const mtlx_call& at, mtlx_finish& out, const mtlx_value& amount, const mtlx_value& color, const mtlx_value& reach, bool thin ) {

	mtlx_weave& weave = at.weave;

	if ( mtlx_is_number ( amount, 0.0f ) )
		return;

	out.color = mtlx_mix ( weave, out.color, color, amount );

	if ( thin ) {

		out.through = mtlx_do ( weave, mtlx_math::TIMES, color, amount );

		return;

	}

	if ( !reach.fixed ) {

		out.soft = mtlx_do ( weave, mtlx_math::TIMES, mtlx_sized ( weave, mtlx_number ( 1.0f ), 3 ), amount );

		return;

	}

	float most = stock::max ( stock::max ( mtlx_at ( reach, 0 ), mtlx_at ( reach, 1 ) ), mtlx_at ( reach, 2 ) );

	out.soft_depth = mtlx_number ( most );
	out.soft = mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::OVER, mtlx_sized ( weave, reach, 3 ), mtlx_number ( most ) ), amount );

}

void models::mtlx_open ( mtlx_finish& out, float edge ) {

	if ( mtlx_is_number ( out.opacity, 1.0f ) )
		return;

	if ( out.opacity.fixed )
		out.see_through = true;
	else
		out.cutout = edge;

}

void models::mtlx_standard ( const mtlx_call& at, mtlx_finish& out ) {

	mtlx_weave& weave = at.weave;
	mtlx_value white = mtlx_numbers ( 1.0f, 1.0f, 1.0f );
	bool thin = !mtlx_is_number ( mtlx_in ( at, "thin_walled" ), 0.0f );
	mtlx_value reach = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "subsurface_radius", white ), mtlx_in ( at, "subsurface_scale", 1.0f ) );

	out.color = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "base_color", mtlx_numbers ( 0.8f, 0.8f, 0.8f ) ), mtlx_in ( at, "base", 1.0f ) );
	mtlx_soften ( at, out, mtlx_in ( at, "subsurface" ), mtlx_in ( at, "subsurface_color", white ), reach, thin );
	mtlx_tint ( at, out, mtlx_in ( at, "transmission" ), mtlx_in ( at, "transmission_color", white ) );
	out.metal = mtlx_in ( at, "metalness" );
	out.rough = mtlx_in ( at, "specular_roughness", 0.2f );
	out.bend = mtlx_in ( at, "specular_IOR", 1.5f );
	out.stretch = mtlx_in ( at, "specular_anisotropy" );
	out.stretch_turn = mtlx_in ( at, "specular_rotation" );
	out.cloth = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "sheen_color", white ), mtlx_in ( at, "sheen" ) );
	out.cloth_rough = mtlx_in ( at, "sheen_roughness", 0.3f );
	out.coat = mtlx_in ( at, "coat" );
	out.coat_rough = mtlx_in ( at, "coat_roughness", 0.1f );
	out.glow = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "emission_color", white ), mtlx_in ( at, "emission" ) );
	out.opacity = mtlx_part ( weave, mtlx_in ( at, "opacity", white ), 0 );
	out.bump = mtlx_in ( at, "normal", out.bump );
	mtlx_open ( out, 0.5f );

}

void models::mtlx_open_surface ( const mtlx_call& at, mtlx_finish& out ) {

	mtlx_weave& weave = at.weave;
	mtlx_value white = mtlx_numbers ( 1.0f, 1.0f, 1.0f );
	bool thin = !mtlx_is_number ( mtlx_in ( at, "geometry_thin_walled" ), 0.0f );
	mtlx_value reach = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "subsurface_radius_scale", mtlx_numbers ( 1.0f, 0.5f, 0.25f ) ), mtlx_in ( at, "subsurface_radius", 1.0f ) );

	out.color = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "base_color", mtlx_numbers ( 0.8f, 0.8f, 0.8f ) ), mtlx_in ( at, "base_weight", 1.0f ) );
	mtlx_soften ( at, out, mtlx_in ( at, "subsurface_weight" ), mtlx_in ( at, "subsurface_color", mtlx_numbers ( 0.8f, 0.8f, 0.8f ) ), reach, thin );
	mtlx_tint ( at, out, mtlx_in ( at, "transmission_weight" ), mtlx_in ( at, "transmission_color", white ) );
	out.metal = mtlx_in ( at, "base_metalness" );
	out.rough = mtlx_in ( at, "specular_roughness", 0.3f );
	out.bend = mtlx_in ( at, "specular_ior", 1.5f );
	out.stretch = mtlx_in ( at, "specular_roughness_anisotropy" );
	out.cloth = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "fuzz_color", white ), mtlx_in ( at, "fuzz_weight" ) );
	out.cloth_rough = mtlx_in ( at, "fuzz_roughness", 0.5f );
	out.coat = mtlx_in ( at, "coat_weight" );
	out.coat_rough = mtlx_in ( at, "coat_roughness" );
	out.glow = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "emission_color", white ), mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "emission_luminance" ), mtlx_number ( 1.0f / MTLX_NITS ) ) );
	out.opacity = mtlx_in ( at, "geometry_opacity", 1.0f );
	out.bump = mtlx_in ( at, "geometry_normal", out.bump );
	mtlx_open ( out, 0.5f );

}

void models::mtlx_shared ( const mtlx_call& at, mtlx_finish& out ) {

	mtlx_weave& weave = at.weave;
	mtlx_value white = mtlx_numbers ( 1.0f, 1.0f, 1.0f );
	mtlx_value mode = mtlx_in ( at, "alpha_mode" );

	out.color = mtlx_in ( at, "base_color", white );
	mtlx_tint ( at, out, mtlx_in ( at, "transmission" ), out.color );
	out.metal = mtlx_in ( at, "metallic", 1.0f );
	out.rough = mtlx_in ( at, "roughness", 1.0f );
	out.shade = mtlx_in ( at, "occlusion", 1.0f );
	out.bend = mtlx_in ( at, "ior", 1.5f );
	out.cloth = mtlx_in ( at, "sheen_color", mtlx_numbers ( 0.0f, 0.0f, 0.0f ) );
	out.cloth_rough = mtlx_in ( at, "sheen_roughness" );
	out.coat = mtlx_in ( at, "clearcoat" );
	out.coat_rough = mtlx_in ( at, "clearcoat_roughness" );
	out.glow = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "emissive", mtlx_numbers ( 0.0f, 0.0f, 0.0f ) ), mtlx_in ( at, "emissive_strength", 1.0f ) );
	out.thick = mtlx_in ( at, "thickness" );
	out.stretch = mtlx_in ( at, "anisotropy_strength" );
	out.stretch_turn = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "anisotropy_rotation" ), mtlx_number ( 0.15915494f ) );
	out.bump = mtlx_in ( at, "normal", out.bump );

	if ( mtlx_is_number ( mode, 0.0f ) )
		return;

	out.opacity = mtlx_in ( at, "alpha", 1.0f );
	out.see_through = mtlx_is_number ( mode, 2.0f );

	if ( !out.see_through )
		out.cutout = mtlx_in ( at, "alpha_cutoff", 0.5f ).numbers [ 0 ];

}

void models::mtlx_preview ( const mtlx_call& at, mtlx_finish& out ) {

	mtlx_value edge = mtlx_in ( at, "opacityThreshold" );

	out.color = mtlx_in ( at, "diffuseColor", mtlx_numbers ( 0.18f, 0.18f, 0.18f ) );
	out.metal = mtlx_in ( at, "metallic" );
	out.rough = mtlx_in ( at, "roughness", 0.5f );
	out.coat = mtlx_in ( at, "clearcoat" );
	out.coat_rough = mtlx_in ( at, "clearcoatRoughness", 0.01f );
	out.glow = mtlx_in ( at, "emissiveColor", mtlx_numbers ( 0.0f, 0.0f, 0.0f ) );
	out.shade = mtlx_in ( at, "occlusion", 1.0f );
	out.opacity = mtlx_in ( at, "opacity", 1.0f );
	out.bend = mtlx_in ( at, "ior", 1.5f );
	out.bump = mtlx_in ( at, "normal", out.bump );

	if ( mtlx_is_number ( out.opacity, 1.0f ) )
		return;

	if ( mtlx_is_number ( edge, 0.0f ) )
		out.see_through = true;
	else
		out.cutout = edge.numbers [ 0 ];

}

void models::mtlx_unlit ( const mtlx_call& at, mtlx_finish& out ) {

	out.color = mtlx_numbers ( 0.0f, 0.0f, 0.0f );
	out.metal = mtlx_number ( 1.0f );
	out.rough = mtlx_number ( 1.0f );
	out.glow = mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_in ( at, "emission_color", mtlx_numbers ( 1.0f, 1.0f, 1.0f ) ), mtlx_in ( at, "emission", 1.0f ) );
	out.opacity = mtlx_in ( at, "opacity", 1.0f );
	mtlx_open ( out, 0.5f );

}

void models::mtlx_field ( material& into, const char* name, const mtlx_value& value ) {

	int32_t index = material_field_find ( name );

	if ( index < 0 )
		return;

	const material_field& field = material_fields [ index ];
	float* cells = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &into ) + field.offset );
	bool changed = false;

	for ( int32_t i = 0; i < field.count; i++ ) {

		float number = stock::clamp ( mtlx_at ( value, i ), field.least, field.most );

		changed = changed || number != cells [ i ];
		cells [ i ] = number;

	}

	if ( changed )
		into.set |= 1ull << index;

}

models::mtlx_value models::mtlx_shown ( const mtlx_value& light ) {

	float shown [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ )
		shown [ i ] = static_cast < float > ( image::linear_to_srgb ( static_cast < double > ( stock::clamp ( mtlx_at ( light, i ), 0.0f, 1.0f ) ) ) );

	return mtlx_numbers ( shown [ 0 ], shown [ 1 ], shown [ 2 ] );

}

void models::mtlx_picture_field ( material& into, const char* name, const stock::text& path ) {

	int32_t index = material_field_find ( name );

	material_path ( into, material_fields [ index ] ) = path;
	into.set |= 1ull << index;

}

bool models::mtlx_direct ( const mtlx_weave& weave, const mtlx_value& of, const char* kind, stock::text& picture, float& strength ) {

	const wire_node* from = of.fixed ? nullptr : wires_find ( weave.graph, of.node );

	if ( !from || !( from->kind == kind ) || wires_part ( *from, "uv" ) || !( of.output == "color" || of.output == "bump" ) )
		return false;

	const wire_part* deep = wires_part ( *from, "strength" );

	if ( deep && deep->value != wire_value::NUMBERS )
		return false;

	strength = deep ? deep->numbers [ 0 ] : 1.0f;
	picture = wires_part ( *from, "picture" )->words;

	return true;

}

void models::mtlx_settle_glow ( mtlx_finish& finish, material& into ) {

	float most = stock::max ( stock::max ( mtlx_at ( finish.glow, 0 ), mtlx_at ( finish.glow, 1 ) ), mtlx_at ( finish.glow, 2 ) );
	float by = most > 1.0f ? most : 1.0f;

	mtlx_field ( into, "glow", mtlx_shown ( mtlx_numbers ( mtlx_at ( finish.glow, 0 ) / by, mtlx_at ( finish.glow, 1 ) / by, mtlx_at ( finish.glow, 2 ) / by ) ) );
	mtlx_field ( into, "glow_strength", mtlx_number ( by ) );

}

void models::mtlx_finish_write ( mtlx_weave& weave, mtlx_finish& finish, mtlx_look& out ) {

	const mtlx_finish_row rows [ ] = {
		{ "color", &finish.color, 3, true },
		{ "metal", &finish.metal, 1, true },
		{ "rough", &finish.rough, 1, true },
		{ "coat", &finish.coat, 1, true },
		{ "coat_rough", &finish.coat_rough, 1, true },
		{ "cloth", &finish.cloth, 3, true },
		{ "cloth_rough", &finish.cloth_rough, 1, true },
		{ "through", &finish.through, 3, true },
		{ "soft", &finish.soft, 3, true },
		{ "soft_depth", &finish.soft_depth, 1, true },
		{ "stretch", &finish.stretch, 1, true },
		{ "stretch_turn", &finish.stretch_turn, 1, true },
		{ "glass", &finish.glass, 1, false },
		{ "bend", &finish.bend, 1, false },
		{ "thick", &finish.thick, 1, false }
	};
	wire_node surface;
	material& made = out.made;
	stock::text picture;
	float strength = 1.0f;

	surface.kind = stock::text ( "surface" );

	if ( mtlx_direct ( weave, finish.color, "picture", picture, strength ) ) {

		mtlx_picture_field ( made, "picture", picture );
		finish.color = mtlx_numbers ( 1.0f, 1.0f, 1.0f );

	}

	if ( mtlx_direct ( weave, finish.glow, "picture", picture, strength ) ) {

		mtlx_picture_field ( made, "glow_picture", picture );
		finish.glow = mtlx_numbers ( 1.0f, 1.0f, 1.0f );

	}

	if ( mtlx_direct ( weave, finish.bump, "bumps", picture, strength ) ) {

		mtlx_picture_field ( made, "bumps", picture );
		mtlx_field ( made, "bump_scale", mtlx_number ( strength ) );

	} else if ( finish.bump.bump ) {

		mtlx_give ( weave, surface, "bump", finish.bump );

	} else if ( !finish.bump.fixed ) {

		mtlx_note ( weave, "the way the surface faces is left as the mesh has it, since only normal maps can turn it", stock::text ( ) );

	}

	for ( const mtlx_finish_row& row : rows ) {

		if ( row.value->fixed && !row.value->placed )
			mtlx_field ( made, row.name, row.count == 3 ? mtlx_shown ( *row.value ) : *row.value );
		else if ( row.wired )
			mtlx_give ( weave, surface, row.name, mtlx_sized ( weave, *row.value, row.count ) );
		else
			mtlx_note ( weave, "", stock::text ( row.name ), " cannot differ from place to place, so the material's own is used" );

	}

	if ( finish.opacity.fixed )
		mtlx_field ( made, "color", mtlx_numbers ( made.color [ 0 ], made.color [ 1 ], made.color [ 2 ], finish.opacity.numbers [ 0 ] ) );
	else
		mtlx_give ( weave, surface, "opacity", mtlx_sized ( weave, finish.opacity, 1 ) );

	if ( finish.glow.fixed )
		mtlx_settle_glow ( finish, made );
	else
		mtlx_give ( weave, surface, "glow", mtlx_sized ( weave, finish.glow, 3 ) );

	if ( !mtlx_is_number ( finish.shade, 1.0f ) )
		mtlx_give ( weave, surface, "shade", mtlx_sized ( weave, finish.shade, 1 ) );

	if ( finish.cutout > 0.0f )
		mtlx_field ( made, "cutout", mtlx_number ( finish.cutout ) );

	if ( finish.see_through ) {

		made.blend = material_blend::SEE_THROUGH;
		made.set |= 1ull << material_field_find ( "blend" );

	}

	if ( weave.clamped ) {

		made.edges = material_edges::CLAMP;
		made.set |= 1ull << material_field_find ( "edges" );

	}

	if ( !surface.parts.empty ( ) ) {

		mtlx_value placed = mtlx_emit ( weave, surface, "", 1 );

		mtlx_arrange ( weave.graph, placed.node );
		out.graph = weave.graph;

	}

	for ( const stock::text& one : weave.pictures ) {

		bool used = false;

		for ( const stock::text& own : made.pictures )
			used = used || own == one;

		for ( const wire_node& node : out.graph.nodes )
			for ( const wire_part& part : node.parts )
				used = used || ( part.value == wire_value::WORDS && part.words == one );

		if ( used )
			out.pictures.push ( one );

	}

}

void models::mtlx_arrange ( wire_graph& graph, uint64_t surface ) {

	stock::list < int32_t > deep;
	stock::list < int32_t > filled;
	stock::list < wire_node > kept;
	int32_t most = 0;

	deep.resize ( graph.nodes.count ( ) );

	for ( int32_t& one : deep )
		one = -1;

	for ( int32_t i = graph.nodes.count ( ) - 1; i >= 0; i-- ) {

		if ( graph.nodes [ i ].id == surface )
			deep [ i ] = 0;

		if ( deep [ i ] < 0 )
			continue;

		most = stock::max ( most, deep [ i ] );

		for ( const wire_part& part : graph.nodes [ i ].parts )
			if ( part.value == wire_value::LINK && part.from >= 1 && part.from <= static_cast < uint64_t > ( i ) )
				deep [ static_cast < int32_t > ( part.from ) - 1 ] = stock::max ( deep [ static_cast < int32_t > ( part.from ) - 1 ], deep [ i ] + 1 );

	}

	filled.resize ( most + 1 );

	for ( int32_t i = 0; i < graph.nodes.count ( ); i++ ) {

		if ( deep [ i ] < 0 )
			continue;

		graph.nodes [ i ].place [ 0 ] = 0.0f - MTLX_COLUMN * static_cast < float > ( deep [ i ] );
		graph.nodes [ i ].place [ 1 ] = MTLX_ROW * static_cast < float > ( filled [ deep [ i ] ]++ );
		kept.push ( graph.nodes [ i ] );

	}

	graph.nodes = stock::move ( kept );

}