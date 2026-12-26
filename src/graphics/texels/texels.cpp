#include "graphics/texels/texels.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "image/palette/palette.h"
#include "image/decoding/decoding.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/modeling/modeling.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::texel_source =
	"struct texel_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct texel_card {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 outline;\n"
	"\tfloat4 cell;\n"
	"\tfloat4 palette;\n"
	"}\n"
	"\n"
	"[draw] uniform texel_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 eye;\n"
	"}\n"
	"\n"
	"[material] texture2d texel_color;\n"
	"[material] texture2d texel_depth;\n"
	"\n"
	"struct texel_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 world;\n"
	"\tfloat3 forward;\n"
	"\tfloat2 reach;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 outline;\n"
	"\tfloat4 cell;\n"
	"\tfloat4 palette;\n"
	"}\n"
	"\n"
	"struct texel_to_screen {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat depth : depth;\n"
	"}\n"
	"\n"
	"vertex texel_to_pixel texel_vertex ( texel_point point, texel_card from ) {\n"
	"\ttexel_to_pixel out;\n"
	"\tout.world = from.across.xyz * point.position.x + from.up.xyz * point.position.y + from.place.xyz;\n"
	"\tout.position = texel_camera.view_projection * float4 ( out.world, 1 );\n"
	"\tout.forward = from.forward.xyz;\n"
	"\tout.reach = float2 ( from.across.w, from.up.w );\n"
	"\tout.uv = point.uv;\n"
	"\tout.outline = from.outline;\n"
	"\tout.cell = from.cell;\n"
	"\tout.palette = from.palette;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel texel_to_screen texel_pixel ( texel_to_pixel from ) {\n"
	"\ttexel_to_screen out;\n"
	"\tint2 wide = int2 ( from.cell.zw );\n"
	"\tint2 at = clamp ( int2 ( floor ( from.uv * from.cell.zw ) ), int2 ( 0, 0 ), wide - int2 ( 1, 1 ) );\n"
	"\tint2 first = int2 ( from.cell.xy );\n"
	"\tfloat depth = load ( texel_depth, first + at, 0 ).r;\n"
	"\tfloat3 color = load ( texel_color, first + at, 0 ).rgb;\n"
	"\tif ( depth <= 0 ) {\n"
	"\t\tif ( from.outline.a <= 0 )\n"
	"\t\t\tdiscard;\n"
	"\t\tif ( at.x > 0 )\n"
	"\t\t\tdepth = max ( depth, load ( texel_depth, first + at - int2 ( 1, 0 ), 0 ).r );\n"
	"\t\tif ( at.y > 0 )\n"
	"\t\t\tdepth = max ( depth, load ( texel_depth, first + at - int2 ( 0, 1 ), 0 ).r );\n"
	"\t\tif ( at.x < wide.x - 1 )\n"
	"\t\t\tdepth = max ( depth, load ( texel_depth, first + at + int2 ( 1, 0 ), 0 ).r );\n"
	"\t\tif ( at.y < wide.y - 1 )\n"
	"\t\t\tdepth = max ( depth, load ( texel_depth, first + at + int2 ( 0, 1 ), 0 ).r );\n"
	"\t\tif ( depth <= 0 )\n"
	"\t\t\tdiscard;\n"
	"\t\tcolor = from.outline.rgb;\n"
	"\t}\n"
	"\tfloat4x4 lens = texel_camera.view_projection;\n"
	"\tfloat3 widening = float3 ( lens [ 0 ].w, lens [ 1 ].w, lens [ 2 ].w );\n"
	"\tfloat3 along = from.forward;\n"
	"\tfloat least = -1000000.0;\n"
	"\tif ( dot ( widening, widening ) > 0.000000000001 ) {\n"
	"\t\tfloat3 away = from.world - texel_camera.eye.xyz;\n"
	"\t\tfloat deep = max ( dot ( away, from.forward ), 0.0001 );\n"
	"\t\talong = away / deep;\n"
	"\t\tleast = -0.95 * deep;\n"
	"\t}\n"
	"\tfloat4 placed = lens * float4 ( from.world + along * max ( lerp ( from.reach.y, from.reach.x, depth ), least ), 1 );\n"
	"\tbool marks = texel_camera.eye.w > 0.5;\n"
	"\tout.color = marks ? float4 ( from.palette.x ) : float4 ( color, 1 );\n"
	"\tout.depth = clamp ( placed.z / placed.w * ( marks ? 1.00001 : 1.0 ), 0.0, 1.0 );\n"
	"\treturn out;\n"
	"}";

