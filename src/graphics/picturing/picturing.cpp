#include "graphics/picturing/picturing.h"
#include "graphics/meshes/meshes.h"
#include "models/coarsening/coarsening.h"
#include "models/cores/cores.h"
#include "graphics/baked/dotting/dotting.h"
#include "graphics/baked/showing/showing.h"
#include "graphics/shadows/shadows.h"
#include "graphics/reflections/reflections.h"
#include "graphics/slices/slices.h"
#include "graphics/splats/laying/laying.h"
#include "graphics/traced/lamping/lamping.h"
#include "graphics/wind/wind.h"
#include "graphics/modeling/modeling.h"
#include "gpu/blocks/blocks.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "films/files/reading/reading.h"
#include "models/trees/covering/covering.h"
#include "content/holding/holding.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "image/pressed/pressed.h"
#include "graphics/pictures/pictures.h"
#include "graphics/palettes/palettes.h"
#include "stock/strings/writer/writer.h"
#include "gpu/device/device.h"

int32_t graphics::picturing_file ( mesh_drawer& drawer, stock::name path, bool shown, models::material_packing how, bool fixed ) {

	for ( int32_t i = 0; i < drawer.picture_files.count ( ); i++ ) {

		mesh_picture_slot& one = drawer.picture_files [ i ];

		if ( one.path != path || one.shown != shown )
			continue;

		one.how = stock::max ( one.how, how );
		one.fixed = one.fixed || fixed;
		one.used = drawer.turn;

		return one.failed ? -1 : i;

	}

	if ( path.empty ( ) || living_live ( path ) )
		return -1;

	if ( drawer.picture_files.count ( ) >= MESH_PICTURE_FILES_MOST ) {

		notes_limit ( drawer.said, MESH_PICTURE_FILES_MOST, "picture files" );

		return -1;

	}

	mesh_picture_slot made;

	made.path = path;
	made.shown = shown;
	made.how = how;
	made.fixed = fixed;
	made.used = drawer.turn;
	drawer.picture_files.push ( stock::move ( made ) );

	return drawer.picture_files.count ( ) - 1;

}

bool graphics::picturing_used ( const mesh_drawer& drawer, stock::name path ) {

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path && one.shown && drawer.turn - one.used < 2 )
			return true;

	return false;

}

bool graphics::picturing_live_wanted ( const mesh_drawer& drawer, stock::name path, uint64_t version ) {

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path && one.shown && one.live_version != version )
			return true;

	return false;

}

void graphics::picturing_live ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, const stock::list < stock::list < uint8_t > >& levels, uint64_t version ) {

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !( one.path == path ) || !one.shown || one.live_version == version )
			continue;

		one.live = levels;
		one.live_levels = levels.count ( );
		one.live_version = version;
		one.live_width = width;
		one.live_height = height;
		one.failed = false;

	}

}

void graphics::picturing_live_pieces ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, int32_t levels, const stock::list < live_piece >& pieces, uint64_t version ) {

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !( one.path == path ) || !one.shown )
			continue;

		one.pieces = pieces;
		one.live.clear ( );
		one.live_version = version;
		one.live_width = width;
		one.live_height = height;
		one.live_levels = levels;
		one.failed = false;

	}

}

bool graphics::picturing_live_texture ( mesh_drawer& drawer, mesh_picture_slot& one ) {

	gpu::texture_desc desc;

	if ( one.texture.value && one.kept_width == one.live_width && one.kept_height == one.live_height && one.kept_levels == one.live_levels )
		return true;

	if ( one.texture.value )
		gpu::texture_destroy ( drawer.on, one.texture );

	desc.width = one.live_width;
	desc.height = one.live_height;
	desc.mips = one.live_levels;
	desc.pixels = gpu::format::RGBA8_SRGB;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "film picture";
	one.texture = gpu::texture_make ( drawer.on, desc );
	one.kept_width = one.live_width;
	one.kept_height = one.live_height;
	one.kept_levels = one.live_levels;

	return one.texture.value != 0;

}

bool graphics::picturing_live_upload ( mesh_drawer& drawer, gpu::commands list, mesh_picture_slot& one ) {

	bool sent = picturing_live_texture ( drawer, one );

	for ( int32_t i = 0; sent && i < one.live.count ( ); i++ )
		sent = gpu::upload_to_texture ( list, one.texture, i, 0, one.live [ i ].data ( ), stock::max ( one.live_width >> i, 1 ) * 4 );

	for ( int32_t i = 0; sent && i < one.pieces.count ( ); i++ )
		sent = pieces_upload ( drawer.on, list, one.texture, one.live_width, one.live_height, one.live_levels, one.pieces [ i ] );

	one.live.clear ( );
	one.pieces.clear ( );
	one.uploaded = sent;
	one.failed = !sent;

	return sent;

}

