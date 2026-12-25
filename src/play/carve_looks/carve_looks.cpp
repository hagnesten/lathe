#include "play/carve_looks/carve_looks.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/framing/framing.h"
#include "play/moving/moving.h"
#include "gpu/formats/formats.h"
#include "world/cells/cells.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/half/half.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

constinit play::carve_looks_hold play::carve_looks_now;

void play::carve_looks_close ( ) {

	stock::spin_hold held ( carve_looks_now.guard );

	if ( carve_looks_now.open )
		stock::destroy ( carve_looks_now.open );

	carve_looks_now.open = nullptr;

}

void play::carve_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	stock::list < world::entity > all;

	if ( in.types.voxels_3d < 0 )
		return;

	moving_gather ( in, in.types.voxels_3d, all );

	for ( world::entity one : all ) {

		carving_volume what;
		carve_look look;
		stock::transform shaped;
		graphics::mesh_item item;

		if ( !framing_shown ( in, one, sees ) || !carving_look_up ( in, one, what ) || !carve_looks_find ( in, one, what, look ) )
			continue;

		const carving_kit& kit = *carving_kit_find ( world::cells_text ( in, what.rule.kinds ) );

		what.placed = drawing_place ( in, one );
		shaped.rotation = what.placed.rotation;

		for ( const carve_part& part : look.parts ) {

			const float side = static_cast < float > ( SKINNING_GROUP * CHUNKS_SIDE );

			shaped.position = stock::relative ( carving_out ( what, stock::vector3 { static_cast < float > ( part.group.x ), static_cast < float > ( part.group.y ), static_cast < float > ( part.group.z ) } * side ), origin );

			stock::matrix4 model = stock::transform_matrix ( shaped );

			stock::bytes_copy ( item.model, &model, 64 );
			item.sheet = part.sheet;

			for ( const carve_range& range : part.ranges ) {

				carve_looks_kind ( kit.kit, range.kind, item );
				item.part = static_cast < int32_t > ( range.kind );
				item.sheet_first = range.first;
				item.sheet_count = range.count;
				out.push ( item );

			}

		}

	}

}

bool play::carve_looks_find ( const world::world& in, world::entity one, const carving_volume& of, carve_look& out ) {

	uint64_t key = stock::hash_bytes ( &of.wide, sizeof ( of.wide ), carving_mark ( in, of ) );

	{

		stock::spin_hold held ( carve_looks_now.guard );

		if ( !carve_looks_now.open )
			carve_looks_now.open = stock::create < carve_looks_shelf > ( stock::memory_tag::RENDER );

		for ( const carve_look& look : carve_looks_now.open->looks ) {

			if ( look.key != key )
				continue;

			out = look;

			return true;

		}

	}

	carving_volume what;
	stock::list < uint64_t > marks;

	if ( !carving_open ( in, one, what ) )
		return false;

	sim::chunk_place groups = sim::skinning_groups ( what.grid );

	out = carve_look ( );
	out.key = key;
	sim::skinning_marks ( what.grid, marks );

	for ( int32_t i = 0; i < groups.x * groups.y * groups.z; i++ ) {

		carve_part part;

		part.group = { i % groups.x, i / groups.x / groups.z, i / groups.x % groups.z };
		part.key = sim::skinning_group_key ( what.grid, marks, part.group );

		if ( part.key == 0 )
			continue;

		part.key = stock::hash_bytes ( &what.wide, sizeof ( what.wide ), part.key );
		carve_looks_reuse ( part );

		if ( !part.sheet.get ( ) )
			carve_looks_make ( what, part );

		out.parts.push ( part );

	}

	stock::spin_hold held ( carve_looks_now.guard );
	stock::list < carve_look >& looks = carve_looks_now.open->looks;

	if ( looks.count ( ) >= CARVE_LOOKS_MOST )
		looks.remove ( 0 );

	looks.push ( out );

	return true;

}

void play::carve_looks_reuse ( carve_part& into ) {

	stock::spin_hold held ( carve_looks_now.guard );
	const stock::list < carve_look >& looks = carve_looks_now.open->looks;

	for ( int32_t i = looks.count ( ) - 1; i >= 0; i-- ) {

		for ( const carve_part& part : looks [ i ].parts ) {

			if ( part.key != into.key )
				continue;

			into.sheet = part.sheet;
			into.ranges = part.ranges;

			return;

		}

	}

}