bool graphics::texels_begin ( texel_state& state, gpu::device on ) {

	if ( state.ready || !state.problem.empty ( ) )
		return state.ready;

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( texel_source, "texel_vertex", vertex_code, state.problem ) || !shaders_compile ( texel_source, "texel_pixel", pixel_code, state.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	const char* names [ TEXELS_PICTURES ] = { "texel_color", "texel_depth" };
	gpu::pipeline_desc desc;
	gpu::texture_desc sheet;
	gpu::bind_item items [ TEXELS_PICTURES ];

	state.vertex = shaders_make ( on, vertex_code );
	state.pixel = shaders_make ( on, pixel_code );
	shaders_layouts ( on, stages, 2, state.layouts );
	desc.vertex = state.vertex;
	desc.pixel = state.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = state.layouts [ i ];

	desc.draw_data_size = TEXELS_DRAW_DATA;
	desc.attribute_count = 4 + TEXELS_INSTANCE_ROWS;
	reliefs_streams ( desc );
	desc.streams [ 1 ].stride = TEXELS_INSTANCE_BYTES;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.depth = gpu::format::D32_FLOAT;
	desc.name = "texels";
	state.cards.desc = desc;
	desc.colors [ 0 ] = gpu::format::R16_FLOAT;
	desc.depth_write = false;
	desc.name = "texel marks";
	state.marks.desc = desc;
	sheet.width = TEXELS_SHEET;
	sheet.height = TEXELS_SHEET;
	sheet.pixels = gpu::format::RGBA16_FLOAT;
	sheet.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	sheet.name = "texel color";
	state.color = gpu::texture_make ( on, sheet );
	sheet.pixels = gpu::format::D32_FLOAT;
	sheet.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_SAMPLED;
	sheet.name = "texel depth";
	state.depth = gpu::texture_make ( on, sheet );
	sheet.width = PALETTE_COLORS_MOST;
	sheet.height = TEXELS_PALETTES;
	sheet.pixels = gpu::format::RGBA8_UNORM;
	sheet.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	sheet.name = "texel palettes";
	state.palette_rows = gpu::texture_make ( on, sheet );
	state.palette_pixels.fill ( PALETTE_COLORS_MOST * TEXELS_PALETTES * 4, 0 );

	const gpu::texture pictures [ TEXELS_PICTURES ] = { state.color, state.depth };

	for ( int32_t i = 0; i < TEXELS_PICTURES; i++ ) {

		items [ i ].slot = shaders_binding ( pixel_code.reflect, names [ i ] );
		items [ i ].picture = gpu::texture_view ( on, pictures [ i ] );

	}

	state.pictures = gpu::bind_set_make ( on, state.layouts [ 2 ], items, TEXELS_PICTURES );
	state.ready = sampling_take ( on, state.cards, 1 ).value && sampling_take ( on, state.marks, 1 ).value && state.palette_rows.value && state.pictures.value;

	if ( state.ready )
		return true;

	texels_end ( state, on );
	state.problem = stock::text ( "the sheet that meshes are drawn into as pixels could not be made" );

	return false;

}

void graphics::texels_end ( texel_state& state, gpu::device on ) {

	gpu::bind_set_destroy ( on, state.pictures );
	sampling_drop ( on, state.cards );
	sampling_drop ( on, state.marks );
	gpu::shader_destroy ( on, state.vertex );
	gpu::shader_destroy ( on, state.pixel );
	gpu::texture_destroy ( on, state.color );
	gpu::texture_destroy ( on, state.depth );
	gpu::texture_destroy ( on, state.palette_rows );

	for ( gpu::bind_layout layout : state.layouts )
		gpu::bind_layout_destroy ( on, layout );

	state = texel_state ( );

}

stock::text graphics::texels_palette_file ( const stock::text& root, const stock::text& palette ) {

	return stock::path_is_absolute ( palette ) || root.empty ( ) ? palette : stock::path_join ( root, palette );

}

bool graphics::texels_palette ( const stock::text& root, const stock::text& palette, stock::list < uint32_t >& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	image::picture made;

	out.clear ( );

	if ( !content::mounting_fetch ( texels_palette_file ( root, palette ), "a palette picture", DECODING_FILE_MOST, bytes, why ) || !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, made, why ) ) {

		why = stock::writer ( ).add ( "the palette picture " ).add ( palette ).add ( " cannot be read: " ).add ( why ).take ( );

		return false;

	}

	if ( image::palette_gather ( made, out ) )
		return true;

	why = stock::writer ( ).add ( "the palette picture " ).add ( palette ).add ( " has no opaque pixels or more than " ).number ( PALETTE_COLORS_MOST ).add ( " colors" ).take ( );
	out.clear ( );

	return false;

}

