#include "graphics/shelves/shelves.h"
#include "graphics/holes/holes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/shadows/shadows.h"
#include "graphics/traced/crowding/crowding.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

uint64_t graphics::shelves_owner ( const mesh_lamp& lamp, int32_t at, int32_t face ) {

	const uint64_t parts [ 2 ] = { lamp.key ? lamp.key : ~static_cast < uint64_t > ( at ), static_cast < uint64_t > ( face ) };

	return stock::hash_bytes ( parts, sizeof ( parts ) );

}

int32_t graphics::shelves_wanted ( const mesh_lamp& lamp, const float* eye, float sharp ) {

	float x = lamp.position [ 0 ] - eye [ 0 ];
	float y = lamp.position [ 1 ] - eye [ 1 ];
	float z = lamp.position [ 2 ] - eye [ 2 ];
	float nearest = stock::max ( stock::sqrt ( x * x + y * y + z * z ) - lamp.range, lamp.range * 0.1f );
	float wanted = stock::tan ( MESH_LAMP_FACE_FIELD * 0.5f ) * lamp.range * sharp / nearest;
	int32_t size = SHELF_CELL;

	while ( size < SHELF_LARGEST && static_cast < float > ( size ) < wanted )
		size *= 2;

	return lamp.crowded ? stock::max ( size >> CROWDING_COARSER, SHELF_CELL ) : size;

}

void graphics::shelves_resize ( lamp_shelf& shelf, int32_t size ) {

	int32_t across = size / SHELF_CELL;

	shelf.size = size;
	shelf.shift = 0;
	shelf.spots.clear ( );
	shelf.cells.fill ( across * across, -1 );
	stock::lookup_clear ( shelf.owners );

}

void graphics::shelves_free ( lamp_shelf& shelf, int32_t spot ) {

	shelf_spot& from = shelf.spots [ spot ];
	int32_t across = shelf.size / SHELF_CELL;

	for ( int32_t y = from.top / SHELF_CELL; y < ( from.top + from.size ) / SHELF_CELL; y++ )
		for ( int32_t x = from.left / SHELF_CELL; x < ( from.left + from.size ) / SHELF_CELL; x++ )
			shelf.cells [ y * across + x ] = -1;

	from = shelf_spot ( );

}

int32_t graphics::shelves_place ( lamp_shelf& shelf, uint64_t owner, int32_t size ) {

	int32_t across = shelf.size / SHELF_CELL;
	int32_t cells = size / SHELF_CELL;
	int32_t best = -1;
	uint64_t oldest = shelf.pass;

	for ( int32_t top = 0; oldest > 0 && top + cells <= across; top += cells ) {

		for ( int32_t left = 0; left + cells <= across; left += cells ) {

			uint64_t used = 0;

			for ( int32_t c = 0; c < cells * cells; c++ ) {

				int32_t there = shelf.cells [ ( top + c / cells ) * across + left + c % cells ];

				used = there >= 0 ? stock::max ( used, shelf.spots [ there ].used ) : used;

			}

			if ( used < oldest ) {

				oldest = used;
				best = top * across + left;

			}

		}

	}

	if ( best < 0 )
		return -1;

	for ( int32_t c = 0; c < cells * cells; c++ ) {

		int32_t there = shelf.cells [ best + c / cells * across + c % cells ];

		if ( there >= 0 )
			shelves_free ( shelf, there );

	}

	int32_t spot = 0;

	while ( spot < shelf.spots.count ( ) && shelf.spots [ spot ].size > 0 )
		spot++;

	if ( spot == shelf.spots.count ( ) )
		shelf.spots.push ( shelf_spot ( ) );

	shelf_spot& made = shelf.spots [ spot ];

	made.owner = owner;
	made.left = best % across * SHELF_CELL;
	made.top = best / across * SHELF_CELL;
	made.size = size;
	made.used = shelf.pass;

	for ( int32_t c = 0; c < cells * cells; c++ )
		shelf.cells [ best + c / cells * across + c % cells ] = spot;

	return spot;

}

int64_t graphics::shelves_area ( const mesh_light& light, const float* eye, float sharp, int32_t largest, int32_t shift ) {

	int64_t area = 0;

	for ( const mesh_lamp& lamp : light.lamps ) {

		int64_t side = stock::max ( stock::min ( shelves_wanted ( lamp, eye, sharp ), largest ) >> shift, SHELF_CELL );

		area += side * side * lamp.shadow_tiles;

	}

	return area;

}

