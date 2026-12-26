#include "workshop/fusing/fusing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/exporting/exporting.h"
#include "workshop/filling/filling.h"
#include "workshop/naming/naming.h"
#include "gpu/formats/formats.h"
#include "models/glb/glb.h"
#include "models/loading/loading.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"

void workshop::fusing_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "selection_merge",
			.title = "Merge into one model",
			.description = "Writes the selected meshes and models as one new model file and puts it in their place, as one step. Pieces with different material files become one model each. An entity that does more than draw, such as one with a collider, stays and only stops drawing.",
			.menu = "Entity/Merge into one model",
			.keywords = "merge combine join bake static mesh model one fuse",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION | ACTION_NEEDS_PROJECT,
			.run = fusing_run,
			.arguments = {
				{ .name = "name", .tip = "The new model's name", .fallback = "Merged" },
				{ .name = "keep", .kind = argument_kind::TRUTH, .tip = "Whether the selected entities stay as they are beside the new model", .fallback = "false" }
			}
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::fusing_pieces ( action_context& at, stock::list < fuse_piece >& out, action_result& result ) {

	const world::world& in = *at.doc->in;

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || !( world::world_has ( in, one, in.types.mesh_3d ) || world::world_has ( in, one, in.types.model_3d ) ) )
			continue;

		const int32_t moving [ 4 ] = { in.types.animation_3d, in.types.materials_3d, in.types.values_3d, in.types.finish_3d };

		for ( int32_t type : moving ) {

			if ( type < 0 || !world::world_has ( in, one, type ) )
				continue;

			result.message = stock::writer ( ).add ( naming_title ( in, one ) ).add ( " has a " ).add ( in.types.types [ type ].name ).add ( ", which a merged model cannot keep" ).take ( );

			return false;

		}

		fuse_piece& piece = out.emplace ( );

		piece.id = id;
		piece.one = one;
		piece.placed = play::drawing_place ( in, one );

	}

	if ( out.count ( ) < 2 ) {

		result.message = stock::text ( "select two or more meshes or models to merge" );

		return false;

	}

	return true;

}

bool workshop::fusing_same ( const lathe::vector4& a, const lathe::vector4& b ) {

	return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;

}

workshop::fuse_batch& workshop::fusing_batch ( const world::world& in, world::entity one, stock::list < fuse_batch >& batches ) {

	lathe::material_3d material;
	lathe::mesh_3d mesh;
	stock::text file;

	if ( world::cells_read ( in, one, in.types.material_3d, material ) )
		file = stock::text ( world::cells_text ( in, material.file ) );

	if ( file.empty ( ) )
		material.own = lathe::vector4 ( );
	else
		world::cells_read ( in, one, in.types.mesh_3d, mesh );

	for ( fuse_batch& batch : batches )
		if ( batch.file == file && ( file.empty ( ) || ( fusing_same ( batch.own, material.own ) && fusing_same ( batch.color, mesh.color ) ) ) )
			return batch;

	fuse_batch& made = batches.emplace ( );

	made.file = file;
	made.own = material.own;

	if ( !file.empty ( ) )
		made.color = mesh.color;

	return made;

}

bool workshop::fusing_alike ( const models::model_part& a, const models::model_part& b ) {

	const int32_t images [ 5 ] = { a.image, a.bumps, a.finish, a.glow_image, a.shade_image };
	const int32_t others [ 5 ] = { b.image, b.bumps, b.finish, b.glow_image, b.shade_image };

	for ( int32_t i = 0; i < 5; i++ )
		if ( images [ i ] != others [ i ] )
			return false;

	for ( int32_t i = 0; i < 4; i++ )
		if ( a.color [ i ] != b.color [ i ] )
			return false;

	for ( int32_t i = 0; i < 3; i++ )
		if ( a.glow [ i ] != b.glow [ i ] )
			return false;

	return a.material == b.material && a.metal == b.metal && a.rough == b.rough && a.bump_scale == b.bump_scale && a.shade_strength == b.shade_strength && a.cutout == b.cutout;

}

void workshop::fusing_face ( fuse_batch& into, const models::model_part& look, const uint32_t* corners, int32_t count, bool mirrored ) {

	int32_t which = 0;

	while ( which < into.made.parts.count ( ) && !fusing_alike ( into.made.parts [ which ], look ) )
		which++;

	if ( which == into.made.parts.count ( ) ) {

		into.made.parts.push ( look );
		into.faces.emplace ( );

	}

	stock::list < uint32_t >& faces = into.faces [ which ];

	for ( int32_t i = 0; i + 2 < count; i += 3 ) {

		faces.push ( corners [ i ] );
		faces.push ( corners [ mirrored ? i + 2 : i + 1 ] );
		faces.push ( corners [ mirrored ? i + 1 : i + 2 ] );

	}

}

