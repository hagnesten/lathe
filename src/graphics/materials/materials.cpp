#include "graphics/materials/materials.h"
#include "graphics/layering/layering.h"
#include "graphics/meshes/meshes.h"
#include "graphics/pictures/pictures.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shadows/shadows.h"
#include "graphics/shifting/shifting.h"
#include "gpu/frames/frames.h"
#include "gpu/formats/formats.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

void graphics::materials_values ( const models::material& look, material_values& out ) {

	float glow [ 4 ] = { };

	gpu::format_srgb_light ( look.color, out.color );
	gpu::format_srgb_light ( look.glow, glow );
	gpu::format_srgb_light ( look.cloth, out.cloth );
	gpu::format_srgb_light ( look.through, out.through );
	gpu::format_srgb_light ( look.soft, out.soft );
	out.coat [ 0 ] = look.coat;
	out.coat [ 1 ] = look.coat_rough;
	out.coat [ 2 ] = look.stretch;
	out.coat [ 3 ] = look.stretch_turn;
	out.cloth [ 3 ] = look.cloth_rough;
	out.soft [ 3 ] = look.soft_depth;
	out.through [ 3 ] = look.shading.empty ( ) ? look.soft_spread : 0.0f;
	out.glass [ 0 ] = look.glass;
	out.glass [ 1 ] = look.bend;
	out.glass [ 2 ] = look.thick;
	out.glass [ 3 ] = look.blend == models::material_blend::SOLID ? 0.0f : ( look.blend == models::material_blend::ADD ? 2.0f : 1.0f );
	out.strand [ 0 ] = look.hair;
	out.strand [ 1 ] = look.hair_lift;
	out.strand [ 2 ] = look.iris;
	out.strand [ 3 ] = look.iris_deep;
	out.surface [ 0 ] = look.metal;
	out.surface [ 1 ] = look.rough;
	out.surface [ 2 ] = look.pictures [ 1 ].empty ( ) ? 0.0f : look.bump_scale;
	out.surface [ 3 ] = look.blend == models::material_blend::SOLID && look.cutout <= 0.0f ? MESH_CUT_SOLID : look.cutout;

	for ( int32_t i = 0; i < 3; i++ )
		out.glow [ i ] = glow [ i ] * look.glow_strength;

	out.glow [ 3 ] = look.shade_strength;

	for ( int32_t i = 0; i < 2; i++ ) {

		out.tiling [ i ] = look.tiling [ i ];
		out.tiling [ 2 + i ] = look.offset [ i ];

	}

}

int32_t graphics::materials_file ( mesh_drawer& drawer, stock::name path ) {

	if ( path.empty ( ) )
		return -1;

	int32_t at = materials_slot ( drawer, path );

	if ( at < 0 ) {

		if ( !materials_room ( drawer ) )
			return -1;

		material_slot made;

		made.path = path;
		made.finished = models::finishing_is ( path );
		materials_fill ( drawer, made );

		materials_add ( drawer, made );
		at = drawer.looks.count ( ) - 1;
		drawer.loads++;

	}

	drawer.looks [ at ].finish.used = gpu::frame_number ( drawer.on );

	return at;

}

bool graphics::materials_room ( mesh_drawer& drawer ) {

	if ( drawer.looks.count ( ) >= MATERIALS_MOST ) {

		int32_t oldest = finishes_oldest ( drawer );

		if ( oldest < 0 ) {

			notes_limit ( drawer.said, MATERIALS_MOST, "materials" );

			return false;

		}

		materials_remove ( drawer, oldest );

	}

	return true;

}

void graphics::materials_add ( mesh_drawer& drawer, material_slot& made ) {

	stock::lookup_set ( drawer.look_places, reinterpret_cast < uint64_t > ( made.path.at ), drawer.looks.count ( ) );
	drawer.looks.push ( stock::move ( made ) );

}

void graphics::materials_drop ( mesh_drawer& drawer, const material_slot& one ) {

	gpu::buffer_destroy ( drawer.on, one.values );
	gpu::buffer_destroy ( drawer.on, one.paint_values );
	gpu::buffer_destroy ( drawer.on, one.over_values );
	gpu::bind_set_destroy ( drawer.on, one.painted );

}

void graphics::materials_remove ( mesh_drawer& drawer, int32_t at ) {

	finishes_drop ( drawer, drawer.looks [ at ].finish );
	materials_drop ( drawer, drawer.looks [ at ] );
	drawer.looks.remove_fast ( at );
	stock::lookup_clear ( drawer.look_places );

	for ( int32_t i = 0; i < drawer.looks.count ( ); i++ )
		stock::lookup_set ( drawer.look_places, reinterpret_cast < uint64_t > ( drawer.looks [ i ].path.at ), i );

}

