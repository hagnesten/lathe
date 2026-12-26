#include "graphics/shelves/shelves.h"
#include "graphics/holes/holes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shadows/shadows.h"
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

	return size;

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
	int32_t slot = item.file.empty ( ) ? -1 : meshes_file_find ( drawer, item.file );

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
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "lamp shadow";
	shelf.color = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET;
	desc.name = "lamp shadow depth";
	shelf.depth = gpu::texture_make ( drawer.on, desc );

	if ( !shelf.color.value || !shelf.depth.value )
		return false;

	shelf.made = shelf.size;

	return true;

}

void graphics::shelves_casters ( mesh_drawer& drawer, const mesh_light& light, const mesh_item* items, int32_t count ) {

	uint64_t blowing = wind_key ( drawer.wind );

	drawer.shelf.casters.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const mesh_item& item = items [ i ];

		if ( !item.casts || materials_blend ( drawer, item ) != MESH_BLEND_OPAQUE )
			continue;

		const material_slot* look = materials_find ( drawer, item.material );
		float sway = look ? wind_reach ( drawer.wind, *look ) : 0.0f;
		shelf_caster made;
		double place [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			place [ c ] = stock::floor ( ( light.origin [ c ] + item.model [ 12 + c ] ) * MESH_LAMP_PLACE_STEPS + 0.5 );

		made.layers = item.layers;
		made.radius = shelves_reach ( drawer, item, made.middle ) + sway + shifting_reach ( drawer, item.material );
		made.key = stock::hash_bytes ( place, sizeof ( place ), stock::hash_bytes ( item.model, 48, shadows_look_key ( item ) + shifting_key ( drawer, item ) + holes_item_key ( drawer, item ) + ( sway > 0.0f ? blowing : 0 ) ) );
		drawer.shelf.casters.push ( made );

	}

}

void graphics::shelves_standing ( const mesh_drawer& drawer, const mesh_light& light, const mesh_lamp& lamp, const solid_batch& standing, uint64_t* keys ) {

	const lamp_tile* tiles = light.lamp_tiles.data ( ) + lamp.shadow_first;
	solid_cut cuts [ SHELF_FACES ];
	float sway = wind_reach_most ( drawer, standing );
	uint64_t blowing = sway > 0.0f ? wind_key ( drawer.wind ) : 0;
	double from [ 3 ];
	stock::list < uint64_t > holes;

	for ( const stock::name& material : standing.materials )
		holes.push ( holes_key ( drawer, material ) );

	for ( int32_t t = 0; t < lamp.shadow_tiles; t++ ) {

		batches_cut ( tiles [ t ].matrix, lamp.position, 1.0f, cuts [ t ] );
		keys [ t ] = 0;

	}

	for ( int32_t c = 0; c < 3; c++ )
		from [ c ] = light.origin [ c ] + lamp.position [ c ];

	for ( int32_t b = 0; b < standing.used; b++ ) {

		const solid_block& block = standing.blocks [ b ];

		for ( int32_t r = 0; r < block.spots.count ( ); r++ ) {

			const solid_spot& spot = block.spots [ r ];
			float reach = lamp.range + spot.radius + sway;
			float middle [ 3 ];
			float away = 0.0f;

			for ( int32_t c = 0; c < 3; c++ ) {

				float apart = static_cast < float > ( spot.place [ c ] - from [ c ] );

				away += apart * apart;
				middle [ c ] = lamp.position [ c ] + apart;

			}

			if ( away > reach * reach || ( block.looks [ r ].layers & lamp.casters ) == 0 )
				continue;

			const uint64_t kinds [ 2 ] = { static_cast < uint64_t > ( spot.shape ), static_cast < uint64_t > ( spot.material ) };
			uint64_t key = stock::hash_bytes ( spot.place, 24, stock::hash_bytes ( block.looks [ r ].turn, 36, stock::hash_bytes ( kinds, sizeof ( kinds ), blowing + ( spot.material < holes.count ( ) ? holes [ spot.material ] : 0 ) ) ) );

			for ( int32_t t = 0; t < lamp.shadow_tiles; t++ )
				keys [ t ] += batches_seen ( cuts [ t ], middle, spot.radius + sway ) ? key : 0;

		}

	}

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
	shelves_casters ( drawer, light, items, count );

	uint64_t standing_from = standing ? stock::hash_bytes ( &standing->change, 8, drawer.loads + holes_batch_key ( drawer, *standing ) + ( wind_reach_most ( drawer, *standing ) > 0.0f ? wind_key ( drawer.wind ) : 0 ) ) : 0;
	shadow_tile tile;

	tile.color = shelf.color;
	tile.depth = shelf.depth;
	tile.clear = MESH_LAMP_FAR_CLEAR;
	tile.name = "lamp shadows";

	for ( const mesh_lamp& lamp : light.lamps ) {

		if ( lamp.shadow_tiles == 0 )
			continue;

		float place [ 4 ] = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ], 1.0f / stock::max ( lamp.range, MESH_LAMP_NEAR ) };
		uint64_t standing_keys [ SHELF_FACES ] = { };
		uint64_t shaped [ SHELF_FACES ];
		bool known = true;

		for ( int32_t t = 0; t < lamp.shadow_tiles; t++ ) {

			shaped [ t ] = stock::hash_bytes ( &light.sees, 4, stock::hash_bytes ( &lamp.casters, 4, shadows_lamp_key ( light, lamp, t ) ) );
			known = known && shelf.spots [ shelf.taken [ lamp.shadow_first + t ] ].standing_from == ( shaped [ t ] ^ standing_from );

		}

		if ( standing && !known )
			shelves_standing ( drawer, light, lamp, *standing, standing_keys );

		for ( int32_t t = 0; t < lamp.shadow_tiles; t++ ) {

			shelf_spot& spot = shelf.spots [ shelf.taken [ lamp.shadow_first + t ] ];
			const float* matrix = light.lamp_tiles [ lamp.shadow_first + t ].matrix;
			solid_cut cut;
			uint64_t moving = 0;

			if ( !known ) {

				spot.standing = standing_keys [ t ];
				spot.standing_from = shaped [ t ] ^ standing_from;

			}

			if ( !reaching_face ( drawer, lamp, t, spot.size ) )
				continue;

			batches_cut ( matrix, lamp.position, 1.0f, cut );

			for ( const shelf_caster& one : shelf.casters )
				moving += ( one.layers & lamp.casters ) != 0 && batches_seen ( cut, one.middle, one.radius ) ? one.key : 0;

			const uint64_t parts [ 4 ] = { shaped [ t ], spot.standing, moving, static_cast < uint64_t > ( drawer.loads ) };

			tile.left = spot.left;
			tile.top = spot.top;
			tile.size = spot.size;
			tile.casters = lamp.casters;
			tile.key = stock::hash_bytes ( parts, sizeof ( parts ) );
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