#include "play/readying/readying.h"
#include "play/livening/livening.h"
#include "play/quality/quality.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "models/gltf/gltf.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "sdk/lathe/lathe.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

void play::readying_files ( const stock::text& root, stock::list < stock::text >& out ) {

	stock::list < content::billet_entry > packed;
	stock::list < os::folder_entry > loose;

	content::mounting_entries ( root, packed );

	for ( const content::billet_entry& one : packed )
		out.push ( one.path );

	os::folder_walk ( root, loose );

	for ( const os::folder_entry& one : loose )
		if ( !one.folder && !one.name.starts ( "." ) && out.find ( one.name ) < 0 )
			out.push ( one.name );

}

bool play::readying_holds ( world::world& in, int32_t type ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, type, walk, chunk ) )
		if ( chunk.count > 0 )
			return true;

	return false;

}

void play::readying_want ( const stock::text& path, stock::list < stock::text >& out ) {

	if ( !path.empty ( ) && out.find ( path ) < 0 )
		out.push ( path );

}

void play::readying_quoted ( const stock::text& words, const char* mark, stock::list < stock::text >& out ) {

	for ( int32_t at = words.find ( mark ); at >= 0; at = words.find ( mark, at + 1 ) ) {

		int32_t first = at + stock::length ( mark );
		int32_t end = words.find ( "\"", first );

		if ( end > first )
			readying_want ( words.part ( first, end - first ), out );

	}

}

void play::readying_world ( world::world& in, graphics::ready_wish& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	bool tiers = readying_holds ( in, in.types.quality_3d );
	int32_t levels = tiers ? lathe::QUALITY_3D_OWN : 0;

	while ( world::query_each ( in, in.types.camera_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::post_3d post;

			world::cells_read ( in, chunk.ids [ r ], in.types.post_3d, post );
			out.mixed = out.mixed || post.see_through == lathe::POST_3D_MIXED;

			for ( int32_t level = 0; level <= levels; level++ ) {

				lathe::quality_3d limits = quality_find ( in );

				if ( tiers )
					limits.level = static_cast < uint32_t > ( level );

				int32_t samples = graphics::sampling_of ( quality_samples ( quality_of ( limits ), static_cast < int32_t > ( post.anti_aliasing ) ) );

				if ( out.samples.find ( samples ) < 0 )
					out.samples.push ( samples );

			}

		}

	}

	walk = world::query_walk ( );

	while ( world::query_each ( in, in.types.filter_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::filter_3d filter;

			world::cells_read ( in, chunk.ids [ r ], in.types.filter_3d, filter );

			stock::text file ( world::cells_text ( in, filter.file ) );

			if ( !file.empty ( ) && out.filters.find ( file ) < 0 )
				out.filters.push ( file );

		}

	}

	walk = world::query_walk ( );

	while ( world::query_each ( in, in.types.pass_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::pass_3d pass;

			world::cells_read ( in, chunk.ids [ r ], in.types.pass_3d, pass );

			stock::text file ( world::cells_text ( in, pass.file ) );

			if ( !file.empty ( ) && out.passes.find ( file ) < 0 )
				out.passes.push ( file );

		}

	}

	livening_gather ( in, out.living );
	livening_herds ( in, out.herds );

	bool nearby = !out.filters.empty ( ) || readying_holds ( in, in.types.flare_3d ) || readying_holds ( in, in.types.beam_3d ) || readying_holds ( in, in.types.mist_3d ) || readying_holds ( in, in.types.cloud_3d ) || readying_holds ( in, in.types.crease_3d ) || readying_holds ( in, in.types.focus_3d ) || readying_holds ( in, in.types.motion_3d ) || readying_holds ( in, in.types.mirror_3d ) || readying_holds ( in, in.types.spill_3d ) || readying_holds ( in, in.types.decal_3d ) || readying_holds ( in, in.types.water_3d );

	walk = world::query_walk ( );

	while ( ( !nearby || !out.traced ) && world::query_each ( in, in.types.light_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::light_3d light;

			world::cells_read ( in, chunk.ids [ r ], in.types.light_3d, light );
			nearby = nearby || light.contact > 0.0f || light.traced;
			out.traced = out.traced || ( light.traced && light.shadows );

		}

	}

	walk = world::query_walk ( );

	while ( !out.traced && world::query_each ( in, in.types.crease_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::crease_3d crease;

			world::cells_read ( in, chunk.ids [ r ], in.types.crease_3d, crease );
			out.traced = out.traced || crease.rays_reach > 0.0f;

		}

	}

	out.surfaces = out.surfaces || nearby;
	out.traced = out.traced || readying_holds ( in, in.types.mirror_3d ) || readying_holds ( in, in.types.spill_3d );

	out.surrounds = out.surrounds || readying_holds ( in, in.types.surround_3d );
	out.clouds = out.clouds || readying_holds ( in, in.types.cloud_3d );

	if ( ( out.surfaces || out.surrounds ) && !out.samples.empty ( ) && out.samples.find ( 1 ) < 0 )
		out.samples.push ( 1 );

	out.liquids = out.liquids || readying_holds ( in, in.types.liquid_3d );
	out.decals = out.decals || readying_holds ( in, in.types.decal_3d );
	out.splats = out.splats || readying_holds ( in, in.types.splats_3d );
	out.reliefs = out.reliefs || readying_holds ( in, in.types.sprite_3d );
	out.trails = out.trails || readying_holds ( in, in.types.trail_3d );
	out.lights = out.lights || readying_holds ( in, in.types.light_2d );
	out.skins = out.skins || readying_holds ( in, in.types.skin_2d );
	out.stencils = out.stencils || readying_holds ( in, in.types.cut_2d );

	for ( world::query_walk worn; world::query_each ( in, in.types.material_2d, worn, chunk ); ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::material_2d coat;
			world::store_handle file;

			world::cells_read ( in, chunk.ids [ r ], in.types.material_2d, coat );
			stock::bytes_copy ( &file, &coat.file, sizeof ( file ) );
			readying_want ( stock::text ( world::store_text ( in.data, file ) ), out.coats );

		}

	}

	for ( world::query_walk lit; world::query_each ( in, in.types.light_2d, lit, chunk ); ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::light_2d lamp;

			if ( world::cells_read ( in, chunk.ids [ r ], in.types.light_2d, lamp ) )
				readying_want ( stock::text ( world::cells_text ( in, lamp.code ) ), out.shines );

		}

	}

	for ( world::query_walk flat; world::query_each ( in, in.types.camera_2d, flat, chunk ); ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::camera_2d lens;

			out.coarse = out.coarse || ( world::cells_read ( in, chunk.ids [ r ], in.types.camera_2d, lens ) && lens.coarse );

		}

	}

}