void graphics::materials_fill ( mesh_drawer& drawer, material_slot& made ) {

	made.files.clear ( );
	made.problem = stock::text ( );
	made.sent = false;
	made.gathered = false;
	made.version = ++drawer.look_changes;

	if ( made.finished )
		finishes_fill ( drawer, made );
	else if ( waters_look_is ( made.path ) )
		waters_look ( water_item ( ), made.look );
	else
		made.failed = !models::material_load ( drawer.content_root, stock::text ( made.path.get ( ) ), made.look, made.files, made.problem );

	notes_say ( drawer.said, made.problem );
	made.linked = models::material_linked ( made.look );

	for ( int32_t p = 0; p < MATERIAL_PICTURES; p++ )
		made.pictures [ p ] = made.failed ? stock::name ( ) : stock::name ( made.look.pictures [ p ] );

	made.paint = made.failed ? -1 : paints_file ( drawer, made.look );
	made.shift = made.failed ? -1 : shifting_file ( drawer, made.look );

}

bool graphics::materials_same ( const mesh_drawer& drawer, const material_slot& one, const models::material& look ) {

	material_values before;
	material_values after;
	stock::list < uint8_t > painted_before;
	stock::list < uint8_t > painted_after;

	materials_values ( one.look, before );
	materials_values ( look, after );

	layering_values over_before;
	layering_values over_after;

	layering_values_of ( one.look, over_before );
	layering_values_of ( look, over_after );

	if ( one.look.sway != look.sway || one.look.flutter != look.flutter || !paints_same ( paints_ask ( one.look ), paints_ask ( look ) ) || one.linked || models::material_linked ( look ) || !stock::bytes_equal ( &over_before, &over_after, LAYERING_VALUE_BYTES ) || !stock::bytes_equal ( &before, &after, MATERIALS_VALUE_BYTES ) )
		return false;

	if ( one.paint < 0 )
		return true;

	paints_values ( drawer.paints [ one.paint ].program, one.look, painted_before );
	paints_values ( drawer.paints [ one.paint ].program, look, painted_after );

	return painted_before.count ( ) == 0 || stock::bytes_equal ( painted_before.data ( ), painted_after.data ( ), painted_before.count ( ) );

}

void graphics::materials_claim ( mesh_drawer& drawer ) {

	for ( material_slot& one : drawer.looks )
		one.gathered = false;

}

void graphics::materials_repack ( mesh_drawer& drawer ) {

	for ( mesh_picture_slot& one : drawer.picture_files )
		one.how = models::material_packing::SMALL;

	materials_claim ( drawer );

}

void graphics::materials_show ( mesh_drawer& drawer, stock::name path, const models::material& look ) {

	int32_t at = materials_file ( drawer, path );

	if ( at < 0 || drawer.looks [ at ].failed )
		return;

	material_slot& one = drawer.looks [ at ];

	if ( one.look.packing != look.packing )
		materials_repack ( drawer );

	one.sent = one.sent && materials_same ( drawer, one, look );
	materials_wear ( drawer, one, look );
	givens_forget ( drawer );

}

void graphics::materials_wear ( mesh_drawer& drawer, material_slot& one, const models::material& look ) {

	one.linked = models::material_linked ( look );
	one.look = look;
	one.version = ++drawer.look_changes;
	one.gathered = false;
	one.paint = paints_file ( drawer, look );
	one.shift = shifting_file ( drawer, look );

	for ( int32_t p = 0; p < MATERIAL_PICTURES; p++ )
		one.pictures [ p ] = stock::name ( look.pictures [ p ] );

}

int32_t graphics::materials_slot ( const mesh_drawer& drawer, stock::name path ) {

	return path.empty ( ) ? -1 : stock::lookup_find ( drawer.look_places, reinterpret_cast < uint64_t > ( path.at ) );

}

int32_t graphics::materials_at ( const mesh_drawer& drawer, stock::name path ) {

	int32_t at = materials_slot ( drawer, path );

	return at < 0 || drawer.looks [ at ].failed || !drawer.looks [ at ].sent ? -1 : at;

}

const graphics::material_slot* graphics::materials_find ( const mesh_drawer& drawer, stock::name path ) {

	int32_t at = materials_at ( drawer, path );

	return at < 0 ? nullptr : &drawer.looks [ at ];

}

int32_t graphics::materials_paint ( const mesh_drawer& drawer, stock::name path ) {

	const material_slot* look = materials_find ( drawer, path );

	return look && look->paint >= 0 && drawer.paints [ look->paint ].pixel.value ? look->paint : -1;

}