void graphics::shelves_lay ( lamp_shelf& shelf, mesh_light& light, const float* eye, float sharp ) {

	int32_t shift = 0;

	light.lamp_tiles.clear ( );
	shelf.taken.clear ( );
	shelf.pass++;

	for ( mesh_lamp& lamp : light.lamps ) {

		lamp.shadow_first = -1;
		lamp.shadow_tiles = lamp.shadows && lamp.range > MESH_LAMP_NEAR ? ( lamp.kind == MESH_LAMP_SPOT ? 1 : SHELF_FACES ) : 0;

	}

	bool crowded = shelves_area ( light, eye, sharp, SHELF_LARGEST / 2, 0 ) > SHELF_SMALL_AREA;

	if ( shelf.size == 0 || ( shelf.size == SHELF_SMALL && crowded ) )
		shelves_resize ( shelf, crowded ? SHELF_LARGE : SHELF_SMALL );

	int64_t area = shelves_area ( light, eye, sharp, SHELF_LARGEST, 0 );
	int64_t whole = static_cast < int64_t > ( shelf.size ) * shelf.size;

	while ( area > whole && SHELF_LARGEST >> shift > SHELF_CELL )
		area = shelves_area ( light, eye, sharp, SHELF_LARGEST, ++shift );

	if ( shift < shelf.shift && area * 4 > whole * 3 )
		shift++;

	shelf.shift = shift;
	stock::lookup_clear ( shelf.owners );

	for ( int32_t s = 0; s < shelf.spots.count ( ); s++ )
		if ( shelf.spots [ s ].size > 0 )
			stock::lookup_set ( shelf.owners, shelf.spots [ s ].owner, s );

	for ( int32_t keep = 1; keep >= 0; keep-- ) {

		int32_t at = 0;

		for ( int32_t i = 0; i < light.lamps.count ( ); i++ ) {

			mesh_lamp& lamp = light.lamps [ i ];
			int32_t side = stock::max ( shelves_wanted ( lamp, eye, sharp ) >> shift, SHELF_CELL );

			for ( int32_t face = 0; face < lamp.shadow_tiles; face++, at++ ) {

				uint64_t owner = shelves_owner ( lamp, i, face );

				if ( keep ) {

					int32_t held = stock::lookup_find ( shelf.owners, owner );
					bool fits = held >= 0 && shelf.spots [ held ].used < shelf.pass && shelf.spots [ held ].size * 2 >= side && shelf.spots [ held ].size <= ( shift > 0 ? side : side * 2 );

					if ( fits )
						shelf.spots [ held ].used = shelf.pass;

					shelf.taken.push ( fits ? held : -1 );

					continue;

				}

				for ( int32_t size = side; shelf.taken [ at ] < 0 && size >= SHELF_CELL; size /= 2 )
					shelf.taken [ at ] = shelves_place ( shelf, owner, size );

			}

		}

	}

	int32_t at = 0;
	int32_t kept = 0;

	for ( mesh_lamp& lamp : light.lamps ) {

		bool whole = lamp.shadow_tiles > 0;

		for ( int32_t face = 0; face < lamp.shadow_tiles; face++ )
			whole = whole && shelf.taken [ at + face ] >= 0;

		lamp.shadow_first = whole ? kept : -1;

		for ( int32_t face = 0; whole && face < lamp.shadow_tiles; face++ ) {

			int32_t held = shelf.taken [ at + face ];
			const shelf_spot& spot = shelf.spots [ held ];
			float whole_side = static_cast < float > ( shelf.size );
			lamp_tile made;

			shadows_lamp_matrix ( lamp, lamp.kind == MESH_LAMP_SPOT ? -1 : face, made.matrix );
			made.place [ 0 ] = static_cast < float > ( spot.left ) / whole_side;
			made.place [ 1 ] = static_cast < float > ( spot.top ) / whole_side;
			made.place [ 2 ] = static_cast < float > ( spot.size ) / whole_side;
			made.place [ 3 ] = 1.0f / static_cast < float > ( spot.size );
			light.lamp_tiles.push ( made );
			shelf.taken [ kept++ ] = held;

		}

		at += lamp.shadow_tiles;
		lamp.shadow_tiles = whole ? lamp.shadow_tiles : 0;

	}

}

float graphics::shelves_reach ( const mesh_drawer& drawer, const mesh_item& item, float* middle ) {

	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };
	if ( item.sheet.get ( ) )
		return repeats_reach ( item.sheet.get ( )->low, item.sheet.get ( )->high, item.model, middle );

	int32_t slot = item.file.empty ( ) ? -1 : modeling_find ( drawer, item.file );

	if ( slot < 0 )
		return repeats_reach ( low, high, item.model, middle );

	const mesh_model_slot& file = drawer.files [ slot ];
	float radius = repeats_reach ( file.low, file.high, item.model, middle );

	return item.pose.empty ( ) && !item.animated ? radius : radius * SHELF_POSED_REACH;

}

