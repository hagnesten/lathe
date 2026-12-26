#include "graphics/glazes/glazes.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/layering/layering.h"
#include "graphics/materials/materials.h"
#include "graphics/packs/packs.h"
#include "image/png/png.h"
#include "image/resize/resize.h"
#include "image/transfer/transfer.h"
#include "shade/processor/run/run.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::glazes_source =
	"struct glaze_point {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 normal;\n"
	"\tfloat3 tangent;\n"
	"\tfloat3 toward;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"struct glaze_answer {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat4 glow : target1;\n"
	"\tfloat4 facing : target2;\n"
	"}\n"
	"\n"
	"pixel glaze_answer glaze_pixel ( glaze_point from ) {\n"
	"\tsurface_place at;\n"
	"\tsurface made;\n"
	"\tglaze_answer out;\n"
	"\tfloat2 uv = from.uv * mesh_material.tiling.xy + mesh_material.tiling.zw;\n"
	"\tfloat4 worn = look_finish ( uv, 0.0 );\n"
	"\tfloat3 bump = look_bumps ( uv, 0.0 ).xyz * 2.0 - 1.0;\n"
	"\tat.world = from.normal * 0.5;\n"
	"\tat.normal = from.normal;\n"
	"\tat.toward_eye = from.toward;\n"
	"\tat.uv = uv;\n"
	"\tat.time = 0.0;\n"
	"\tat.own = float4 ( 0.0 );\n"
	"\tat.tint = float4 ( 1.0 );\n"
	"\tat.below = 0.0;\n"
	"\tat.quality = 2.0;\n"
	"\tmade.color = mesh_material.color * look_color ( uv, 0.0 );\n"
	"\tmade.bump = bump * float3 ( mesh_material.surface.zz, 1.0 );\n"
	"\tmade.metal = mesh_material.surface.x * worn.b;\n"
	"\tmade.rough = mesh_material.surface.y * worn.g;\n"
	"\tmade.glow = mesh_material.glow.rgb * look_glow ( uv, 0.0 ).rgb;\n"
	"\tmade.shade = lerp ( 1.0, look_shade ( uv, 0.0 ).r, mesh_material.glow.w );\n"
	"\tmade.coat = mesh_material.coat.x;\n"
	"\tmade.coat_rough = mesh_material.coat.y;\n"
	"\tmade.stretch = mesh_material.coat.z;\n"
	"\tmade.stretch_turn = mesh_material.coat.w;\n"
	"\tmade.cloth = mesh_material.cloth.rgb;\n"
	"\tmade.cloth_rough = mesh_material.cloth.w;\n"
	"\tmade.through = mesh_material.through.rgb;\n"
	"\tmade.soft_spread = max ( mesh_material.through.w, 0.0 );\n"
	"\tmade.soft = mesh_material.soft.rgb;\n"
	"\tmade.soft_depth = mesh_material.soft.w;\n"
	"\tmade.glass = mesh_material.glass.x;\n"
	"\tmade.bend = mesh_material.glass.y;\n"
	"\tmade.thick = mesh_material.glass.z;\n"
	"\tmade.hair = mesh_material.strand.x;\n"
	"\tmade.hair_lift = mesh_material.strand.y;\n"
	"\tmade.strand = float3 ( 0.0 );\n"
	"\tmade = layers_add ( made, from.uv, float4 ( 1.0 ) );\n"
	"\tmade = paint ( made, at );\n"
	"\tout.color = float4 ( made.color.rgb * made.shade, made.color.a );\n"
	"\tout.glow = float4 ( made.glow, made.metal );\n"
	"\tout.facing = float4 ( from.tangent * made.bump.x + cross ( from.normal, from.tangent ) * made.bump.y + from.normal * made.bump.z, made.rough );\n"
	"\treturn out;\n"
	"}\n";

bool graphics::glazes_wanted ( const models::material& look ) {

	return !look.code.empty ( ) || models::material_layered ( look );

}

bool graphics::glazes_open ( const stock::text& root, const stock::text& relative, glaze& out, stock::list < stock::text >& uses ) {

	const char* const names [ GLAZES_INPUTS ] = { "normal", "tangent", "toward", "uv" };
	stock::list < stock::text > files;
	stock::text why;

	if ( !models::material_load ( root, relative, out.look, files, why ) || !glazes_wanted ( out.look ) )
		return false;

	paint_ask ask = paints_ask ( out.look );

	ask.shading = stock::text ( );

	bool made = paints_compile ( root, ask, paint_use::GLAZE, out.program );

	for ( const stock::text& file : out.program.files )
		files.push ( file );

	for ( const stock::text& file : files )
		uses.push ( stock::path_normalize ( file ) );

	if ( !made || !shade::processor_load ( out.program.made.words.data ( ), out.program.made.words.count ( ), out.module, why ) )
		return false;

	for ( const shade::stage_value& one : out.program.made.reflect.inputs )
		for ( int32_t i = 0; i < GLAZES_INPUTS; i++ )
			if ( one.name.ends ( names [ i ] ) && one.location < PROCESSOR_LOCATIONS )
				out.inputs [ i ] = one.location;

	glazes_bind ( root, out, uses );

	return shade::processor_prepare ( out.run, out.module, out.bound );

}

stock::text graphics::glazes_file ( const glaze& of, const stock::text& name, bool& shown ) {

	for ( const paint_picture& one : of.program.pictures ) {

		if ( !( one.name == name ) )
			continue;

		shown = one.shown;

		return paints_picture ( of.look, one );

	}

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		if ( !( name == stock::writer ( ).add ( "mesh_" ).add ( layering_picture_names [ p ] ).get ( ) ) )
			continue;

		shown = materials_shows ( p );

		return of.look.pictures [ p ];

	}

	for ( int32_t i = 0; i < LAYERING_PICTURES; i++ ) {

		int32_t layer = i / MESH_MATERIAL_PICTURES;
		int32_t p = i % MESH_MATERIAL_PICTURES;

		if ( !( name == layering_binding ( i ) ) )
			continue;

		if ( i == LAYERING_PICTURES - 1 )
			return of.look.pictures [ MATERIAL_MASK ];

		shown = materials_shows ( p );

		return layer < of.look.over.count ( ) ? of.look.over [ layer ].pictures [ p ] : stock::text ( );

	}

	return stock::text ( );

}