gpu::texture graphics::picturing_found ( const mesh_drawer& drawer, stock::name path, bool shown ) {

	if ( living_live ( path ) )
		return living_found ( drawer, stock::text ( path.get ( ) ) );

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path && one.shown == shown )
			return one.uploaded ? one.texture : gpu::texture ( );

	return gpu::texture ( );

}

bool graphics::picturing_upload ( mesh_drawer& drawer, gpu::commands list ) {

	picturing_packs_take ( drawer, list );

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !one.live.empty ( ) || !one.pieces.empty ( ) ) {

			picturing_live_upload ( drawer, list, one );
			continue;

		}

		if ( one.failed || ( one.uploaded && ( one.live_version != 0 || rations_settled ( drawer, one ) ) ) )
			continue;

		tools::mark_scope loading ( one.path.get ( ), tools::mark_group::LOAD );
		slice_spec sliced;

		if ( slices_spec ( stock::text ( one.path.get ( ) ), sliced ) ) {

			image::picture cut;

			drawer.loads++;
			one.made = one.how;
			one.fewer = drawer.fewer [ static_cast < int32_t > ( one.group ) ];
			picturing_drop ( drawer, one.texture );

			if ( slices_make ( drawer.content_root, sliced, cut, one.problem ) ) {

				cut.srgb = one.shown;
				one.texture = picturing_plain ( drawer, list, cut );

			}

			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;
			notes_say ( drawer.said, one.problem );

			continue;

		}

		stock::text full = meshes_path ( drawer, stock::text ( one.path.get ( ) ) );

		if ( full.find ( "#" ) > 0 && !content::mounting_exists ( full ) ) {

			picture_load cut;
			image::picture whole;

			drawer.loads++;
			one.made = one.how;
			picturing_drop ( drawer, one.texture );

			if ( pictures_load ( full, PICTURES_FULL_SIDE, cut.width, cut.height, cut.pixels, &one.problem ) && whole.create ( cut.width, cut.height, image::layout::RGBA8 ) && whole.bytes ( ) == cut.pixels.count ( ) ) {

				stock::bytes_copy ( whole.pixels, cut.pixels.data ( ), whole.bytes ( ) );
				whole.srgb = one.shown;
				one.texture = picturing_plain ( drawer, list, whole );

			}

			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;
			notes_say ( drawer.said, one.problem );

			continue;

		}

		models::model_image read;
		void* data = nullptr;
		content::held_state held = content::holding_take ( full, data, drawer.patient );

		if ( held == content::held_state::WAITING )
			continue;

		image::picture plain;
		bool ready = false;

		drawer.loads++;
		one.made = one.how;
		one.fewer = drawer.fewer [ static_cast < int32_t > ( one.group ) ];
		one.held = held == content::held_state::READY;
		picturing_drop ( drawer, one.texture );

		if ( data ) {

			picture_load* taken = static_cast < picture_load* > ( data );

			ready = plain.create ( taken->width, taken->height, image::layout::RGBA8 ) && plain.bytes ( ) == taken->pixels.count ( );

			if ( ready )
				stock::bytes_copy ( plain.pixels, taken->pixels.data ( ), plain.bytes ( ) );

			plain.srgb = one.shown;
			stock::destroy ( taken );

		}

		if ( content::kinds_of ( full ) == content::asset_kind::FILM ) {

			picture_load poster;

			if ( films::reader_poster ( full, poster.width, poster.height, poster.pixels ) && plain.create ( poster.width, poster.height, image::layout::RGBA8 ) && plain.bytes ( ) == poster.pixels.count ( ) ) {

				stock::bytes_copy ( plain.pixels, poster.pixels.data ( ), plain.bytes ( ) );
				plain.srgb = one.shown;
				one.texture = picturing_plain ( drawer, list, plain );

			}

			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;
			continue;

		}

		if ( !content::mounting_fits ( full, DECODING_FILE_MOST, "a picture", one.problem ) ) {

			one.failed = true;
			notes_say ( drawer.said, one.problem );

			continue;

		}

		if ( content::mounting_load ( full, read.bytes ) != os::file_error::NONE ) {

			one.failed = true;
			one.problem = stock::text ( stock::writer ( ).add ( "the picture " ).add ( one.path.get ( ) ).add ( " cannot be read" ).get ( ) );

			continue;

		}

		image::picture facts;

		image::pressed_facts ( read.bytes.data ( ), read.bytes.count ( ), facts );
		plain.mips = facts.mips;
		one.whole = facts.whole;
		one.group = facts.group;
		one.fewer = rations_wanted ( drawer, one );
		drawer.rations.asking = one.uploaded || rations_budget ( drawer ) <= 0 ? RATIONS_WHOLE : one.ration.across;
		drawer.rations.sent = ration_ask ( );
		one.texture = picturing_make ( drawer, list, read, one.shown, one.how, one.packing, one.fewer, ready ? &plain : nullptr );
		drawer.rations.asking = RATIONS_WHOLE;
		one.ration.pixels = drawer.rations.sent.pixels;
		one.ration.width = drawer.rations.sent.width;
		one.ration.height = drawer.rations.sent.height;
		one.ration.levels = drawer.rations.sent.levels;
		one.ration.given = stock::max ( one.ration.given, drawer.rations.sent.given );
		one.ration.tight = stock::max ( one.ration.tight, drawer.rations.sent.tight );
		one.fewer = stock::max ( stock::max ( one.fewer, one.ration.tight ), drawer.rations.sent.given );
		one.uploaded = one.texture.value != 0;
		one.failed = !one.uploaded;

		if ( one.failed )
			one.problem = stock::text ( stock::writer ( ).add ( "the picture " ).add ( one.path.get ( ) ).add ( one.ration.levels > 0 ? " does not fit on the graphics card" : " is not a picture Lathe reads" ).get ( ) );

		notes_say ( drawer.said, one.problem );

	}

	return true;

}