int32_t graphics::texels_palette_row ( texel_state& state, const stock::text& root, const stock::text& palette ) {

	int32_t row = -1;

	if ( palette.empty ( ) )
		return -1;

	stock::text file = texels_palette_file ( root, palette );

	for ( int32_t i = 0; i < state.palettes.count ( ); i++ ) {

		texel_palette& kept = state.palettes [ i ];

		if ( kept.file == file ) {

			kept.used = state.clock;

			return i;

		}

		if ( kept.used != state.clock && ( row < 0 || kept.used < state.palettes [ row ].used ) )
			row = i;

	}

	if ( state.palettes.count ( ) < TEXELS_PALETTES ) {

		row = state.palettes.count ( );
		state.palettes.push ( texel_palette ( ) );

	}

	if ( row < 0 )
		return -1;

	state.palettes [ row ].file = stock::move ( file );
	state.palettes [ row ].used = state.clock;
	texels_palette_fill ( state, row );

	return row;

}

void graphics::texels_palette_fill ( texel_state& state, int32_t row ) {

	texel_palette& kept = state.palettes [ row ];
	stock::list < uint32_t > colors;

	kept.problem = stock::text ( );
	texels_palette ( stock::text ( ), kept.file, colors, kept.problem );
	kept.count = colors.count ( );

	for ( int32_t c = 0; c < PALETTE_COLORS_MOST; c++ ) {

		uint8_t* at = state.palette_pixels.data ( ) + ( row * PALETTE_COLORS_MOST + c ) * 4;
		uint32_t color = c < colors.count ( ) ? colors [ c ] | 0xFF000000u : 0;

		at [ 0 ] = static_cast < uint8_t > ( color >> 16 );
		at [ 1 ] = static_cast < uint8_t > ( color >> 8 );
		at [ 2 ] = static_cast < uint8_t > ( color );
		at [ 3 ] = static_cast < uint8_t > ( color >> 24 );

	}

	state.palettes_changed = true;

}

int32_t graphics::texels_reload ( texel_state& state, const stock::text& path ) {

	stock::text wanted = stock::path_normalize ( path );
	int32_t done = 0;

	for ( int32_t i = 0; i < state.palettes.count ( ); i++ ) {

		if ( !( stock::path_normalize ( state.palettes [ i ].file ) == wanted ) )
			continue;

		texels_palette_fill ( state, i );
		done++;

	}

	return done;

}

graphics::texel_view graphics::texels_view ( const float* view_projection ) {

	stock::matrix4 lens;
	texel_view made;

	stock::bytes_copy ( &lens, view_projection, 64 );

	stock::vector4 side = stock::matrix_row ( lens, 0 );
	stock::vector4 deep = stock::matrix_row ( lens, 2 );
	stock::vector4 away = stock::matrix_row ( lens, 3 );
	stock::vector3 forward = { away.x, away.y, away.z };
	stock::vector3 right = { side.x, side.y, side.z };

	made.forward = stock::length_squared ( forward ) > 0.000001f ? stock::normalize ( forward ) : stock::normalize ( stock::vector3 { -deep.x, -deep.y, -deep.z } );
	made.right = stock::normalize ( right - made.forward * stock::dot ( right, made.forward ) );
	made.up = stock::cross ( made.right, made.forward );

	return made;

}