void graphics::glazes_load ( const stock::text& root, const stock::text& file, glaze_picture& out, stock::list < stock::text >& uses ) {

	stock::list < uint8_t > bytes;
	image::picture whole;
	stock::text why;

	if ( file.empty ( ) )
		return;

	stock::text path = stock::path_normalize ( stock::path_join ( root, file ) );

	uses.push ( path );

	if ( !content::mounting_fits ( path, GLIMPSES_FILE_MOST, "a file drawn small", why ) || content::mounting_load ( path, bytes, &why ) != os::file_error::NONE || !packs_open ( bytes, out.shown, whole ) || whole.empty ( ) )
		return;

	int32_t width = whole.width;
	int32_t height = whole.height;

	while ( stock::max ( width, height ) > GLAZES_PICTURE_SIDE ) {

		width = stock::max ( width / 2, 1 );
		height = stock::max ( height / 2, 1 );

	}

	image::picture& first = out.levels.emplace ( );

	if ( width == whole.width )
		first = stock::move ( whole );
	else if ( !image::resize ( whole, width, height, image::filter::BOX, first ) )
		out.levels.clear ( );

	while ( !out.levels.empty ( ) && ( width > 1 || height > 1 ) ) {

		image::picture next;

		width = stock::max ( width / 2, 1 );
		height = stock::max ( height / 2, 1 );

		if ( !image::resize ( out.levels.back ( ), width, height, image::filter::BOX, next ) )
			return;

		out.levels.push ( stock::move ( next ) );

	}

}