void workshop::fusing_solid ( fuse_batch& into, const graphics::solid_set& solids, const lathe::mesh_3d& mesh, const stock::matrix4& world ) {

	const graphics::solid_range& range = solids.ranges [ 0 ] [ static_cast < int32_t > ( play::drawing_shape ( mesh.shape ) ) ];
	int32_t first = into.made.vertices.count ( );
	stock::list < int32_t > places;
	stock::list < uint32_t > corners;
	models::model_part look;

	places.fill ( solids.points.count ( ), -1 );

	for ( int32_t i = 0; i < range.index_count; i++ ) {

		int32_t from = static_cast < int32_t > ( solids.indices [ range.first_index + i ] );

		if ( places [ from ] < 0 ) {

			const graphics::solid_point& point = solids.points [ from ];
			models::model_vertex& vertex = into.made.vertices.emplace ( );

			places [ from ] = into.made.vertices.count ( ) - 1;
			stock::bytes_copy ( vertex.position, point.position, sizeof ( vertex.position ) );
			stock::bytes_copy ( vertex.normal, point.normal, sizeof ( vertex.normal ) );
			stock::bytes_copy ( vertex.uv, point.uv, sizeof ( vertex.uv ) );
			stock::bytes_copy ( vertex.tangent, point.tangent, sizeof ( vertex.tangent ) );

		}

		corners.push ( static_cast < uint32_t > ( places [ from ] ) );

	}

	models::model_place ( into.made, first, world );

	if ( into.file.empty ( ) ) {

		gpu::format_srgb_light ( &mesh.color.x, look.color );
		look.metal = mesh.metal;
		look.rough = mesh.rough;

	}

	fusing_face ( into, look, corners.data ( ), corners.count ( ), stock::determinant ( world ) < 0.0f );

}

void workshop::fusing_model ( fuse_batch& into, const stock::text& path, const models::model& from, const float* color, const stock::matrix4& world ) {

	int32_t first = into.made.vertices.count ( );
	int32_t image = -1;
	bool mirrored = stock::determinant ( world ) < 0.0f;
	stock::list < uint32_t > corners;

	for ( const fuse_source& source : into.sources )
		if ( source.path == path )
			image = source.first_image;

	if ( image < 0 && into.file.empty ( ) ) {

		fuse_source& source = into.sources.emplace ( );

		image = into.made.images.count ( );
		source.path = path;
		source.first_image = image;

		for ( const models::model_image& one : from.images )
			into.made.images.push ( one );

	}

	for ( const models::model_vertex& vertex : from.vertices )
		into.made.vertices.push ( vertex );

	models::model_place ( into.made, first, world );

	for ( const models::model_part& part : from.parts ) {

		models::model_part look;

		if ( into.file.empty ( ) ) {

			look = part;
			look.node = -1;
			look.skin = -1;
			look.level_count = 0;

			int32_t* images [ 5 ] = { &look.image, &look.bumps, &look.finish, &look.glow_image, &look.shade_image };

			for ( int32_t* one : images )
				if ( *one >= 0 )
					*one += image;

			for ( int32_t c = 0; c < 4; c++ )
				look.color [ c ] *= color [ c ];

		}

		corners.clear ( );

		for ( int32_t i = 0; i < part.index_count; i++ )
			corners.push ( from.indices [ part.first_index + i ] + static_cast < uint32_t > ( first ) );

		fusing_face ( into, look, corners.data ( ), corners.count ( ), mirrored );

	}

}

void workshop::fusing_finish ( fuse_batch& of ) {

	of.made.indices.clear ( );

	for ( int32_t p = 0; p < of.made.parts.count ( ); p++ ) {

		models::model_part& part = of.made.parts [ p ];

		part.first_index = of.made.indices.count ( );
		part.index_count = of.faces [ p ].count ( );
		of.made.indices.add ( of.faces [ p ].data ( ), of.faces [ p ].count ( ) );

	}

	models::model_bounds ( of.made );

}

bool workshop::fusing_only_drawn ( const world::world& in, world::entity one ) {

	const int32_t plain [ 7 ] = { in.types.name, in.types.position, in.types.rotation, in.types.scale, in.types.mesh_3d, in.types.model_3d, in.types.material_3d };
	const world::entity* children = nullptr;

	if ( world::hierarchy_children ( in, one, children ) > 0 )
		return false;

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		bool known = type == in.types.parent;

		for ( int32_t one_plain : plain )
			known = known || type == one_plain;

		if ( !known && world::scene_saved ( in, type ) && world::world_has ( in, one, type ) )
			return false;

	}

	return true;

}

bool workshop::fusing_leave ( document& doc, stock::list < fuse_piece >& pieces ) {

	const char* names [ 3 ] = { "material_3d", "model_3d", "mesh_3d" };

	for ( const fuse_piece& piece : pieces ) {

		world::world& in = *doc.in;
		world::entity one = journal_entity ( doc, piece.id );
		const int32_t types [ 3 ] = { in.types.material_3d, in.types.model_3d, in.types.mesh_3d };

		if ( fusing_only_drawn ( in, one ) ) {

			if ( !journal_destroy ( doc, piece.id ) )
				return false;

			continue;

		}

		for ( int32_t i = 0; i < 3; i++ )
			if ( world::world_has ( in, journal_entity ( doc, piece.id ), types [ i ] ) && !journal_remove ( doc, piece.id, names [ i ] ) )
				return false;

	}

	return true;

}

