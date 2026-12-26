#include "graphics/shaped/shaped.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool graphics::shaped_check ( const shaped_mesh& from, stock::text& why ) {

	int32_t corners = from.corner_count > 0 ? from.corner_count : from.point_count;
	stock::writer said;

	if ( corners % 3 != 0 )
		said.add ( "a shaped_3d has " ).number ( corners ).add ( " corners, which are not whole triangles" );

	for ( int32_t i = 0; said.empty ( ) && i < from.corner_count; i++ )
		if ( from.corners [ i ] >= static_cast < uint32_t > ( from.point_count ) )
			said.add ( "corner " ).number ( i ).add ( " of a shaped_3d is point " ).number ( from.corners [ i ] ).add ( ", and it has " ).number ( from.point_count );

	for ( int32_t i = 0; said.empty ( ) && i < from.point_count * 3; i++ )
		if ( !stock::is_finite ( from.points [ i ] ) )
			said.add ( "point " ).number ( i / 3 ).add ( " of a shaped_3d is not a number" );

	why = said.take ( );

	return why.empty ( );

}

bool graphics::shaped_model ( const shaped_mesh& from, models::model& out, stock::text& why ) {

	if ( !shaped_check ( from, why ) )
		return false;

	int32_t corners = from.corner_count > 0 ? from.corner_count : from.point_count;
	bool apart = !from.normals && !from.smooth;
	int32_t count = apart ? corners : from.point_count;
	models::model_part part;

	out.vertices.resize ( count );
	out.indices.resize ( corners );

	for ( int32_t i = 0; i < corners; i++ )
		out.indices [ i ] = apart || from.corner_count == 0 ? static_cast < uint32_t > ( i ) : from.corners [ i ];

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t at = apart && from.corner_count > 0 ? static_cast < int32_t > ( from.corners [ i ] ) : i;
		models::model_vertex& made = out.vertices [ i ];

		stock::bytes_copy ( made.position, from.points + at * 3, 12 );

		if ( from.normals )
			stock::bytes_copy ( made.normal, from.normals + at * 3, 12 );

		if ( from.across )
			stock::bytes_copy ( made.uv, from.across + at * 2, 8 );

	}

	if ( !from.normals )
		models::model_normals ( out, 0, 0 );

	models::model_tangents ( out, 0, 0 );
	models::model_bounds ( out );
	part.index_count = corners;
	part.metal = from.metal;
	part.rough = from.rough;
	out.parts.push ( stock::move ( part ) );

	return true;

}

int32_t graphics::shaped_slot ( mesh_drawer& drawer, stock::name key ) {

	int32_t open = -1;

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ ) {

		if ( drawer.files [ i ].path == key )
			return i;

		if ( open < 0 && drawer.files [ i ].path.empty ( ) )
			open = i;

	}

	if ( open < 0 && drawer.files.count ( ) >= MESH_FILES_MOST ) {

		notes_limit ( drawer.said, MESH_FILES_MOST, "models and shaped meshes" );

		return -1;

	}

	if ( open < 0 ) {

		open = drawer.files.count ( );
		drawer.files.push ( mesh_model_slot ( ) );

	}

	drawer.files [ open ].path = key;

	return open;

}

void graphics::shaped_take ( mesh_drawer& drawer, const shaped_mesh& from ) {

	int32_t at = shaped_slot ( drawer, from.key );

	if ( at < 0 )
		return;

	mesh_model_slot& slot = drawer.files [ at ];
	bool known = slot.shaped && slot.version == from.version;

	slot.asked = gpu::frame_number ( drawer.on );

	if ( known )
		return;

	modeling_drop ( drawer, slot );

	mesh_model_slot fresh;

	fresh.path = from.key;
	fresh.shaped = true;
	fresh.version = from.version;
	fresh.asked = slot.asked;
	fresh.failed = !shaped_model ( from, fresh.data, fresh.problem );
	slot = stock::move ( fresh );

	if ( slot.failed )
		notes_say ( drawer.said, slot.problem );
	else
		modeling_make ( drawer, slot );

}

void graphics::shaped_let_go ( mesh_drawer& drawer ) {

	uint64_t now = gpu::frame_number ( drawer.on );

	for ( mesh_model_slot& slot : drawer.files ) {

		if ( !slot.shaped || slot.asked + SHAPED_KEPT_FRAMES > now )
			continue;

		modeling_drop ( drawer, slot );
		slot = mesh_model_slot ( );
		slot.failed = true;

	}

}