void graphics::glazes_buffer ( const glaze& of, const shade::resource& one, stock::list < uint8_t >& out ) {

	out.fill ( stock::max ( one.size, GLAZES_BLANK_BYTES ), 0 );

	if ( one.name == "mesh_material" ) {

		material_values values;

		materials_values ( of.look, values );
		stock::bytes_copy ( out.data ( ), &values, sizeof ( values ) );

	} else if ( one.name == "mesh_over" ) {

		layering_values values;

		layering_values_of ( of.look, values );
		stock::bytes_copy ( out.data ( ), &values, sizeof ( values ) );

	} else if ( one.kind == shade::resource_kind::UNIFORM && one.binding == of.program.value_binding && !one.name.starts ( "mesh_" ) ) {

		stock::list < uint8_t > values;

		paints_values ( of.program, of.look, values );
		stock::bytes_copy ( out.data ( ), values.data ( ), stock::min ( values.count ( ), out.count ( ) ) );

	}

}

void graphics::glazes_bind ( const stock::text& root, glaze& of, stock::list < stock::text >& uses ) {

	const stock::list < shade::resource >& all = of.program.made.reflect.resources;

	of.pictures.resize ( all.count ( ) );
	of.buffers.resize ( all.count ( ) );

	for ( int32_t i = 0; i < all.count ( ); i++ ) {

		const shade::resource& one = all [ i ];

		if ( !one.used )
			continue;

		if ( one.kind == shade::resource_kind::UNIFORM || one.kind == shade::resource_kind::BUFFER ) {

			glazes_buffer ( of, one, of.buffers [ i ] );
			of.bound.buffers.push ( shade::processor_buffer { one.set, one.binding, of.buffers [ i ].data ( ), of.buffers [ i ].count ( ) } );

		} else if ( one.kind == shade::resource_kind::SAMPLER || one.kind == shade::resource_kind::SAMPLER_COMPARE ) {

			shade::processor_filter filter;

			filter.set = one.set;
			filter.binding = one.binding;
			filter.comparing = one.kind == shade::resource_kind::SAMPLER_COMPARE;

			for ( int32_t& way : filter.address )
				way = static_cast < int32_t > ( of.look.edges == models::material_edges::CLAMP ? gpu::address::CLAMP : gpu::address::REPEAT );

			of.bound.filters.push ( filter );

		} else if ( one.kind == shade::resource_kind::TEXTURE ) {

			glaze_picture& picture = of.pictures [ i ];
			shade::processor_picture bound;
			stock::text file = glazes_file ( of, one.name, picture.shown );

			glazes_load ( root, file, picture, uses );
			bound.set = one.set;
			bound.binding = one.binding;
			bound.context = &picture;
			bound.read = glazes_read;

			if ( !picture.levels.empty ( ) ) {

				bound.width = picture.levels [ 0 ].width;
				bound.height = picture.levels [ 0 ].height;
				bound.mips = picture.levels.count ( );

			} else if ( one.name.ends ( "_bumps" ) && one.name.starts ( "mesh_" ) ) {

				bound.context = nullptr;

			}

			of.bound.pictures.push ( bound );

		} else if ( one.kind == shade::resource_kind::DRAW_CONSTANTS ) {

			glazes_buffer ( of, one, of.buffers [ i ] );
			of.bound.draw_data = of.buffers [ i ].data ( );
			of.bound.draw_data_size = of.buffers [ i ].count ( );

		}

	}

}

void graphics::glazes_read ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel ) {

	const float level [ 4 ] = { 0.5f, 0.5f, 1.0f, 1.0f };
	const glaze_picture* from = static_cast < const glaze_picture* > ( context );

	for ( int32_t k = 0; k < 4; k++ )
		texel [ k ] = stock::float_bits ( from ? 1.0f : level [ k ] );

	if ( !from || mip < 0 || mip >= from->levels.count ( ) || z != 0 || layer != 0 )
		return;

	const image::picture& seen = from->levels [ mip ];

	if ( x < 0 || y < 0 || x >= seen.width || y >= seen.height )
		return;

	const uint8_t* at = seen.pixels + ( y * seen.width + x ) * 4;

	for ( int32_t k = 0; k < 4; k++ )
		texel [ k ] = stock::float_bits ( from->shown && k < 3 ? image::transfer_now.linear [ at [ k ] ] : static_cast < float > ( at [ k ] ) / 255.0f );

}