bool graphics::texels_reach ( const mesh_drawer& drawer, const texel_view& seen, const mesh_item& item, texel_reach& out ) {

	const stock::vector3 axes [ 3 ] = { seen.right, seen.up, seen.forward };
	int32_t slot = item.file.empty ( ) ? -1 : modeling_find ( drawer, item.file );
	stock::list < models::model_box > solid_boxes;
	stock::list < stock::matrix4 > poses;
	stock::matrix4 model;

	if ( slot < 0 && !item.file.empty ( ) )
		return false;

	stock::bytes_copy ( &model, item.model, 64 );
	model.columns [ 3 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	if ( slot >= 0 ) {

		const mesh_model_slot& file = drawer.files [ slot ];
		stock::list < stock::matrix4 > deltas;

		modeling_pose ( file, item, deltas );
		models::boxes_pose ( file.boxes, file.nodes, file.skins, deltas, poses );

	} else {

		models::model_box whole;

		whole.low = { -0.5f, -0.5f, -0.5f };
		whole.high = { 0.5f, 0.5f, 0.5f };
		solid_boxes.push ( whole );
		poses.push ( stock::matrix4 ( ) );

	}

	const stock::list < models::model_box >& boxes = slot >= 0 ? drawer.files [ slot ].boxes : solid_boxes;

	for ( int32_t b = 0; b < boxes.count ( ); b++ ) {

		stock::matrix4 whole = model * poses [ b ];
		stock::vector3 half = ( boxes [ b ].high - boxes [ b ].low ) * 0.5f;
		stock::vector3 middle = stock::transform_point ( whole, ( boxes [ b ].high + boxes [ b ].low ) * 0.5f );
		stock::vector3 x = stock::transform_vector ( whole, { half.x, 0.0f, 0.0f } );
		stock::vector3 y = stock::transform_vector ( whole, { 0.0f, half.y, 0.0f } );
		stock::vector3 z = stock::transform_vector ( whole, { 0.0f, 0.0f, half.z } );

		for ( int32_t a = 0; a < 3; a++ ) {

			float at = stock::dot ( middle, axes [ a ] );
			float wide = stock::abs ( stock::dot ( x, axes [ a ] ) ) + stock::abs ( stock::dot ( y, axes [ a ] ) ) + stock::abs ( stock::dot ( z, axes [ a ] ) );

			out.low [ a ] = b == 0 ? at - wide : stock::min ( out.low [ a ], at - wide );
			out.high [ a ] = b == 0 ? at + wide : stock::max ( out.high [ a ], at + wide );

		}

	}

	return !boxes.empty ( );

}

bool graphics::texels_shown ( const float* view_projection, const texel_view& seen, const mesh_item& item, const texel_reach& reach ) {

	stock::matrix4 lens;
	stock::vector3 middle = { item.model [ 12 ], item.model [ 13 ], item.model [ 14 ] };
	stock::vector3 half = { ( reach.high [ 0 ] - reach.low [ 0 ] ) * 0.5f, ( reach.high [ 1 ] - reach.low [ 1 ] ) * 0.5f, ( reach.high [ 2 ] - reach.low [ 2 ] ) * 0.5f };
	float around = stock::length ( half );

	middle = middle + seen.right * ( reach.low [ 0 ] + half.x ) + seen.up * ( reach.low [ 1 ] + half.y ) + seen.forward * ( reach.low [ 2 ] + half.z );
	stock::bytes_copy ( &lens, view_projection, 64 );

	stock::vector4 last = stock::matrix_row ( lens, 3 );

	for ( int32_t side = 0; side < 4; side++ ) {

		stock::vector4 row = stock::matrix_row ( lens, side / 2 );
		stock::vector4 plane = side % 2 == 0 ? last + row : last - row;
		stock::vector3 facing = { plane.x, plane.y, plane.z };

		if ( stock::dot ( facing, middle ) + plane.w < -around * stock::length ( facing ) )
			return false;

	}

	return true;

}

void graphics::texels_cells ( texel_state& state, const mesh_drawer& drawer, const float* view_projection, const stock::list < mesh_item >& items, const stock::list < texel_look >& looks ) {

	texel_view seen = texels_view ( view_projection );
	int32_t x = 0;
	int32_t y = 0;
	int32_t tallest = 0;

	state.cells.clear ( );
	state.plain.clear ( );

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		if ( items [ i ].look < 0 )
			continue;

		texel_reach reach;
		texel_cell cell;
		float pixels = looks [ items [ i ].look ].pixels;

		if ( !texels_reach ( drawer, seen, items [ i ], reach ) || !texels_shown ( view_projection, seen, items [ i ], reach ) )
			continue;

		float wide = ( reach.high [ 0 ] - reach.low [ 0 ] ) * pixels + 4.0f;
		float high = ( reach.high [ 1 ] - reach.low [ 1 ] ) * pixels + 4.0f;

		if ( !( wide > 4.0f && high > 4.0f && wide <= TEXELS_SHEET && high <= TEXELS_SHEET ) ) {

			state.plain.push ( items [ i ] );
			state.plain [ state.plain.count ( ) - 1 ].look = -1;

			continue;

		}

		cell.item = i;
		cell.left = stock::floor_to_int32 ( reach.low [ 0 ] * pixels ) - 1;
		cell.bottom = stock::floor_to_int32 ( reach.low [ 1 ] * pixels ) - 1;
		cell.width = stock::floor_to_int32 ( reach.high [ 0 ] * pixels ) + 2 - cell.left;
		cell.height = stock::floor_to_int32 ( reach.high [ 1 ] * pixels ) + 2 - cell.bottom;
		cell.near = reach.low [ 2 ] - TEXELS_NEAR;
		cell.far = reach.high [ 2 ] + TEXELS_NEAR;

		if ( x + cell.width > TEXELS_SHEET ) {

			x = 0;
			y += tallest;
			tallest = 0;

		}

		if ( y + cell.height > TEXELS_SHEET ) {

			state.plain.push ( items [ i ] );
			state.plain [ state.plain.count ( ) - 1 ].look = -1;

			continue;

		}

		cell.palette = texels_palette_row ( state, drawer.content_root, looks [ items [ i ].look ].palette );
		cell.x = x;
		cell.y = y;
		x += cell.width;
		tallest = stock::max ( tallest, cell.height );
		state.cells.push ( cell );

	}

}