bool graphics::materials_shows ( int32_t picture ) {

	return picture == 0 || picture == 3;

}

void graphics::materials_gather ( mesh_drawer& drawer ) {

	for ( material_slot& one : drawer.looks ) {

		if ( one.gathered )
			continue;

		one.gathered = true;

		for ( int32_t p = 0; p < MATERIAL_COVER; p++ )
			picturing_file ( drawer, one.pictures [ p ], materials_shows ( p ), one.look.packing, false );

		if ( one.finish.wanted )
			finishes_gather ( drawer, one );

		shifting_gather ( drawer, one );

		if ( one.paint < 0 )
			continue;

		layering_gather ( drawer, one.look );

		for ( const paint_picture& picture : drawer.paints [ one.paint ].program.pictures )
			picturing_file ( drawer, stock::name ( paints_picture ( one.look, picture ) ), picture.shown, one.look.packing );

	}

}

bool graphics::materials_names ( const mesh_drawer& drawer, const material_slot& look, stock::name picture ) {

	for ( int32_t p = 0; p < MATERIAL_COVER; p++ )
		if ( materials_shows ( p ) && look.pictures [ p ] == picture )
			return true;

	if ( look.paint < 0 )
		return false;

	for ( const models::material& layer : look.look.over )
		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			if ( materials_shows ( p ) && stock::name ( layer.pictures [ p ] ) == picture )
				return true;

	for ( const paint_picture& one : drawer.paints [ look.paint ].program.pictures )
		if ( one.shown && stock::name ( paints_picture ( look.look, one ) ) == picture )
			return true;

	return false;

}

void graphics::materials_watch ( mesh_drawer& drawer, int32_t width, int32_t height ) {

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		bool watched = false;

		if ( one.live_version == 0 || !one.shown )
			continue;

		for ( int32_t i = 0; i < drawer.looks.count ( ) && !watched; i++ )
			watched = drawer.looks [ i ].finish.used == gpu::frame_number ( drawer.on ) && materials_names ( drawer, drawer.looks [ i ], one.path );

		if ( !watched )
			continue;

		one.used = drawer.turn;
		sights_whole ( one.sight, static_cast < float > ( width ), static_cast < float > ( height ) );

	}

}

void graphics::materials_rename ( const mesh_drawer& drawer, int32_t paint, const picture_cache& cache, models::material& look ) {

	for ( int32_t p = 0; p < MATERIAL_COVER; p++ )
		if ( materials_shows ( p ) && pictures_owner_shows ( cache, look.pictures [ p ] ) )
			look.pictures [ p ] = pictures_owner_name ( cache, look.pictures [ p ] );

	if ( paint < 0 )
		return;

	for ( models::material& layer : look.over )
		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			if ( materials_shows ( p ) && pictures_owner_shows ( cache, layer.pictures [ p ] ) )
				layer.pictures [ p ] = pictures_owner_name ( cache, layer.pictures [ p ] );

	for ( const paint_picture& one : drawer.paints [ paint ].program.pictures ) {

		stock::text shown = paints_picture ( look, one );
		bool set = false;

		if ( !one.shown || !pictures_owner_shows ( cache, shown ) )
			continue;

		shown = pictures_owner_name ( cache, shown );

		for ( models::material_knob& knob : look.knobs ) {

			if ( knob.name != one.name )
				continue;

			knob.picture = shown;
			set = true;

		}

		if ( !set )
			look.knobs.push ( models::material_knob { .name = one.name, .picture = shown } );

	}

}

stock::name graphics::materials_owned ( mesh_drawer& drawer, stock::name path, const picture_cache& cache ) {

	int32_t base = materials_file ( drawer, path );
	bool named = false;

	if ( base < 0 || drawer.looks [ base ].failed || drawer.looks [ base ].finished )
		return path;

	uint64_t key = drawer.looks [ base ].version;

	for ( const stock::text& name : cache.owners [ cache.owner ].names ) {

		named = named || materials_names ( drawer, drawer.looks [ base ], stock::name ( name ) );
		key = stock::hash_bytes ( name.get ( ), name.size ( ), key );

	}

	if ( !named )
		return path;

	stock::name own ( pictures_owner_name ( cache, stock::text ( path.get ( ) ) ).get ( ) );

	if ( materials_slot ( drawer, own ) < 0 ) {

		material_slot made;

		if ( !materials_room ( drawer ) )
			return path;

		made.path = own;
		materials_add ( drawer, made );
		drawer.loads++;

	}

	material_slot& slot = drawer.looks [ materials_slot ( drawer, own ) ];

	slot.finish.used = gpu::frame_number ( drawer.on );

	if ( slot.owned == key )
		return own;

	const material_slot& from = drawer.looks [ materials_slot ( drawer, path ) ];
	models::material look = from.look;

	materials_rename ( drawer, from.paint, cache, look );
	materials_wear ( drawer, slot, look );
	slot.owned = key;
	slot.sent = false;
	givens_forget ( drawer );

	return own;

}