void play::readying_scene ( const stock::text& path, graphics::ready_wish& out ) {

	stock::list < uint8_t > bytes;

	if ( content::mounting_load ( path, bytes ) != os::file_error::NONE )
		return;

	stock::text words ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	out.liquids = out.liquids || words.find ( " liquid_3d" ) >= 0;
	out.surfaces = out.surfaces || words.find ( " crease_3d" ) >= 0 || words.find ( " filter_3d" ) >= 0 || words.find ( " pass_3d" ) >= 0 || words.find ( " flare_3d" ) >= 0 || words.find ( " beam_3d" ) >= 0 || words.find ( " mist_3d" ) >= 0 || words.find ( " cloud_3d" ) >= 0 || words.find ( " focus_3d" ) >= 0 || words.find ( " motion_3d" ) >= 0 || words.find ( " mirror_3d" ) >= 0 || words.find ( " spill_3d" ) >= 0 || words.find ( " decal_3d" ) >= 0 || words.find ( " water_3d" ) >= 0 || words.find ( " light_3d.contact" ) >= 0 || words.find ( " light_3d.traced" ) >= 0;
	out.traced = out.traced || words.find ( " mirror_3d" ) >= 0 || words.find ( " spill_3d" ) >= 0 || words.find ( " light_3d.traced" ) >= 0 || words.find ( " crease_3d.rays_reach" ) >= 0;
	out.surrounds = out.surrounds || words.find ( " surround_3d" ) >= 0;
	out.clouds = out.clouds || words.find ( " cloud_3d" ) >= 0;
	out.decals = out.decals || words.find ( " decal_3d" ) >= 0;
	out.splats = out.splats || words.find ( " splats_3d" ) >= 0;
	out.reliefs = out.reliefs || words.find ( " sprite_3d" ) >= 0;
	out.trails = out.trails || words.find ( " trail_3d" ) >= 0;
	out.lights = out.lights || words.find ( " light_2d" ) >= 0;
	out.skins = out.skins || words.find ( " skin_2d" ) >= 0;
	out.mixed = out.mixed || words.find ( " post_3d.see_through 1" ) >= 0;

	for ( int32_t at = words.find ( READYING_FILTER ); at >= 0; at = words.find ( READYING_FILTER, at + 1 ) ) {

		int32_t from = words.find ( "\"", at ) + 1;
		stock::text file = words.part ( from, words.find ( "\"", from ) - from );

		if ( !file.empty ( ) && out.filters.find ( file ) < 0 )
			out.filters.push ( file );

	}
	out.stencils = out.stencils || words.find ( " cut_2d" ) >= 0;
	out.coarse = out.coarse || words.find ( " camera_2d.coarse true" ) >= 0;

	readying_quoted ( words, READYING_COAT, out.coats );
	readying_quoted ( words, READYING_SHINE, out.shines );

}