bool graphics::glazes_quad ( glaze& of, const glaze_spot* spots, glaze_answer* out ) {

	shade::processor_stage_values lanes [ PROCESSOR_LANES ];

	for ( int32_t l = 0; l < PROCESSOR_LANES; l++ ) {

		const glaze_spot& one = spots [ l ];
		const stock::vector3* const ways [ 3 ] = { &one.normal, &one.tangent, &one.toward };

		lanes [ l ].helper = !one.there;
		lanes [ l ].position [ 3 ] = 1.0f;

		for ( int32_t i = 0; i < GLAZES_INPUTS; i++ ) {

			if ( of.inputs [ i ] < 0 )
				continue;

			uint32_t* into = lanes [ l ].locations [ of.inputs [ i ] ];
			const float values [ 3 ] = { i < 3 ? ways [ i ]->x : one.uv [ 0 ], i < 3 ? ways [ i ]->y : one.uv [ 1 ], i < 3 ? ways [ i ]->z : 0.0f };

			for ( int32_t k = 0; k < 3; k++ )
				into [ k ] = stock::float_bits ( values [ k ] );

		}

	}

	of.run.steps_most = GLAZES_QUAD_STEPS_MOST;

	if ( of.steps > GLAZES_STEPS_MOST || !shade::processor_invoke ( of.run, lanes, PROCESSOR_LANES ) )
		return false;

	of.steps += of.run.steps;

	for ( int32_t l = 0; l < PROCESSOR_LANES; l++ ) {

		float* const into [ GLAZES_ANSWERS ] = { out [ l ].color, out [ l ].glow, out [ l ].facing };

		out [ l ].there = spots [ l ].there && !lanes [ l ].killed;

		for ( int32_t i = 0; i < GLAZES_ANSWERS; i++ ) {

			for ( int32_t k = 0; k < 4; k++ ) {

				float value = stock::float_from_bits ( lanes [ l ].locations [ i ] [ k ] );

				into [ i ] [ k ] = stock::is_finite ( value ) ? value : 0.0f;

			}

		}

	}

	return true;

}

graphics::glaze_spot graphics::glazes_spot ( float x, float y, const stock::vector3& toward ) {

	const stock::vector3 right = stock::normalize ( stock::cross ( stock::vector3 { 0.0f, 1.0f, 0.0f }, toward ) );
	const stock::vector3 up = stock::cross ( toward, right );
	float reach = x * x + y * y;
	glaze_spot out;

	out.there = reach <= 1.0f;

	if ( !out.there ) {

		float scale = 0.9999f / stock::sqrt ( reach );

		x *= scale;
		y *= scale;
		reach = x * x + y * y;

	}

	out.normal = right * x + up * y + toward * stock::sqrt ( stock::max ( 1.0f - reach, 0.0f ) );
	out.toward = toward;

	float middle = stock::atan2 ( toward.x, toward.z );
	float turned = stock::atan2 ( stock::dot ( out.normal, right ), out.normal.x * stock::sin ( middle ) + out.normal.z * stock::cos ( middle ) );
	float across = middle + turned;

	out.tangent = stock::vector3 { stock::cos ( across ), 0.0f, -stock::sin ( across ) };
	out.uv [ 0 ] = across / stock::tau_float * 2.0f;
	out.uv [ 1 ] = stock::acos ( stock::clamp ( out.normal.y, -1.0f, 1.0f ) ) / stock::pi_float;

	return out;

}