gpu::texture graphics::picturing_make ( mesh_drawer& drawer, gpu::commands list, const models::model_image& image, bool shown, models::material_packing how, stock::text& packing, int32_t fewer, image::picture* ready, float cut ) {

	image::picture read;
	packed_picture packed;
	stock::text key;
	pack_blocks blocks = packs_blocks ( gpu::device_features ( drawer.on ), how );

	packing = stock::text ( );

	if ( image.bytes.empty ( ) )
		return gpu::texture ( );

	if ( drawer.packs && drawer.packs->care != pack_care::PLAIN && how != models::material_packing::PLAIN && blocks != pack_blocks::COUNT )
		key = packs_key ( image.bytes, shown, how, blocks, cut );

	if ( !key.empty ( ) && packs_find ( *drawer.packs, key, packed ) )
		return picturing_packed ( drawer, list, packed, fewer );

	if ( !ready && !packs_open ( image.bytes, shown, read ) )
		return gpu::texture ( );

	gpu::texture made = picturing_plain ( drawer, list, ready ? *ready : read, fewer, cut );

	if ( made.value && !key.empty ( ) && drawer.packs->count > 0 ) {

		packs_ask ( *drawer.packs, key, image.bytes, shown, how, blocks, cut );
		packing = stock::move ( key );
		drawer.packs_seen = -1;

	}

	return made;

}

gpu::texture graphics::picturing_plain ( mesh_drawer& drawer, gpu::commands list, const image::picture& plain, int32_t fewer, float cut ) {

	stock::list < image::picture > levels;
	stock::list < const uint8_t* > from;

	if ( !packs_levels ( plain, levels, cut ) )
		return gpu::texture ( );

	for ( const image::picture& level : levels )
		from.push ( level.pixels );

	return picturing_send ( drawer, list, plain.srgb ? gpu::format::RGBA8_SRGB : gpu::format::RGBA8_UNORM, plain.width, plain.height, from, fewer );

}

gpu::texture graphics::picturing_packed ( mesh_drawer& drawer, gpu::commands list, const packed_picture& packed, int32_t fewer ) {

	const pack_head& head = packed.head;
	image::block_kind kind = static_cast < image::block_kind > ( head.kind );
	const uint8_t* at = packed.bytes.data ( );
	stock::list < const uint8_t* > from;

	for ( int32_t level = 0; level < head.levels; level++ ) {

		from.push ( at );
		at += image::packing_bytes ( kind, gpu::texture_mip_size ( head.width, level ), gpu::texture_mip_size ( head.height, level ) );

	}

	return picturing_send ( drawer, list, gpu::blocks_format ( kind, head.srgb != 0 ), head.width, head.height, from, fewer );

}