bool graphics::materials_upload ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;
	uint64_t blowing = wind_key ( drawer.wind, drawer.origin [ 1 ] );
	uint64_t key = stock::hash_bytes ( drawer.shared.data ( ), static_cast < int64_t > ( drawer.shared.count ( ) ) * static_cast < int64_t > ( sizeof ( models::material_shared ) ) );

	for ( material_slot& one : drawer.looks ) {

		bool moved = one.sway + one.flutter > 0.0f && one.wind_key != blowing;
		bool same = one.sent && ( !one.linked || one.shared_key == key );

		if ( one.failed || ( same && !moved ) )
			continue;

		material_buffer values;

		one.wind_key = blowing;

		if ( same ) {

			wind_values_of ( drawer.wind, one.sway, one.flutter, values.wind, drawer.origin [ 1 ] );
			one.told.wind = values.wind;
			fine =gpu::upload_to_buffer ( list, one.values, MATERIALS_VALUE_BYTES, &values.wind, WIND_VALUE_BYTES ) && fine;

			continue;

		}

		models::material look = one.look;

		models::material_share ( look, drawer.shared.data ( ), drawer.shared.count ( ) );
		models::material_share ( look, one.given.data ( ), one.given.count ( ) );
		one.shared_key = key;
		one.sway = look.sway;
		one.flutter = look.flutter;
		materials_values ( look, values.look );
		wind_values_of ( drawer.wind, one.sway, one.flutter, values.wind, drawer.origin [ 1 ] );
		one.told = values;
		one.sent = materials_send ( drawer, list, &values, MATERIALS_BUFFER_BYTES, one.values );

		if ( one.paint >= 0 && drawer.paints [ one.paint ].program.value_bytes > 0 ) {

			paints_values ( drawer.paints [ one.paint ].program, look, drawer.paint_bytes );

			if ( one.paint_room != drawer.paint_bytes.count ( ) ) {

				gpu::buffer_destroy ( drawer.on, one.paint_values );
				one.paint_values = gpu::buffer ( );
				one.paint_room = drawer.paint_bytes.count ( );
				one.painted_version = 0;

			}

			one.sent = materials_send ( drawer, list, drawer.paint_bytes.data ( ), drawer.paint_bytes.count ( ), one.paint_values ) && one.sent;

		}

		if ( one.paint >= 0 && drawer.paints [ one.paint ].program.asked.layered ) {

			layering_values over;

			layering_values_of ( look, over );
			one.sent = materials_send ( drawer, list, &over, LAYERING_VALUE_BYTES, one.over_values ) && one.sent;

		}

		fine = fine && one.sent;

	}

	return fine;

}

bool graphics::materials_send ( mesh_drawer& drawer, gpu::commands list, const void* from, int32_t size, gpu::buffer& into ) {

	if ( !into.value ) {

		gpu::buffer_desc desc;

		desc.size = size;
		desc.uses = GPU_BUFFER_UNIFORM | GPU_BUFFER_COPY_TARGET;
		desc.name = "material values";
		into = gpu::buffer_make ( drawer.on, desc );

	}

	return into.value && gpu::upload_to_buffer ( list, into, 0, from, size );

}

int32_t graphics::materials_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( material_slot& one : drawer.looks ) {

		if ( one.files.find ( path ) < 0 )
			continue;

		materials_fill ( drawer, one );
		done++;

	}

	int32_t painted = paints_reload ( drawer, path );

	if ( done + painted > 0 )
		givens_forget ( drawer );

	for ( material_slot& one : drawer.looks )
		one.sent = one.sent && ( painted == 0 || one.paint < 0 );

	return done + painted;

}

void graphics::materials_end ( mesh_drawer& drawer ) {

	finishes_end ( drawer );

	for ( const material_slot& one : drawer.looks )
		materials_drop ( drawer, one );

	gpu::buffer_destroy ( drawer.on, drawer.plain_values );
	gpu::buffer_destroy ( drawer.on, drawer.thin_values );
	gpu::buffer_destroy ( drawer.on, drawer.card_values );

}

bool graphics::materials_glass ( const mesh_drawer& drawer, stock::name path ) {

	const material_slot* look = materials_find ( drawer, path );

	return look && models::material_glass ( look->look );

}