bool workshop::fusing_run ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	stock::text root = browsing_root ( *at.game );
	stock::text name ( given.get ( "name" ) );
	stock::list < fuse_piece > pieces;
	stock::list < fuse_batch > batches;
	stock::list < uint64_t > made;
	graphics::solid_set solids;
	double middle [ 3 ] = { 0.0, 0.0, 0.0 };
	int32_t points = 0;

	if ( name.empty ( ) )
		name = stock::text ( "Merged" );

	if ( name.find ( "/" ) >= 0 || name.find ( "\\" ) >= 0 || name.find ( ":" ) >= 0 ) {

		out.message = stock::text ( "the name cannot hold a slash or a colon" );

		return false;

	}

	if ( !fusing_pieces ( at, pieces, out ) )
		return false;

	for ( const fuse_piece& piece : pieces ) {

		middle [ 0 ] += piece.placed.position.x / pieces.count ( );
		middle [ 1 ] += piece.placed.position.y / pieces.count ( );
		middle [ 2 ] += piece.placed.position.z / pieces.count ( );

	}

	graphics::solids_build ( solids );

	for ( const fuse_piece& piece : pieces ) {

		fuse_batch& batch = fusing_batch ( in, piece.one, batches );
		lathe::model_3d model;
		lathe::mesh_3d mesh;
		stock::transform local;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool drawn = world::cells_read ( in, piece.one, in.types.mesh_3d, mesh );

		local.position = { static_cast < float > ( piece.placed.position.x - middle [ 0 ] ), static_cast < float > ( piece.placed.position.y - middle [ 1 ] ), static_cast < float > ( piece.placed.position.z - middle [ 2 ] ) };
		local.rotation = piece.placed.rotation;
		local.scale = piece.placed.scale;

		if ( !world::cells_read ( in, piece.one, in.types.model_3d, model ) ) {

			fusing_solid ( batch, solids, mesh, stock::transform_matrix ( local ) );

			continue;

		}

		stock::text path ( world::cells_text ( in, model.path ) );
		models::model shape;
		stock::text why;

		if ( !models::model_load ( stock::path_join ( root, path ), shape, why ) ) {

			out.message = stock::writer ( ).add ( naming_title ( in, piece.one ) ).add ( " cannot be merged, its model cannot be read: " ).add ( why ).take ( );

			return false;

		}

		if ( drawn )
			gpu::format_srgb_light ( &mesh.color.x, color );

		fusing_model ( batch, path, shape, color, stock::transform_matrix ( local ) );

	}

	if ( !os::folder_ready ( stock::path_join ( root, FUSING_FOLDER ) ) ) {

		out.message = stock::text ( "the game's models folder cannot be made" );

		return false;

	}

	for ( fuse_batch& batch : batches ) {

		stock::text path = exporting_free ( root, stock::path_join ( FUSING_FOLDER, stock::writer ( ).add ( name ).add ( ".glb" ).take ( ) ), "glb" );
		world::placed_transform placed;

		fusing_finish ( batch );
		points += batch.made.vertices.count ( );

		if ( path.empty ( ) || !models::glb_save ( batch.made, stock::path_join ( root, path ), out.message ) )
			return false;

		uint64_t id = journal_create ( *at.doc );
		entity_filler filled ( *at.doc, id );

		filled.text ( "name.value", stock::path_stem ( path ) ).set ( "position.value", "0 0 0" ).text ( "model_3d.path", path );

		if ( !batch.file.empty ( ) ) {

			filled.text ( "material_3d.file", batch.file );
			filled.set ( "material_3d.own", stock::writer ( ).real ( batch.own.x ).letter ( ' ' ).real ( batch.own.y ).letter ( ' ' ).real ( batch.own.z ).letter ( ' ' ).real ( batch.own.w ).get ( ) );
			filled.set ( "mesh_3d.color", stock::writer ( ).real ( batch.color.x ).letter ( ' ' ).real ( batch.color.y ).letter ( ' ' ).real ( batch.color.z ).letter ( ' ' ).real ( batch.color.w ).get ( ) );

		}

		placed.position = { middle [ 0 ], middle [ 1 ], middle [ 2 ] };

		if ( !filled.fine || !actions_keep_place ( *at.doc, id, placed ) )
			return false;

		made.push ( id );

	}

	if ( !( stock::text ( given.get ( "keep" ) ) == "true" ) && !fusing_leave ( *at.doc, pieces ) )
		return false;

	at.selection = made;
	out.value = stock::writer ( ).letter ( '@' ).natural ( made.back ( ) ).take ( );
	out.message = stock::writer ( ).add ( "merged " ).number ( pieces.count ( ) ).add ( " pieces into " ).number ( made.count ( ) ).add ( made.count ( ) == 1 ? " model" : " models, one for each material" ).add ( ", " ).number ( points ).add ( " points" ).take ( );

	return true;

}