gpu::texture graphics::picturing_send ( mesh_drawer& drawer, gpu::commands list, gpu::format pixels, int32_t width, int32_t height, const stock::list < const uint8_t* >& levels, int32_t fewer ) {

	gpu::texture_desc desc;
	ration_ask& told = drawer.rations.sent;

	told.pixels = pixels;
	told.width = width;
	told.height = height;
	told.levels = levels.count ( );
	told.across = drawer.rations.asking;
	told.given = told.across < RATIONS_WHOLE ? rations_first ( told, drawer.rations.blur ) : 0;

	int32_t first = picturing_fewer_levels ( width, height, levels.count ( ), stock::max ( fewer, told.given ) );

	desc.pixels = pixels;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "model picture";

	gpu::texture made;
	bool more = true;

	while ( more ) {

		int32_t next = picturing_fewer_levels ( width, height, levels.count ( ), first + 1 );

		desc.width = gpu::texture_mip_size ( width, first );
		desc.height = gpu::texture_mip_size ( height, first );
		desc.mips = levels.count ( ) - first;
		made = gpu::texture_make ( drawer.on, desc );
		more = !made.value && next > first;

		if ( more )
			told.tight = first = next;

	}

	bool sent = made.value != 0;

	for ( int32_t level = first; sent && level < levels.count ( ); level++ )
		sent = gpu::upload_to_texture ( list, made, level - first, 0, levels [ level ], 0 );

	if ( sent )
		return made;

	if ( made.value )
		gpu::texture_destroy ( drawer.on, made );

	return gpu::texture ( );

}

void graphics::picturing_drop ( mesh_drawer& drawer, gpu::texture& which ) {

	if ( !which.value )
		return;

	finishes_forget ( drawer, which );
	gpu::texture_destroy ( drawer.on, which );
	which = gpu::texture ( );

}

void graphics::picturing_take ( mesh_drawer& drawer, gpu::commands list, stock::text& packing, gpu::texture& texture, int32_t fewer ) {

	packed_picture packed;

	if ( packing.empty ( ) || packs_step ( *drawer.packs, packing ) < pack_step::DONE )
		return;

	gpu::texture made = packs_find ( *drawer.packs, packing, packed ) ? picturing_packed ( drawer, list, packed, fewer ) : gpu::texture ( );

	packing = stock::text ( );

	if ( !made.value )
		return;

	picturing_drop ( drawer, texture );
	texture = made;

}

void graphics::picturing_packs_take ( mesh_drawer& drawer, gpu::commands list ) {

	if ( !drawer.packs || drawer.packs->finished.load ( ) == drawer.packs_seen )
		return;

	drawer.packs_seen = drawer.packs->finished.load ( );

	for ( mesh_picture_slot& one : drawer.picture_files )
		picturing_take ( drawer, list, one.packing, one.texture, one.fewer );

	for ( mesh_model_slot& one : drawer.files )
		for ( int32_t p = 0; p < one.packing.count ( ); p++ )
			picturing_take ( drawer, list, one.packing [ p ], one.pictures [ p ], drawer.fewer [ 0 ] );

}

void graphics::picturing_slant ( mesh_drawer& drawer, int32_t most ) {

	int32_t at = 0;

	while ( at + 1 < MESH_SLANTS && ( 2 << at ) <= most && drawer.slant_filters [ at + 1 ].value )
		at++;

	drawer.slant = at;
	drawer.picture_filter = drawer.slant_filters [ at ];
	drawer.picture_clamp = drawer.slant_clamps [ at ];

}

gpu::sampler graphics::picturing_filter ( const mesh_drawer& drawer, stock::name picture, bool clamps, bool casters_only ) {

	int32_t slant = casters_only ? 0 : drawer.slant;
	bool whole = false;

	for ( int32_t i = 0; !picture.empty ( ) && i < drawer.picture_files.count ( ); i++ )
		whole = whole || ( drawer.picture_files [ i ].path == picture && drawer.picture_files [ i ].whole );

	if ( whole )
		return clamps ? drawer.whole_clamps [ slant ] : drawer.whole_filters [ slant ];

	return clamps ? drawer.slant_clamps [ slant ] : drawer.slant_filters [ slant ];

}

void graphics::picturing_fewer ( mesh_drawer& drawer, const int32_t* fewer ) {

	stock::list < stock::text > again;
	bool world = drawer.fewer [ 0 ] != fewer [ 0 ];

	for ( int32_t g = 0; g < MESH_PICTURE_GROUPS; g++ )
		drawer.fewer [ g ] = fewer [ g ];

	for ( const mesh_model_slot& one : drawer.files )
		if ( world && one.uploaded && !one.pictures.empty ( ) )
			again.push ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) );

	for ( const stock::text& path : again )
		modeling_reload ( drawer, path );

}

int32_t graphics::picturing_fewer_levels ( int32_t width, int32_t height, int32_t levels, int32_t fewer ) {

	int32_t first = 0;

	while ( first < fewer && first + 1 < levels && stock::max ( gpu::texture_mip_size ( width, first + 1 ), gpu::texture_mip_size ( height, first + 1 ) ) >= MESH_FEWER_SIDE )
		first++;

	return first;

}