bool graphics::shelves_ready ( mesh_drawer& drawer ) {

	lamp_shelf& shelf = drawer.shelf;

	if ( shelf.made == shelf.size )
		return true;

	gpu::texture_desc desc;

	shelves_drop ( drawer );
	meshes_lamp_sets_drop ( drawer );
	desc.width = shelf.size;
	desc.height = shelf.size;
	desc.pixels = gpu::format::R32_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
	desc.name = "lamp shadow";
	shelf.color = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
	desc.name = "lamp shadow depth";
	shelf.depth = gpu::texture_make ( drawer.on, desc );

	if ( !shelf.color.value || !shelf.depth.value )
		return false;

	shelf.made = shelf.size;

	return true;

}

bool graphics::shelves_draw ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const float* view_projection, const float* eye, float pixels_high, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	tools::mark_scope marked ( "lamp shadows", tools::mark_group::PASS );
	lamp_shelf& shelf = drawer.shelf;
	float up = stock::sqrt ( view_projection [ 1 ] * view_projection [ 1 ] + view_projection [ 5 ] * view_projection [ 5 ] + view_projection [ 9 ] * view_projection [ 9 ] );

	light.lamp_shadows_ready = false;
	shelves_lay ( shelf, light, eye, up * pixels_high * 0.5f );

	if ( light.lamp_tiles.empty ( ) || ( count <= 0 && !standing ) || !drawer.shadow_pipeline.value )
		return true;

	if ( !shelves_ready ( drawer ) )
		return false;

	holes_begin ( drawer, light );

	uint64_t from = standing ? drawer.loads + holes_batch_key ( drawer, *standing ) : drawer.loads;
	ground_state* ground = grounds_turn ( drawer, standing );
	uint64_t blowing = wind_key ( drawer.wind );
	shadow_tile tile;

	tile.color = shelf.color;
	tile.depth = shelf.depth;
	tile.clear = MESH_LAMP_FAR_CLEAR;
	tile.name = "lamp shadows";
	tile.layer = stays_ready ( drawer, drawer.stays.lamps, shelf.size, shelf.size ) ? &drawer.stays.lamps : nullptr;

	for ( const mesh_lamp& lamp : light.lamps ) {

		if ( lamp.shadow_tiles == 0 )
			continue;

		float place [ 4 ] = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ], 1.0f / stock::max ( lamp.range, MESH_LAMP_NEAR ) };

		for ( int32_t t = 0; t < lamp.shadow_tiles; t++ ) {

			shelf_spot& spot = shelf.spots [ shelf.taken [ lamp.shadow_first + t ] ];
			const float* matrix = light.lamp_tiles [ lamp.shadow_first + t ].matrix;
			solid_cut cut;

			if ( !reaching_face ( drawer, lamp, t, spot.size ) )
				continue;

			batches_cut ( matrix, lamp.position, 1.0f, cut );

			stay_sum sum = stays_sort ( drawer, cut, lamp.casters, 0.0f, 0.0f );
			uint64_t shaped = stock::hash_bytes ( &light.sees, 4, stock::hash_bytes ( &lamp.casters, 4, shadows_lamp_key ( light, lamp, t ) ) );
			const uint64_t parts [ 3 ] = { shaped, from, ground ? grounds_touched ( *ground, cut, light.origin, spot.drawn ) ^ ground->looks : 0 };

			if ( ground )
				grounds_moving ( *ground, cut, light.origin, lamp.casters, 0.0f, 0.0f, blowing, sum );

			uint64_t whole = sum.still + sum.moving;

			tile.left = spot.left;
			tile.top = spot.top;
			tile.size = spot.size;
			tile.casters = lamp.casters;
			tile.still = stock::hash_bytes ( &sum.still, 8, stock::hash_bytes ( parts, sizeof ( parts ) ) );
			tile.key = stock::hash_bytes ( &whole, 8, stock::hash_bytes ( parts, sizeof ( parts ) ) );
			tile.movers = sum.movers;
			tile.ground = ground;
			reaching_lamp ( drawer, lamp, spot.size );

			if ( !shadows_tile ( drawer, list, tile, matrix, place, light.origin, light.sees, standing, items, count, spot.drawn ) )
				return false;

		}

	}

	light.lamp_shadows_ready = true;

	return true;

}

void graphics::shelves_drop ( mesh_drawer& drawer ) {

	gpu::texture_destroy ( drawer.on, drawer.shelf.color );
	gpu::texture_destroy ( drawer.on, drawer.shelf.depth );
	drawer.shelf.color = gpu::texture ( );
	drawer.shelf.depth = gpu::texture ( );
	drawer.shelf.made = 0;

}