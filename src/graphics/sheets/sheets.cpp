#include "graphics/sheets/sheets.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "models/tangents/tangents.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void graphics::sheets_point ( mesh_sheet& into, const float* position, const float* normal, const float* uv ) {

	const float tangent [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
	const uint16_t whole [ 4 ] = { SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE };
	float white [ 2 ];

	stock::bytes_copy ( white, whole, sizeof ( whole ) );

	into.points.add ( position, 3 );
	into.points.add ( normal, 3 );
	into.points.add ( uv, 2 );
	into.points.add ( tangent, 4 );
	into.points.add ( white, 2 );

}

void graphics::sheets_seal ( mesh_sheet& of, bool leaning ) {

	int32_t count = of.points.count ( ) / SHEET_POINT_FLOATS;
	stock::list < models::tangent_sum > sums;

	sums.resize ( count );

	for ( int32_t i = 0; leaning && i + 2 < of.corners.count ( ); i += 3 ) {

		models::tangent_corner corners [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t at = static_cast < int32_t > ( of.corners [ i + k ] );
			const float* point = of.points.data ( ) + at * SHEET_POINT_FLOATS;

			corners [ k ] = { point, point + 6, &sums [ at ] };

		}

		models::tangents_add ( corners );

	}

	for ( int32_t v = 0; leaning && v < count; v++ ) {

		float* point = of.points.data ( ) + v * SHEET_POINT_FLOATS;

		models::tangents_close ( point + 3, sums [ v ], point + 8 );

	}

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		int32_t axis = i % SHEET_POINT_FLOATS;

		if ( axis >= 3 )
			continue;

		of.low [ axis ] = i < 3 ? of.points [ i ] : stock::min ( of.low [ axis ], of.points [ i ] );
		of.high [ axis ] = i < 3 ? of.points [ i ] : stock::max ( of.high [ axis ], of.points [ i ] );

	}

	of.key = stock::hash_bytes ( of.corners.data ( ), static_cast < int64_t > ( of.corners.count ( ) ) * 4, stock::hash_bytes ( of.points.data ( ), static_cast < int64_t > ( of.points.count ( ) ) * 4 ) );

}

const graphics::sheet_place* graphics::sheets_put ( mesh_drawer& drawer, const mesh_sheet& sheet ) {

	sheet_state& state = drawer.sheets;
	int64_t points = static_cast < int64_t > ( sheet.points.count ( ) ) * 4;
	int64_t corners = static_cast < int64_t > ( sheet.corners.count ( ) ) * 4;

	if ( state.frame != gpu::frame_number ( drawer.on ) ) {

		state.frame = gpu::frame_number ( drawer.on );
		state.memory.name = "sheets";
		state.memory.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_INDEX | GPU_BUFFER_COPY_SOURCE;
		state.placed.clear ( );

	}

	for ( const sheet_place& one : state.placed )
		if ( one.key == sheet.key )
			return &one;

	sheet_place made;
	uint8_t* into = instances_take ( drawer.on, state.memory, points + corners, made.points );

	if ( !into )
		return nullptr;

	made.key = sheet.key;
	made.buffer = state.memory.buffer;
	made.corners = made.points + points;
	stock::bytes_copy ( into, sheet.points.data ( ), points );
	stock::bytes_copy ( into + points, sheet.corners.data ( ), corners );

	return &state.placed.push ( made );

}

const models::model_part* graphics::sheets_part ( const mesh_drawer& drawer, const mesh_item& item, int32_t& slot ) {

	slot = item.file.empty ( ) ? -1 : modeling_find ( drawer, item.file );

	return slot >= 0 && item.part < drawer.files [ slot ].parts.count ( ) ? &drawer.files [ slot ].parts [ item.part ] : nullptr;

}

bool graphics::sheets_look ( mesh_drawer& drawer, const mesh_item& item, bool casters_only, mesh_instance& made, mesh_part_look& look ) {

	int32_t slot = -1;
	const models::model_part* part = sheets_part ( drawer, item, slot );

	made = meshes_instance ( item );

	if ( part && meshes_part_look ( drawer, drawer.files [ slot ], *part, item, casters_only, look ) ) {

		stock::bytes_copy ( made.color, look.color, 16 );
		stock::bytes_copy ( made.surface, look.surface, 16 );
		stock::bytes_copy ( made.glow, look.glow, 16 );

	} else if ( !part ) {

		look.set = meshes_item_set ( drawer, item, casters_only );

	}

	return look.set.value != 0;

}

bool graphics::sheets_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return item.sheet.get ( ) && !item.sheet.get ( )->corners.empty ( ) && !meshes_carded ( drawer, item, casters_only ) && materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE && ( !casters_only || stays_casts ( drawer, item ) );

}

bool graphics::sheets_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t wanted = 0;

	for ( int32_t i = 0; i < count; i++ )
		wanted += sheets_here ( drawer, items [ i ], casters_only ) ? 1 : 0;

	if ( wanted == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;
	bool fine = into != nullptr && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset );

	for ( int32_t i = 0; fine && i < count; i++ ) {

		const mesh_item& one = items [ i ];

		if ( !sheets_here ( drawer, one, casters_only ) )
			continue;

		mesh_instance made;
		mesh_part_look look;

		if ( !sheets_look ( drawer, one, casters_only, made, look ) )
			continue;

		const sheet_place* place = sheets_put ( drawer, *one.sheet.get ( ) );

		if ( !place )
			return false;

		int32_t corners = one.sheet_count > 0 ? one.sheet_count : one.sheet.get ( )->corners.count ( );

		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );
		fine = ( casters_only ? holes_use ( drawer, list, one.material, hole_kind::MESH ) : meshes_part_paint ( drawer, list, one, look.thin ) ) && gpu::bind_set_use ( list, 2, look.set ) && gpu::vertices_set ( list, 0, place->buffer, place->points ) && gpu::indices_set ( list, place->buffer, place->corners, true ) && bodies_draw_one ( drawer, list, casters_only ? -1 : i, 0, corners, one.sheet_first, 1, drawer.instances.buffer, offset, MESH_INSTANCE_BYTES, written );
		written++;

	}

	return fine;

}

void graphics::sheets_end ( mesh_drawer& drawer ) {

	instances_drop ( drawer.on, drawer.sheets.memory );

}