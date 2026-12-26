#include "graphics/silvers/silvers.h"
#include "graphics/behind/behind.h"
#include "graphics/canvas/canvas.h"
#include "graphics/resolving/resolving.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

bool graphics::silvers_make ( behind_drawer& by, gpu::texture light, int32_t width, int32_t height, int32_t room, silver_picture& out ) {

	gpu::texture_desc desc = *gpu::texture_about ( by.on, light );
	gpu::bind_item items [ 2 ];

	desc.kind = gpu::texture_kind::FLAT_ARRAY;
	desc.layers = room;
	desc.mips = 1;

	while ( desc.mips < SILVERS_MIPS && stock::min ( width, height ) >> desc.mips > 1 )
		desc.mips++;

	desc.name = "flat mirrors";
	out.picture = gpu::texture_make ( by.on, desc );
	out.mips = desc.mips;
	out.width = width;
	out.height = height;
	out.room = room;
	items [ 0 ].slot = by.binding;
	items [ 0 ].picture = gpu::texture_view ( by.on, light );
	items [ 1 ].slot = by.filter_binding;
	items [ 1 ].filter = by.filter;
	out.light = gpu::bind_set_make ( by.on, by.layouts [ 2 ], items, 2 );

	bool fine = out.picture.value && out.light.value;

	for ( int32_t i = 0; fine && i < room * out.mips; i++ ) {

		gpu::view_desc level;

		level.of = out.picture;
		level.first_layer = i / out.mips;
		level.layers = 1;
		level.first_mip = i % out.mips;
		level.mips = 1;
		out.levels [ i ] = gpu::view_make ( by.on, level );
		items [ 0 ].picture = out.levels [ i ];
		out.sources [ i ] = gpu::bind_set_make ( by.on, by.layouts [ 2 ], items, 2 );
		fine = out.levels [ i ].value && out.sources [ i ].value;

	}

	if ( !fine )
		silvers_drop ( by.on, out );

	return fine;

}

void graphics::silvers_drop ( gpu::device on, silver_picture& which ) {

	for ( gpu::bind_set one : which.sources )
		gpu::bind_set_destroy ( on, one );

	for ( gpu::view one : which.levels )
		gpu::view_destroy ( on, one );

	gpu::bind_set_destroy ( on, which.light );
	gpu::texture_destroy ( on, which.picture );
	which = silver_picture ( );

}