void play::carve_looks_make ( const carving_volume& of, carve_part& into ) {

	graphics::mesh_sheet sheet;
	sim::skin_mesh skin;
	int32_t counts [ CHUNKS_STORED ] = { };

	sim::skinning_group ( of.grid, into.group, of.wide, skin );

	for ( uint8_t kind : skin.kinds )
		counts [ kind ]++;

	for ( uint32_t kind = 1; kind < CHUNKS_STORED; kind++ ) {

		carve_range range;

		range.kind = kind;
		range.first = sheet.corners.count ( );
		range.count = counts [ kind ] * 3;

		if ( range.count == 0 )
			continue;

		for ( int32_t f = 0; f < skin.kinds.count ( ); f++ ) {

			if ( skin.kinds [ f ] != kind )
				continue;

			stock::vector3 corners [ 3 ] = { skin.points [ skin.corners [ f * 3 ] ], skin.points [ skin.corners [ f * 3 + 1 ] ], skin.points [ skin.corners [ f * 3 + 2 ] ] };
			stock::vector3 normal = stock::normalize ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ) );
			bool flat = stock::abs ( normal.y ) > 0.5f;
			bool side = stock::abs ( normal.x ) > 0.5f;

			for ( const stock::vector3& corner : corners ) {

				const float picture [ 2 ] = { side ? corner.z : corner.x, flat ? corner.z : -corner.y };

				sheet.corners.push ( static_cast < uint32_t > ( sheet.points.count ( ) / SHEET_POINT_FLOATS ) );
				graphics::sheets_point ( sheet, &corner.x, &normal.x, picture );

			}

		}

		into.ranges.push ( range );

	}

	graphics::sheets_seal ( sheet );
	into.sheet = stock::shared < graphics::mesh_sheet > ( stock::move ( sheet ), stock::memory_tag::RENDER );

}

void play::carve_looks_kind ( const sim::matter_kit& kit, uint32_t kind, graphics::mesh_item& out ) {

	const sim::matter plain;
	const sim::matter& what = static_cast < int32_t > ( kind ) < kit.kinds.count ( ) ? kit.kinds [ static_cast < int32_t > ( kind ) ] : plain;
	float shown [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float glows [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float light [ 4 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		shown [ i ] = static_cast < float > ( what.color >> ( 16 - i * 8 ) & 0xFFu ) / 255.0f;
		glows [ i ] = static_cast < float > ( what.glow >> ( 16 - i * 8 ) & 0xFFu ) / 255.0f;

	}

	gpu::format_srgb_light ( shown, out.color );
	gpu::format_srgb_light ( glows, light );
	out.metal = what.metal;
	out.rough = what.rough;

	for ( int32_t i = 0; i < 3; i++ )
		out.glow [ i ] = light [ i ] * what.bright;

}

void play::carve_looks_shades ( const sim::matter_kit& kit, stock::list < carve_shade >& out ) {

	static_assert ( sizeof ( carve_shade ) == 32, "a kind takes 32 bytes on the card" );

	out.clear ( );
	out.resize ( static_cast < int32_t > ( CHUNKS_STORED ) );

	for ( int32_t kind = 1; kind < out.count ( ); kind++ ) {

		graphics::mesh_item item;
		carve_shade& made = out [ kind ];

		carve_looks_kind ( kit, static_cast < uint32_t > ( kind ), item );
		stock::bytes_copy ( made.color, item.color, sizeof ( made.color ) );
		made.rough = stock::half_from_float ( item.rough );
		made.metal = stock::half_from_float ( item.metal );

		for ( int32_t i = 0; i < 3; i++ )
			made.glow [ i ] = stock::half_from_float ( item.glow [ i ] );

	}

}

bool play::carve_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	carving_volume what;

	out.clear ( );

	if ( !carving_look_up ( in, one, what ) )
		return false;

	what.placed = drawing_place ( in, one );

	const float far [ 3 ] = { static_cast < float > ( what.cells.x ), static_cast < float > ( what.cells.y ), static_cast < float > ( what.cells.z ) };

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		for ( int32_t side = 0; side < 4; side++ ) {

			float from [ 3 ] = { };

			from [ ( axis + 1 ) % 3 ] = side & 1 ? far [ ( axis + 1 ) % 3 ] : 0.0f;
			from [ ( axis + 2 ) % 3 ] = side & 2 ? far [ ( axis + 2 ) % 3 ] : 0.0f;
			out.push ( carving_out ( what, { from [ 0 ], from [ 1 ], from [ 2 ] } ) );
			from [ axis ] = far [ axis ];
			out.push ( carving_out ( what, { from [ 0 ], from [ 1 ], from [ 2 ] } ) );

		}

	}

	enclosing_lines ( in, enclosing_of ( in, one ), 0, out );

	return true;

}