bool graphics::glazes_ball ( glaze& of, int32_t side, image::picture& out ) {

	glimpse_sheet sheet;
	models::model_part part;
	glimpse_look look;
	float depth = 0.0f;
	int32_t fine = side * GLIMPSES_FINER;

	if ( side <= 0 )
		return false;

	sheet.side = fine;
	sheet.colors.fill ( fine * fine * 4, 0.0f );
	look.part = &part;

	const stock::vector3 toward = stock::normalize ( sheet.toward );

	for ( int32_t y = 0; y < fine; y += 2 ) {

		for ( int32_t x = 0; x < fine; x += 2 ) {

			glaze_spot spots [ PROCESSOR_LANES ];
			glaze_answer made [ PROCESSOR_LANES ];
			bool any = false;

			for ( int32_t l = 0; l < PROCESSOR_LANES; l++ ) {

				float px = ( static_cast < float > ( x + ( l & 1 ) ) + 0.5f ) / static_cast < float > ( fine ) * 2.0f - 1.0f;
				float py = 1.0f - ( static_cast < float > ( y + ( l >> 1 ) ) + 0.5f ) / static_cast < float > ( fine ) * 2.0f;

				spots [ l ] = glazes_spot ( px / GLIMPSES_EDGE, py / GLIMPSES_EDGE, toward );
				any = any || spots [ l ].there;

			}

			if ( !any )
				continue;

			if ( !glazes_quad ( of, spots, made ) )
				return false;

			for ( int32_t l = 0; l < PROCESSOR_LANES; l++ ) {

				const glaze_answer& one = made [ l ];
				vista_corner here;

				if ( !one.there || ( of.look.cutout > 0.0f && one.color [ 3 ] < of.look.cutout ) )
					continue;

				here.normal = stock::vector3 { one.facing [ 0 ], one.facing [ 1 ], one.facing [ 2 ] };
				here.tint = stock::vector4 { one.color [ 0 ], one.color [ 1 ], one.color [ 2 ], 1.0f };
				part.color [ 3 ] = of.look.blend == models::material_blend::SOLID || of.look.cutout > 0.0f ? 1.0f : one.color [ 3 ];
				part.rough = one.facing [ 3 ];
				part.metal = stock::clamp ( one.glow [ 3 ], 0.0f, 1.0f );
				stock::bytes_copy ( part.glow, one.glow, 12 );
				glimpses_pixel ( here, look, sheet, sheet.colors.data ( ) + ( ( y + ( l >> 1 ) ) * fine + x + ( l & 1 ) ) * 4, depth );

			}

		}

	}

	return glimpses_settle ( sheet, side, out );

}

bool graphics::glazes_flat ( glaze& of, int32_t side, image::picture& color, image::picture& glow, bool& glows ) {

	glows = false;

	if ( side <= 0 || side % 2 != 0 || !color.create ( side, side, image::layout::RGBA8 ) || !glow.create ( side, side, image::layout::RGBA8 ) )
		return false;

	for ( int32_t y = 0; y < side; y += 2 ) {

		for ( int32_t x = 0; x < side; x += 2 ) {

			glaze_spot spots [ PROCESSOR_LANES ];
			glaze_answer made [ PROCESSOR_LANES ];

			for ( int32_t l = 0; l < PROCESSOR_LANES; l++ ) {

				glaze_spot& one = spots [ l ];

				one.there = true;
				one.uv [ 0 ] = ( static_cast < float > ( x + ( l & 1 ) ) + 0.5f ) / static_cast < float > ( side );
				one.uv [ 1 ] = ( static_cast < float > ( y + ( l >> 1 ) ) + 0.5f ) / static_cast < float > ( side );
				one.toward = stock::vector3 { 0.0f, 0.0f, 1.0f };
				one.tangent = stock::vector3 { 1.0f, 0.0f, 0.0f };
				one.normal = one.toward;

			}

			if ( !glazes_quad ( of, spots, made ) )
				return false;

			for ( int32_t l = 0; l < PROCESSOR_LANES; l++ ) {

				int32_t at = ( ( y + ( l >> 1 ) ) * side + x + ( l & 1 ) ) * 4;

				for ( int32_t k = 0; k < 3; k++ ) {

					color.pixels [ at + k ] = image::srgb8_from_linear ( stock::clamp ( made [ l ].color [ k ], 0.0f, 1.0f ) );
					glow.pixels [ at + k ] = image::srgb8_from_linear ( stock::clamp ( made [ l ].glow [ k ], 0.0f, 1.0f ) );
					glows = glows || glow.pixels [ at + k ] > 0;

				}

				color.pixels [ at + 3 ] = made [ l ].there ? image::unit_to_8 ( stock::clamp ( made [ l ].color [ 3 ], 0.0f, 1.0f ) ) : 0;
				glow.pixels [ at + 3 ] = 255;

			}

		}

	}

	return true;

}