os::file_error play::readying_part ( content::mounted_range* packed, const os::file& loose, int64_t offset, void* into, int64_t size, int64_t& got ) {

	return packed ? content::ranging_read ( packed, offset, into, size, got ) : loose.read_at ( offset, into, size, got );

}

bool play::readying_thin ( const stock::text& path ) {

	bool binary = path.ends ( ".glb" );
	content::mounted_range* packed = nullptr;
	os::file loose;
	stock::list < char > words;
	uint32_t head [ 5 ] = { };
	int64_t from = binary ? sizeof ( head ) : 0;
	int64_t size = 0;
	int64_t got = 0;

	if ( !binary && !path.ends ( ".gltf" ) )
		return false;

	packed = content::ranging_open ( path );

	bool fine = packed || loose.open ( path, os::file_mode::READ ) == os::file_error::NONE;

	if ( fine && packed )
		size = packed->size;
	else if ( fine )
		fine = loose.size ( size ) == os::file_error::NONE;

	if ( fine && binary ) {

		fine = readying_part ( packed, loose, 0, head, sizeof ( head ), got ) == os::file_error::NONE && got == static_cast < int64_t > ( sizeof ( head ) ) && head [ 0 ] == GLTF_MAGIC && head [ 4 ] == GLTF_JSON_CHUNK;
		size = stock::min ( size - from, static_cast < int64_t > ( head [ 3 ] ) );

	}

	fine = fine && size > 0 && size <= READYING_WORDS_MOST;

	if ( fine ) {

		words.resize ( static_cast < int32_t > ( size ) );
		fine = readying_part ( packed, loose, from, words.data ( ), size, got ) == os::file_error::NONE && got == size;

	}

	if ( packed )
		content::ranging_drop ( packed );

	return fine && stock::text ( words.data ( ), words.count ( ) ).find ( "KHR_materials_diffuse_transmission" ) >= 0;

}

void play::readying_draw ( play_state& state, graphics::canvas& paint ) {

	if ( state.readied || !state.in )
		return;

	stock::list < stock::text > files;
	graphics::ready_wish wish;

	state.readied = true;

	if ( !paint.content_root.empty ( ) )
		readying_files ( paint.content_root, files );

	for ( const stock::text& file : files ) {

		if ( content::kinds_of ( file ) == content::asset_kind::MATERIAL )
			wish.materials.push ( file );
		else if ( file.ends ( READYING_SCENE ) )
			readying_scene ( stock::path_join ( paint.content_root, file ), wish );
		else
			wish.thin = wish.thin || file.ends ( ".tree" ) || readying_thin ( stock::path_join ( paint.content_root, file ) );

	}

	readying_world ( *state.in, wish );
	graphics::canvas_ready ( paint, wish );

}