void graphics::texels_matrix ( const texel_view& seen, const mesh_item& item, float pixels, const texel_cell& cell, float* out ) {

	stock::vector3 anchor = { item.model [ 12 ], item.model [ 13 ], item.model [ 14 ] };
	stock::vector3 from = anchor + seen.forward * ( cell.near - TEXELS_NEAR );
	float step = 1.0f / pixels;
	stock::matrix4 lens = stock::orthographic ( static_cast < float > ( cell.left ) * step, static_cast < float > ( cell.left + cell.width ) * step, static_cast < float > ( cell.bottom ) * step, static_cast < float > ( cell.bottom + cell.height ) * step, TEXELS_NEAR, cell.far - cell.near + TEXELS_NEAR );
	stock::matrix4 both = lens * stock::look_at ( from, from + seen.forward, seen.up );

	stock::bytes_copy ( out, &both, 64 );

}

void graphics::texels_snap ( const float* view_projection, const double* origin, stock::list < mesh_item >& items, const stock::list < texel_look >& looks ) {

	if ( looks.empty ( ) )
		return;

	texel_view seen = texels_view ( view_projection );
	const stock::vector3 axes [ 2 ] = { seen.right, seen.up };

	for ( mesh_item& one : items ) {

		float pixels = one.look >= 0 ? looks [ one.look ].pixels : 0.0f;

		if ( !( pixels > 0.0f ) )
			continue;

		float* place = one.model + 12;
		stock::vector3 moved = { place [ 0 ], place [ 1 ], place [ 2 ] };

		for ( const stock::vector3& axis : axes ) {

			double at = ( ( origin [ 0 ] + place [ 0 ] ) * axis.x + ( origin [ 1 ] + place [ 1 ] ) * axis.y + ( origin [ 2 ] + place [ 2 ] ) * axis.z ) * pixels;

			moved = moved + axis * static_cast < float > ( ( stock::round ( at ) - at ) / pixels );

		}

		stock::bytes_copy ( place, &moved, 12 );

	}

}