bool graphics::glazes_draw ( const stock::text& path, int32_t side, image::picture& out, stock::list < stock::text >& uses ) {

	stock::text root;
	stock::text relative;
	glaze made;

	glimpses_rooted ( path, root, relative );

	if ( !glazes_open ( root, relative, made, uses ) )
		return false;

	int32_t fit = glazes_fit ( made, side );
	image::picture small;

	if ( fit == side )
		return glazes_ball ( made, side, out );

	return fit > 0 && glazes_ball ( made, fit, small ) && image::resize ( small, side, side, image::filter::BILINEAR, out );

}

int32_t graphics::glazes_fit ( glaze& of, int32_t side ) {

	const stock::vector3 toward = stock::normalize ( stock::vector3 VISTAS_TOWARD );
	glaze_spot spots [ PROCESSOR_LANES ];
	glaze_answer made [ PROCESSOR_LANES ];
	int64_t most = 1;

	for ( int32_t i = 0; i < GLAZES_TRIES; i++ ) {

		float x = static_cast < float > ( i % 3 - 1 ) * 0.5f;
		float y = static_cast < float > ( i / 3 - 1 ) * 0.5f;

		for ( int32_t l = 0; l < PROCESSOR_LANES; l++ )
			spots [ l ] = glazes_spot ( x + static_cast < float > ( l & 1 ) * 0.01f, y - static_cast < float > ( l >> 1 ) * 0.01f, toward );

		if ( !glazes_quad ( of, spots, made ) )
			return 0;

		most = stock::max ( most, of.run.steps );

	}

	while ( side > GLAZES_SIDE_LEAST && most * side * side * GLIMPSES_FINER * GLIMPSES_FINER / PROCESSOR_LANES > GLAZES_STEPS_MOST / 2 )
		side /= 2;

	return side;

}

bool graphics::glazes_dress ( const stock::text& root, const stock::text& relative, models::model& out, models::model_part& part, float* placing ) {

	stock::list < stock::text > uses;
	image::picture drawn [ 2 ];
	models::model_image files [ 2 ];
	bool glows = false;
	glaze made;

	if ( !glazes_open ( root, relative, made, uses ) || !glazes_flat ( made, glazes_fit ( made, GLAZES_FLAT_SIDE ), drawn [ 0 ], drawn [ 1 ], glows ) )
		return false;

	for ( int32_t i = 0; i < 2; i++ )
		if ( !image::png_write ( drawn [ i ], files [ i ].bytes ) )
			return false;

	part.image = out.images.count ( );
	out.images.push ( stock::move ( files [ 0 ] ) );
	part.glow_image = glows ? out.images.count ( ) : -1;

	if ( glows )
		out.images.push ( stock::move ( files [ 1 ] ) );

	for ( int32_t k = 0; k < 3; k++ ) {

		part.color [ k ] = 1.0f;
		part.glow [ k ] = glows ? 1.0f : 0.0f;

	}

	for ( int32_t k = 0; k < 4; k++ )
		placing [ k ] = k < 2 ? 1.0f : 0.0f;

	return true;

}