int32_t graphics::materials_blend ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( look && look->look.blend == models::material_blend::SOLID && !models::material_solid ( look->look ) )
		return MESH_BLEND_ALPHA;

	return look ? static_cast < int32_t > ( look->look.blend ) : item.blend;

}

bool graphics::materials_wall ( const mesh_drawer& drawer, stock::name path ) {

	const material_slot* look = materials_find ( drawer, path );

	return path.empty ( ) || ( look && look->paint < 0 && models::material_solid ( look->look ) && look->look.cutout <= 0.0f && look->sway + look->flutter <= 0.0f && look->shift < 0 );

}

uint64_t graphics::materials_walls ( const mesh_drawer& drawer, const solid_batch& standing, stock::list < bool >& out ) {

	uint64_t key = 1;

	out.clear ( );
	out.push ( true );

	for ( int32_t m = 1; m < standing.materials.count ( ); m++ ) {

		bool wall = materials_wall ( drawer, standing.materials [ m ] );

		out.push ( wall );
		key = key * 31 + ( wall ? 2 : 1 );

	}

	return key;

}

bool graphics::materials_mirrored ( const mesh_item& item ) {

	stock::vector3 across = { item.model [ 0 ], item.model [ 1 ], item.model [ 2 ] };
	stock::vector3 up = { item.model [ 4 ], item.model [ 5 ], item.model [ 6 ] };
	stock::vector3 forward = { item.model [ 8 ], item.model [ 9 ], item.model [ 10 ] };

	return stock::dot ( stock::cross ( across, up ), forward ) < 0.0f;

}

int32_t graphics::materials_sides ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );
	bool closed = !item.file.empty ( ) || ( item.shape != solid::PLANE && item.shape != solid::CARD );

	return static_cast < int32_t > ( look && closed && !materials_mirrored ( item ) ? look->look.sides : models::material_sides::BOTH );

}

void graphics::materials_pictures ( const mesh_drawer& drawer, const material_slot* from, gpu::texture* out ) {

	const gpu::texture plain [ MESH_MATERIAL_PICTURES ] = { drawer.white, drawer.flat, drawer.white, drawer.white, drawer.white };

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		out [ p ] = from ? picturing_found ( drawer, from->pictures [ p ], materials_shows ( p ) ) : gpu::texture ( );

		if ( !out [ p ].value )
			out [ p ] = plain [ p ];

	}

	if ( from && from->finish.color.value && !from->finish.wanted ) {

		out [ 0 ] = from->finish.color;
		out [ 2 ] = from->finish.surface;

	}

}

gpu::bind_set graphics::materials_set ( mesh_drawer& drawer, stock::name path, bool casters_only ) {

	material_slot& from = drawer.looks [ materials_at ( drawer, path ) ];
	gpu::texture pictures [ MESH_MATERIAL_PICTURES ];

	materials_pictures ( drawer, &from, pictures );

	gpu::sampler filter = picturing_filter ( drawer, from.pictures [ 0 ], from.look.edges == models::material_edges::CLAMP, casters_only );

	if ( casters_only && holes_paint ( drawer, path ) >= 0 )
		return materials_set ( drawer, path, false );

	if ( !casters_only && materials_paint ( drawer, path ) >= 0 )
		return paints_set ( drawer, from, pictures, filter );

	if ( casters_only )
		return shadows_material ( drawer, pictures [ 0 ], from.values, filter );

	return meshes_material_set ( drawer, pictures, from.values, filter );

}

bool graphics::materials_sets ( mesh_drawer& drawer, const solid_batch& of, bool casters_only ) {

	stock::list < gpu::bind_set >& out = drawer.kept_looks;

	out.clear ( );
	drawer.kept_pipelines.clear ( );

	for ( int32_t m = 0; m < stock::max ( of.materials.count ( ), 1 ); m++ ) {

		const material_slot* look = m > 0 ? materials_find ( drawer, of.materials [ m ] ) : nullptr;

		if ( look && !models::material_solid ( look->look ) ) {

			out.push ( gpu::bind_set ( ) );
			drawer.kept_pipelines.push ( gpu::pipeline ( ) );

			continue;

		}

		out.push ( look ? materials_set ( drawer, look->path, casters_only ) : meshes_plain_set ( drawer, casters_only ) );
		drawer.kept_pipelines.push ( casters_only ? holes_take ( drawer, look ? holes_paint ( drawer, look->path ) : -1, hole_kind::STANDING ) : paints_take ( drawer, look ? materials_paint ( drawer, look->path ) : -1, drawer.standing.mesh ) );

		if ( !out.back ( ).value )
			return false;

	}

	return true;

}