bool graphics::texels_pass ( texel_state& state, mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, const mesh_light& light, const stock::list < mesh_item >& items, const stock::list < texel_look >& looks ) {

	tools::mark_scope marked ( "texels", tools::mark_group::PASS );

	if ( !texels_begin ( state, drawer.on ) )
		return false;

	state.clock++;
	texels_cells ( state, drawer, view_projection, items, looks );

	if ( state.cells.empty ( ) )
		return true;

	if ( state.palettes_changed && !gpu::upload_to_texture ( list, state.palette_rows, 0, 0, state.palette_pixels.data ( ), PALETTE_COLORS_MOST * 4 ) )
		return false;

	state.palettes_changed = false;

	texel_view seen = texels_view ( view_projection );
	bool straight = stock::abs ( view_projection [ 3 ] ) + stock::abs ( view_projection [ 7 ] ) + stock::abs ( view_projection [ 11 ] ) < TEXELS_WIDENING_LEAST;
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, state.color );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, state.depth );
	pass.depth.clear.depth = 0.0f;
	pass.width = TEXELS_SHEET;
	pass.height = TEXELS_SHEET;
	pass.name = "texels";

	bool fine = gpu::pass_begin ( list, pass );

	for ( const texel_cell& cell : state.cells ) {

		mesh_item one = items [ cell.item ];
		const float* anchor = one.model + 12;
		stock::vector3 from = straight ? stock::vector3 { anchor [ 0 ], anchor [ 1 ], anchor [ 2 ] } - seen.forward * TEXELS_EYE_BEHIND : stock::vector3 { eye [ 0 ], eye [ 1 ], eye [ 2 ] };
		float matrix [ 16 ] = { };

		if ( !fine )
			break;

		texels_matrix ( seen, one, looks [ one.look ].pixels, cell, matrix );
		one.look = -1;
		gpu::viewport_set ( list, static_cast < float > ( cell.x ), static_cast < float > ( cell.y ), static_cast < float > ( cell.width ), static_cast < float > ( cell.height ) );
		gpu::scissor_set ( list, cell.x, cell.y, cell.width, cell.height );
		fine = meshes_bodies_draw ( drawer, list, matrix, &from.x, static_cast < float > ( cell.height ), light, nullptr, &one, 1 );

	}

	gpu::pass_end ( list );

	return fine;

}

bool graphics::texels_draw ( texel_state& state, mesh_drawer& drawer, gpu::commands list, texel_part part, const float* view_projection, const float* eye, const mesh_item* items, const texel_look* looks ) {

	if ( state.cells.empty ( ) )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( state.cells.count ( ) ) * TEXELS_INSTANCE_BYTES, offset );
	texel_view seen = texels_view ( view_projection );
	const solid_range& card = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( solid::CARD ) ];
	float constants [ TEXELS_DRAW_DATA / 4 ] = { };

	if ( !into )
		return false;

	for ( int32_t k = 0; k < state.cells.count ( ); k++ ) {

		const texel_cell& cell = state.cells [ k ];
		const texel_look& look = looks [ items [ cell.item ].look ];
		float step = 1.0f / look.pixels;
		bool held = cell.palette >= 0 && state.palettes [ cell.palette ].count > 0;
		stock::vector3 across = seen.right * ( static_cast < float > ( cell.width ) * step );
		stock::vector3 up = seen.up * ( static_cast < float > ( cell.height ) * step );
		const float* anchor = items [ cell.item ].model + 12;
		stock::vector3 place = stock::vector3 { anchor [ 0 ], anchor [ 1 ], anchor [ 2 ] } + seen.right * ( ( static_cast < float > ( cell.left ) + static_cast < float > ( cell.width ) * 0.5f ) * step ) + seen.up * ( ( static_cast < float > ( cell.bottom ) + static_cast < float > ( cell.height ) * 0.5f ) * step );
		float rows [ TEXELS_INSTANCE_ROWS ] [ 4 ] = {
			{ across.x, across.y, across.z, cell.near },
			{ up.x, up.y, up.z, cell.far },
			{ seen.forward.x, seen.forward.y, seen.forward.z, 0.0f },
			{ place.x, place.y, place.z, 1.0f },
			{ look.outline [ 0 ], look.outline [ 1 ], look.outline [ 2 ], look.outline [ 3 ] },
			{ static_cast < float > ( cell.x ), static_cast < float > ( cell.y ), static_cast < float > ( cell.width ), static_cast < float > ( cell.height ) },
			{ static_cast < float > ( held ? TEXELS_MARK + 1 + cell.palette : TEXELS_MARK ), 0.0f, 0.0f, 0.0f }
		};

		stock::bytes_copy ( into + static_cast < int64_t > ( k ) * TEXELS_INSTANCE_BYTES, rows, TEXELS_INSTANCE_BYTES );

	}

	stock::bytes_copy ( constants, view_projection, 64 );
	stock::bytes_copy ( constants + 16, eye, 12 );
	constants [ 19 ] = part == texel_part::MARKS ? 1.0f : 0.0f;
	drawer.draws++;

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, part == texel_part::MARKS ? state.marks : state.cards, drawer.samples ) ) && gpu::draw_data ( list, constants, TEXELS_DRAW_DATA ) && gpu::bind_set_use ( list, 2, state.pictures ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true ) && gpu::draw_indexed ( list, card.index_count, state.cells.count ( ), card.first_index );

}