bool graphics::silvers_box ( const silver_item& of, const float* view_projection, float* out ) {

	const float sides [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
	stock::matrix4 seen;
	stock::vector4 corners [ 4 ];
	bool any = false;

	stock::bytes_copy ( &seen, view_projection, 64 );

	for ( int32_t i = 0; i < 4; i++ ) {

		float place [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			place [ c ] = of.place [ c ] + of.ways [ c ] * of.half [ 0 ] * sides [ i ] [ 0 ] + of.ways [ 3 + c ] * of.half [ 1 ] * sides [ i ] [ 1 ];

		corners [ i ] = seen * stock::vector4 { place [ 0 ], place [ 1 ], place [ 2 ], 1.0f };

	}

	out [ 0 ] = out [ 1 ] = 1.0e9f;
	out [ 2 ] = out [ 3 ] = -1.0e9f;

	for ( int32_t i = 0; i < 4; i++ ) {

		const stock::vector4& here = corners [ i ];
		const stock::vector4& next = corners [ ( i + 1 ) % 4 ];
		bool ahead = here.w >= SILVERS_LEAST;
		stock::vector4 found [ 2 ];
		int32_t count = 0;

		if ( ahead )
			found [ count++ ] = here;

		if ( ahead != ( next.w >= SILVERS_LEAST ) )
			found [ count++ ] = here + ( next - here ) * ( ( SILVERS_LEAST - here.w ) / ( next.w - here.w ) );

		for ( int32_t k = 0; k < count; k++ ) {

			float x = found [ k ].x / found [ k ].w;
			float y = found [ k ].y / found [ k ].w;

			out [ 0 ] = stock::min ( out [ 0 ], x );
			out [ 1 ] = stock::min ( out [ 1 ], y );
			out [ 2 ] = stock::max ( out [ 2 ], x );
			out [ 3 ] = stock::max ( out [ 3 ], y );
			any = true;

		}

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		out [ i ] = stock::max ( out [ i ] - SILVERS_MARGIN, -1.0f );
		out [ 2 + i ] = stock::min ( out [ 2 + i ] + SILVERS_MARGIN, 1.0f );

	}

	return any && out [ 0 ] < out [ 2 ] && out [ 1 ] < out [ 3 ];

}

bool graphics::silvers_look ( const silver_item& of, const float* view_projection, const float* eye, silver_look& out ) {

	const stock::vector3 normal = { of.ways [ 6 ], of.ways [ 7 ], of.ways [ 8 ] };
	const stock::vector3 from = { eye [ 0 ], eye [ 1 ], eye [ 2 ] };
	float off = -stock::dot ( normal, stock::vector3 { of.place [ 0 ], of.place [ 1 ], of.place [ 2 ] } );
	float before = stock::dot ( normal, from ) + off;
	float most = 0.0f;
	stock::matrix4 seen;
	stock::matrix4 across;
	stock::matrix3 lens;
	stock::matrix3 back;

	stock::bytes_copy ( &seen, view_projection, 64 );

	if ( before <= SILVERS_LEAST || ( seen.columns [ 0 ].w == 0.0f && seen.columns [ 1 ].w == 0.0f && seen.columns [ 2 ].w == 0.0f ) || !silvers_box ( of, view_projection, out.box ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ )
		lens.columns [ i ] = { seen.columns [ i ].x, seen.columns [ i ].y, seen.columns [ i ].w };

	if ( !stock::invert ( lens, back ) )
		return false;

	for ( int32_t i = 0; i < 4; i++ )
		most = stock::max ( most, -stock::dot ( normal, back * stock::vector3 { i % 2 == 0 ? -1.0f : 1.0f, i < 2 ? -1.0f : 1.0f, 1.0f } ) );

	if ( most <= 0.0f )
		return false;

	across.columns [ 0 ] = { 1.0f - 2.0f * normal.x * normal.x, -2.0f * normal.x * normal.y, -2.0f * normal.x * normal.z, 0.0f };
	across.columns [ 1 ] = { -2.0f * normal.x * normal.y, 1.0f - 2.0f * normal.y * normal.y, -2.0f * normal.y * normal.z, 0.0f };
	across.columns [ 2 ] = { -2.0f * normal.x * normal.z, -2.0f * normal.y * normal.z, 1.0f - 2.0f * normal.z * normal.z, 0.0f };
	across.columns [ 3 ] = { -2.0f * off * normal.x, -2.0f * off * normal.y, -2.0f * off * normal.z, 1.0f };

	stock::matrix4 both = seen * across;
	const float plane [ 4 ] = { normal.x, normal.y, normal.z, off - of.thick };

	for ( int32_t i = 0; i < 4; i++ ) {

		both.columns [ i ].x = -both.columns [ i ].x;
		both.columns [ i ].z = both.columns [ i ].w - plane [ i ] / most;

	}

	stock::vector3 behind = from - normal * ( before * 2.0f );

	out.of = of;
	stock::bytes_copy ( out.view_projection, &both, 64 );
	stock::bytes_copy ( out.eye, &behind, 12 );

	return true;

}

void graphics::silvers_choose ( const stock::list < silver_item >& from, const float* view_projection, const float* eye, stock::list < silver_look >& out ) {

	out.clear ( );

	for ( const silver_item& one : from ) {

		silver_look made;

		if ( !silvers_look ( one, view_projection, eye, made ) )
			continue;

		float wide = ( made.box [ 2 ] - made.box [ 0 ] ) * ( made.box [ 3 ] - made.box [ 1 ] );
		int32_t at = out.count ( );

		while ( at > 0 && ( out [ at - 1 ].box [ 2 ] - out [ at - 1 ].box [ 0 ] ) * ( out [ at - 1 ].box [ 3 ] - out [ at - 1 ].box [ 1 ] ) < wide )
			at--;

		if ( at >= SILVERS_MOST )
			continue;

		if ( out.count ( ) == SILVERS_MOST )
			out.pop ( );

		out.push ( silver_look ( ) );

		for ( int32_t i = out.count ( ) - 1; i > at; i-- )
			out [ i ] = out [ i - 1 ];

		out [ at ] = made;

	}

}

bool graphics::silvers_pass ( canvas& paint, gpu::commands list, const scene_view& view, const silver_look& look, scene_target& target ) {

	float wide = static_cast < float > ( target.width );
	float high = static_cast < float > ( target.height );
	int32_t left = static_cast < int32_t > ( ( 0.5f - look.box [ 2 ] * 0.5f ) * wide );
	int32_t top = static_cast < int32_t > ( ( 0.5f - look.box [ 3 ] * 0.5f ) * high );
	int32_t right = stock::min ( static_cast < int32_t > ( ( 0.5f - look.box [ 0 ] * 0.5f ) * wide ) + 1, target.width );
	int32_t bottom = stock::min ( static_cast < int32_t > ( ( 0.5f - look.box [ 1 ] * 0.5f ) * high ) + 1, target.height );
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( paint.on, target.samples > 1 ? target.drawn : target.light );

	for ( int32_t c = 0; c < 4; c++ )
		pass.colors [ 0 ].clear.real [ c ] = view.clear [ c ];

	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( paint.on, target.depth );
	pass.depth.clear.depth = 0.0f;
	pass.width = target.width;
	pass.height = target.height;
	pass.name = "flat mirror";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, wide, high );
	gpu::scissor_set ( list, left, top, right - left, bottom - top );
	paint.meshes.decals = &view.decals;
	paint.meshes.laid = { &view.splats, nullptr, wide, high };

	bool fine = meshes_draw ( paint.meshes, list, look.view_projection, look.eye, static_cast < float > ( target.lit_height ), view.light, view.standing, view.items.data ( ), view.items.count ( ) );

	paint.meshes.decals = nullptr;
	paint.meshes.laid = splat_scene ( );
	gpu::pass_end ( list );

	return fine && ( target.samples == 1 || resolving_draw ( paint.resolving, list, target.drawn_set, target.light, target.width, target.height, target.samples, stock::exp2 ( view.post.exposure ) ) );

}

bool graphics::silvers_keep ( behind_drawer& by, gpu::commands list, const silver_picture& into, int32_t layer ) {

	bool fine = true;

	for ( int32_t i = 0; fine && i < into.mips; i++ ) {

		int32_t at = layer * into.mips + i;
		int32_t width = gpu::texture_mip_size ( into.width, i );
		int32_t height = gpu::texture_mip_size ( into.height, i );
		float reach = i == 0 ? 0.0f : 1.0f;
		const float step [ 4 ] = { reach / static_cast < float > ( gpu::texture_mip_size ( into.width, i - 1 ) ), reach / static_cast < float > ( gpu::texture_mip_size ( into.height, i - 1 ) ) };
		gpu::pass_desc pass;

		pass.colors [ 0 ].target = into.levels [ at ];
		pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
		pass.color_count = 1;
		pass.width = width;
		pass.height = height;
		pass.name = "flat mirror blur";
		fine = gpu::pass_begin ( list, pass );

		if ( !fine )
			break;

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
		gpu::scissor_set ( list, 0, 0, width, height );
		fine = gpu::pipeline_set ( list, by.pipeline ) && gpu::draw_data ( list, step, 16 ) && gpu::bind_set_use ( list, 2, i == 0 ? into.light : into.sources [ at - 1 ] ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	return fine;

}

bool graphics::silvers_draw ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	silver_picture& into = target.silvers;
	stock::list < silver_look > looks;

	if ( view.silvers.empty ( ) || view.light.output != MESH_OUTPUT_LIT ) {

		if ( into.room > 0 )
			silvers_drop ( paint.on, into );

		return true;

	}

	silvers_choose ( view.silvers, view_projection, view.eye, looks );
	into.looks.clear ( );

	if ( looks.empty ( ) )
		return true;

	tools::mark_scope marked ( "flat mirrors", tools::mark_group::PASS );

	if ( into.room < looks.count ( ) ) {

		silvers_drop ( paint.on, into );

		if ( !silvers_make ( paint.behind, target.light, target.width, target.height, looks.count ( ), into ) ) {

			paint.problem = stock::text ( "the pictures of flat mirrors do not fit on the graphics card" );

			return false;

		}

	}

	bool fine = meshes_samples ( paint.meshes, target.samples );

	for ( int32_t i = 0; fine && i < looks.count ( ); i++ )
		fine = silvers_pass ( paint, list, view, looks [ i ], target ) && silvers_keep ( paint.behind, list, into, i );

	if ( fine )
		into.looks = stock::move ( looks );

	return fine;

}

int64_t graphics::silvers_bytes ( const silver_picture* from ) {

	return from ? static_cast < int64_t > ( from->looks.count ( ) ) * SILVERS_ROW_FLOATS * 4 : 0;

}

void graphics::silvers_write ( const silver_picture* from, float* into ) {

	for ( int32_t i = 0; from && i < from->looks.count ( ); i++ ) {

		const silver_item& one = from->looks [ i ].of;
		const float size [ 3 ] = { one.half [ 0 ], one.half [ 1 ], 1.0f };
		float* row = into + i * SILVERS_ROW_FLOATS;

		for ( int32_t w = 0; w < 3; w++ ) {

			row [ w * 4 + 3 ] = 0.0f;

			for ( int32_t c = 0; c < 3; c++ ) {

				row [ w * 4 + c ] = one.ways [ w * 3 + c ] / size [ w ];
				row [ w * 4 + 3 ] -= row [ w * 4 + c ] * one.place [ c ];

			}

		}

		row [ 12 ] = one.half [ 0 ];
		row [ 13 ] = one.half [ 1 ];
		row [ 14 ] = static_cast < float > ( i );
		row [ 15 ] = one.strength;
		row [ 16 ] = one.away;
		row [ 17 ] = one.thick;
		row [ 18 ] = static_cast < float > ( from->mips - 1 );
		row [ 19 ] = static_cast < float > ( from->height );

	}

}