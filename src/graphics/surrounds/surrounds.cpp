#include "graphics/surrounds/surrounds.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "graphics/notes/notes.h"
#include "graphics/shaders/shaders.h"
#include "graphics/skies/skies.h"
#include "gpu/drawing/drawing.h"
#include "image/resize/resize.h"
#include "tools/profiler/marks/marks.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::surrounds_source =
	"[pass] texture2d_array surround_faces;\n"
	"\n"
	"float2 surround_place ( float3 way ) {\n"
	"\treturn float2 ( atan2 ( way.x, -way.z ) * 0.15915494 + 0.5, acos ( clamp ( way.y, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"}\n"
	"\n"
	"float3 surround_face ( float3 way ) {\n"
	"\tfloat3 size = abs ( way );\n"
	"\tfloat3 seen = way.z > 0.0 ? float3 ( -way.x, -way.y, 4.0 ) : float3 ( way.x, -way.y, 5.0 );\n"
	"\tfloat ahead = size.z;\n"
	"\tif ( size.x >= size.y && size.x >= size.z ) {\n"
	"\t\tseen = way.x > 0.0 ? float3 ( way.z, -way.y, 0.0 ) : float3 ( -way.z, -way.y, 1.0 );\n"
	"\t\tahead = size.x;\n"
	"\t} else if ( size.y >= size.z ) {\n"
	"\t\tseen = way.y > 0.0 ? float3 ( way.x, -way.z, 2.0 ) : float3 ( way.x, way.z, 3.0 );\n"
	"\t\tahead = size.y;\n"
	"\t}\n"
	"\tfloat2 at = clamp ( seen.xy / ahead * 0.5 + 0.5, float2 ( 0.00390625 ), float2 ( 0.99609375 ) );\n"
	"\treturn sample_level ( surround_faces, sky_panorama_filter, float3 ( at, seen.z ), 0 ).rgb;\n"
	"}\n"
	"\n"
	"pixel float4 surround_whole_pixel ( sky_to_pixel from ) {\n"
	"\tfloat2 at = float2 ( from.at.x, -from.at.y ) * 0.5 + 0.5;\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 4; i++ )\n"
	"\t\tsum += surround_face ( air_toward ( at + ( float2 ( float ( i % 2 ), float ( i / 2 ) ) - 0.5 ) * float2 ( 0.001953125, 0.00390625 ) ) );\n"
	"\treturn float4 ( sum * 0.25, 1 );\n"
	"}\n"
	"\n"
	"pixel float4 surround_lit_pixel ( sky_to_pixel from ) {\n"
	"\tfloat3 facing = air_toward ( float2 ( from.at.x, -from.at.y ) * 0.5 + 0.5 );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 128; i++ ) {\n"
	"\t\tfloat3 way = air_toward ( float2 ( ( float ( i % 16 ) + 0.5 ) / 16.0, ( float ( i / 16 ) + 0.5 ) / 8.0 ) );\n"
	"\t\tfloat share = max ( dot ( facing, way ), 0.0 ) * sqrt ( max ( 1.0 - way.y * way.y, 0.0 ) );\n"
	"\t\tsum += float4 ( sample_level ( sky_panorama, sky_panorama_filter, surround_place ( way ), 4 ).rgb, 1.0 ) * share;\n"
	"\t}\n"
	"\treturn sum / sum.a;\n"
	"}\n";

bool graphics::surrounds_begin ( surround_shelf& shelf, gpu::device on ) {

	const char* entries [ SURROUNDS_BRUSHES ] = { "surround_whole_pixel", "air_smaller_pixel", "air_rough_pixel", "surround_lit_pixel" };
	stock::writer source;
	shade::result vertex;
	gpu::sampler_desc filter;
	gpu::texture_desc desc;

	shelf = surround_shelf ( );
	shelf.on = on;
	source.add ( skies_head_source ).add ( air_source ).add ( surrounds_source );

	bool fine = shaders_compile ( source.get ( ), "sky_vertex", vertex, shelf.problem );

	filter.v = gpu::address::CLAMP;
	filter.name = "surrounds";
	desc.width = SURROUNDS_SIDE;
	desc.height = SURROUNDS_SIDE;
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET;
	desc.name = "depth around";
	shelf.vertex = fine ? shaders_make ( on, vertex ) : gpu::shader ( );
	shelf.faces_slot = shaders_binding ( vertex.reflect, "surround_faces" );
	shelf.filter = gpu::sampler_make ( on, filter );
	shelf.depth = gpu::texture_make ( on, desc );
	desc.kind = gpu::texture_kind::FLAT_ARRAY;
	desc.layers = SURROUNDS_FACES;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.name = "sides around";
	shelf.faces = gpu::texture_make ( on, desc );

	fine = shelf.vertex.value && shelf.filter.value && shelf.depth.value && shelf.faces.value;

	for ( int32_t i = 0; fine && i < SURROUNDS_BRUSHES; i++ )
		fine = air_brush_make ( on, shelf.vertex, vertex, source.get ( ), entries [ i ], shelf.brushes [ i ], shelf.problem );

	for ( int32_t i = 0; fine && i < SURROUNDS_FACES; i++ ) {

		gpu::view_desc side;

		side.of = shelf.faces;
		side.first_layer = i;
		side.layers = 1;
		shelf.sides [ i ] = gpu::view_make ( on, side );
		fine = shelf.sides [ i ].value != 0;

	}

	shelf.seen = fine ? surrounds_set ( shelf, 0, shelf.sides [ 0 ] ) : gpu::bind_set ( );

	if ( shelf.seen.value )
		return true;

	stock::text problem = shelf.problem.empty ( ) ? stock::text ( "the pictures or shaders of what surrounds a place could not be made" ) : shelf.problem;

	surrounds_end ( shelf );
	shelf.problem = problem;

	return false;

}

void graphics::surrounds_slot_drop ( surround_shelf& shelf, surround_slot& which ) {

	for ( int32_t i = 0; i < SURROUNDS_MIPS; i++ ) {

		gpu::bind_set_destroy ( shelf.on, which.smaller [ i ] );
		gpu::view_destroy ( shelf.on, which.levels [ i ] );

	}

	for ( gpu::view one : which.roughs )
		gpu::view_destroy ( shelf.on, one );

	gpu::bind_set_destroy ( shelf.on, which.spread );
	gpu::bind_set_destroy ( shelf.on, which.gathered );
	gpu::view_destroy ( shelf.on, which.lit );
	gpu::view_destroy ( shelf.on, which.whole );
	which = surround_slot ( );

}

void graphics::surrounds_end ( surround_shelf& shelf ) {

	for ( surround_slot& one : shelf.slots )
		surrounds_slot_drop ( shelf, one );

	for ( gpu::view one : shelf.sides )
		gpu::view_destroy ( shelf.on, one );

	for ( const air_brush& one : shelf.brushes )
		air_brush_end ( shelf.on, one );

	gpu::bind_set_destroy ( shelf.on, shelf.seen );
	gpu::texture_destroy ( shelf.on, shelf.faces );
	gpu::texture_destroy ( shelf.on, shelf.depth );
	gpu::texture_destroy ( shelf.on, shelf.pictures );
	gpu::shader_destroy ( shelf.on, shelf.vertex );
	gpu::sampler_destroy ( shelf.on, shelf.filter );
	shelf = surround_shelf ( );

}

gpu::view graphics::surrounds_view ( const surround_shelf& shelf, int32_t layer, int32_t mip, int32_t mips ) {

	gpu::view_desc desc;

	desc.of = shelf.pictures;
	desc.first_layer = layer;
	desc.layers = 1;
	desc.first_mip = mip;
	desc.mips = mips;

	return gpu::view_make ( shelf.on, desc );

}

gpu::bind_set graphics::surrounds_set ( const surround_shelf& shelf, int32_t brush, gpu::view from ) {

	gpu::bind_item items [ 3 ];

	items [ 0 ].slot = shelf.brushes [ brush ].picture;
	items [ 0 ].picture = from;
	items [ 1 ].slot = shelf.brushes [ brush ].filter;
	items [ 1 ].filter = shelf.filter;
	items [ 2 ].slot = shelf.faces_slot;
	items [ 2 ].picture = gpu::texture_view ( shelf.on, shelf.faces );

	return from.value ? gpu::bind_set_make ( shelf.on, shelf.brushes [ brush ].layouts [ 1 ], items, 3 ) : gpu::bind_set ( );

}

bool graphics::surrounds_slot_make ( surround_shelf& shelf, int32_t at ) {

	surround_slot& made = shelf.slots [ at ];
	bool fine = true;

	for ( int32_t i = 0; fine && i < SURROUNDS_MIPS; i++ ) {

		made.levels [ i ] = surrounds_view ( shelf, at, i, 1 );

		if ( i > 0 )
			made.smaller [ i ] = surrounds_set ( shelf, 1, made.levels [ i - 1 ] );

		fine = made.levels [ i ].value && ( i == 0 || made.smaller [ i ].value );

	}

	for ( int32_t i = 0; fine && i < SURROUNDS_ROUGHS; i++ ) {

		made.roughs [ i ] = surrounds_view ( shelf, shelf.room + at, i + 1, 1 );
		fine = made.roughs [ i ].value != 0;

	}

	made.lit = surrounds_view ( shelf, shelf.room * 2 + at, SURROUNDS_LIT_MIP, 1 );
	made.whole = surrounds_view ( shelf, at, 0, SURROUNDS_MIPS );
	made.spread = surrounds_set ( shelf, 2, made.whole );
	made.gathered = surrounds_set ( shelf, 3, made.whole );

	return fine && made.lit.value && made.spread.value && made.gathered.value;

}

bool graphics::surrounds_grow ( mesh_drawer& drawer, int32_t room ) {

	surround_shelf& shelf = drawer.surrounds;
	stock::list < uint64_t > ids;
	gpu::texture_desc desc;

	desc.kind = gpu::texture_kind::FLAT_ARRAY;
	desc.width = AIR_PANORAMA_WIDE;
	desc.height = AIR_PANORAMA_WIDE / 2;
	desc.mips = SURROUNDS_MIPS;
	desc.layers = room * SURROUNDS_PARTS;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_TARGET;
	desc.name = "surrounds";

	gpu::texture made = gpu::texture_make ( drawer.on, desc );

	if ( !made.value )
		return false;

	for ( surround_slot& one : shelf.slots ) {

		ids.push ( one.id );
		surrounds_slot_drop ( shelf, one );

	}

	meshes_lamp_sets_drop ( drawer );
	gpu::texture_destroy ( drawer.on, shelf.pictures );
	shelf.pictures = made;
	shelf.room = room;
	shelf.current = -1;
	shelf.slots.clear ( );

	for ( int32_t i = 0; i < room; i++ ) {

		shelf.slots.push ( surround_slot ( ) ).id = i < ids.count ( ) ? ids [ i ] : 0;

		if ( !surrounds_slot_make ( shelf, i ) )
			return false;

	}

	return true;

}

int32_t graphics::surrounds_slot_of ( surround_shelf& shelf, uint64_t id ) {

	int32_t oldest = 0;

	for ( int32_t i = 0; i < shelf.slots.count ( ); i++ ) {

		if ( shelf.slots [ i ].id == id )
			return i;

		if ( shelf.slots [ i ].used < shelf.slots [ oldest ].used )
			oldest = i;

	}

	surround_slot& taken = shelf.slots [ oldest ];

	taken.id = id;
	taken.known = false;
	taken.refused = false;
	taken.busy = false;

	if ( shelf.current == oldest )
		shelf.current = -1;

	return oldest;

}

float graphics::surrounds_away ( const surround_item& one ) {

	float sum = 0.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		float out = stock::max ( stock::abs ( one.inward [ i * 4 + 3 ] ) - 1.0f, 0.0f ) * one.half [ i ];

		sum += out * out;

	}

	return sum;

}

int32_t graphics::surrounds_others ( const surround_shelf& shelf ) {

	int32_t count = 0;

	for ( const surround_slot& slot : shelf.slots ) {

		bool other = slot.used > 0 && shelf.uses - slot.used < SURROUNDS_PATIENCE;

		for ( const surround_room& one : shelf.rooms )
			other = other && one.of.id != slot.id;

		count += other ? 1 : 0;

	}

	return count;

}

bool graphics::surrounds_choose ( mesh_drawer& drawer, const stock::list < surround_item >& from, uint32_t sees ) {

	surround_shelf& shelf = drawer.surrounds;
	int32_t room = stock::max ( shelf.room, SURROUNDS_ROOM );

	shelf.rooms.clear ( );

	for ( const surround_item& one : from ) {

		int32_t at = shelf.rooms.count ( );

		while ( at > 0 && surrounds_away ( shelf.rooms [ at - 1 ].of ) > surrounds_away ( one ) )
			at--;

		if ( at >= SURROUNDS_MOST )
			continue;

		if ( shelf.rooms.count ( ) == SURROUNDS_MOST )
			shelf.rooms.pop ( );

		shelf.rooms.push ( surround_room ( ) );

		for ( int32_t i = shelf.rooms.count ( ) - 1; i > at; i-- )
			shelf.rooms [ i ] = shelf.rooms [ i - 1 ];

		shelf.rooms [ at ].of = one;

		if ( sees != BATCH_LAYERS_ALL )
			shelf.rooms [ at ].of.id = stock::hash_bytes ( &sees, 4, one.id );

	}

	int32_t wanted = stock::min ( shelf.rooms.count ( ) + surrounds_others ( shelf ), SURROUNDS_SLOTS_MOST );

	while ( room < wanted )
		room *= 2;

	if ( room != shelf.room && !surrounds_grow ( drawer, room ) )
		return false;

	for ( int32_t i = 1; i < shelf.rooms.count ( ); i++ ) {

		surround_room moved = shelf.rooms [ i ];
		float size = moved.of.half [ 0 ] * moved.of.half [ 1 ] * moved.of.half [ 2 ];
		int32_t at = i;

		while ( at > 0 && shelf.rooms [ at - 1 ].of.half [ 0 ] * shelf.rooms [ at - 1 ].of.half [ 1 ] * shelf.rooms [ at - 1 ].of.half [ 2 ] > size ) {

			shelf.rooms [ at ] = shelf.rooms [ at - 1 ];
			at--;

		}

		shelf.rooms [ at ] = moved;

	}

	shelf.uses++;

	for ( surround_room& one : shelf.rooms ) {

		one.slot = surrounds_slot_of ( shelf, one.of.id );
		one.known = shelf.slots [ one.slot ].known;
		shelf.slots [ one.slot ].used = shelf.uses;

	}

	return true;

}

uint64_t graphics::surrounds_key ( const mesh_drawer& drawer, const scene_view& view, const surround_item& one ) {

	const mesh_light& light = view.light;
	const float sky [ 24 ] = { light.sun [ 0 ], light.sun [ 1 ], light.sun [ 2 ], light.sun_color [ 0 ], light.sun_color [ 1 ], light.sun_color [ 2 ], light.ambient [ 0 ], light.ambient [ 1 ], light.ambient [ 2 ], light.sky_top [ 0 ], light.sky_top [ 1 ], light.sky_top [ 2 ], light.sky_horizon [ 0 ], light.sky_horizon [ 1 ], light.sky_horizon [ 2 ], light.sky_ground [ 0 ], light.sky_ground [ 1 ], light.sky_ground [ 2 ], light.sky_light, light.sky_turn, light.sky_intensity, light.sky ? 1.0f : 0.0f, light.air.on ? 1.0f : 0.0f, light.sun_shadows ? 1.0f : 0.0f };
	uint64_t key = stock::hash_bytes ( sky, sizeof ( sky ), stock::hash_bytes ( &light.air.of, sizeof ( air_settings ), drawer.loads + ( view.standing ? view.standing->change : 0 ) ) );
	const uint64_t picture = reinterpret_cast < uint64_t > ( light.sky_picture.at );

	key = stock::hash_bytes ( &picture, 8, key );

	for ( int32_t i = 0; i < 3; i++ ) {

		int64_t at = static_cast < int64_t > ( stock::round ( ( light.origin [ i ] + static_cast < double > ( one.place [ i ] ) ) * MESH_LAMP_PLACE_STEPS ) );

		key = stock::hash_bytes ( &at, 8, key );

	}

	for ( const mesh_lamp& lamp : light.lamps ) {

		int64_t at [ 3 ];
		const float look [ 14 ] = { lamp.range, lamp.color [ 0 ], lamp.color [ 1 ], lamp.color [ 2 ], static_cast < float > ( lamp.kind ), lamp.toward [ 0 ], lamp.toward [ 1 ], lamp.toward [ 2 ], lamp.outer, lamp.inner, lamp.half_wide, lamp.half_high, static_cast < float > ( lamp.form ), static_cast < float > ( lamp.layers ) };

		for ( int32_t i = 0; i < 3; i++ )
			at [ i ] = static_cast < int64_t > ( stock::round ( ( light.origin [ i ] + static_cast < double > ( lamp.position [ i ] ) ) * MESH_LAMP_PLACE_STEPS ) );

		key += stock::hash_bytes ( look, sizeof ( look ), stock::hash_bytes ( at, sizeof ( at ), 1 ) );

	}

	for ( int32_t i = 0; !view.running && i < view.items.count ( ); i++ ) {

		const mesh_item& item = view.items [ i ];
		const uint64_t looks [ 4 ] = { reinterpret_cast < uint64_t > ( item.material.at ), reinterpret_cast < uint64_t > ( item.file.at ), reinterpret_cast < uint64_t > ( item.picture.at ), static_cast < uint64_t > ( item.shape ) };
		int64_t at [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			at [ c ] = static_cast < int64_t > ( stock::round ( ( light.origin [ c ] + static_cast < double > ( item.model [ 12 + c ] ) ) * MESH_LAMP_PLACE_STEPS ) );

		key = stock::hash_bytes ( item.model, 48, stock::hash_bytes ( item.color, 16, stock::hash_bytes ( looks, sizeof ( looks ), stock::hash_bytes ( at, sizeof ( at ), key ) ) ) );

	}

	return key;

}

bool graphics::surrounds_face ( mesh_drawer& drawer, gpu::commands list, const scene_view& view, const surround_item& one, mesh_light& light ) {

	const stock::vector3 ways [ SURROUNDS_FACES ] = { { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } };
	const stock::vector3 ups [ SURROUNDS_FACES ] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
	surround_shelf& shelf = drawer.surrounds;
	stock::vector3 eye = { one.place [ 0 ], one.place [ 1 ], one.place [ 2 ] };
	stock::matrix4 both = stock::perspective ( stock::pi_float * 0.5f, 1.0f, SURROUNDS_NEAR, SURROUNDS_FAR ) * stock::look_at ( eye, eye + ways [ shelf.face ], ups [ shelf.face ] );
	gpu::pass_desc pass;
	float seen [ 16 ];

	stock::bytes_copy ( seen, &both, 64 );
	pass.colors [ 0 ].target = shelf.sides [ shelf.face ];

	for ( int32_t c = 0; c < 4; c++ )
		pass.colors [ 0 ].clear.real [ c ] = view.clear [ c ];

	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, shelf.depth );
	pass.depth.clear.depth = 0.0f;
	pass.width = SURROUNDS_SIDE;
	pass.height = SURROUNDS_SIDE;
	pass.name = "side around";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, SURROUNDS_SIDE, SURROUNDS_SIDE );
	gpu::scissor_set ( list, 0, 0, SURROUNDS_SIDE, SURROUNDS_SIDE );

	bool fine = meshes_draw ( drawer, list, seen, one.place, SURROUNDS_SIDE, light, view.standing, view.items.data ( ), view.items.count ( ) );

	gpu::pass_end ( list );
	shelf.drawn++;

	return fine;

}

void graphics::surrounds_turn ( image::picture& panorama, int32_t steps ) {

	stock::list < uint8_t > line;

	line.resize ( panorama.width * 16 );

	for ( int32_t y = 0; y < panorama.height; y++ ) {

		uint8_t* row = panorama.row ( y );

		for ( int32_t x = 0; x < panorama.width; x++ )
			stock::bytes_copy ( line.data ( ) + x * 16, row + ( ( x + steps ) % panorama.width ) * 16, 16 );

		stock::bytes_copy ( row, line.data ( ), panorama.width * 16 );

	}

}

bool graphics::surrounds_load ( mesh_drawer& drawer, gpu::commands list, const surround_item& one, int32_t at, int32_t steps, stock::text& problem ) {

	surround_shelf& shelf = drawer.surrounds;
	tools::mark_scope loading ( one.picture.get ( ), tools::mark_group::LOAD );
	image::picture plain;
	image::picture small;

	if ( !skies_read ( drawer, one.picture, "room", plain, problem ) )
		return false;

	if ( !image::resize ( plain, AIR_PANORAMA_WIDE, AIR_PANORAMA_WIDE / 2, image::filter::BOX, small ) ) {

		problem = stock::writer ( ).add ( "the room picture " ).add ( one.picture.get ( ) ).add ( " is too large to hold" ).take ( );

		return false;

	}

	surrounds_turn ( small, steps );

	if ( skies_upload ( list, shelf.pictures, 0, small, at ) && surrounds_paint ( shelf, list, shelf.slots [ at ], false ) )
		return true;

	problem = stock::text ( "the room picture could not be sent to the graphics card" );

	return false;

}

bool graphics::surrounds_pictured ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, surround_room& room, bool& went ) {

	surround_shelf& shelf = drawer.surrounds;
	surround_slot& slot = shelf.slots [ room.slot ];
	int32_t steps = static_cast < int32_t > ( stock::round ( room.of.turn / ( 2.0f * stock::pi_float ) * AIR_PANORAMA_WIDE ) ) & ( AIR_PANORAMA_WIDE - 1 );
	uint64_t key = stock::hash_bytes ( &steps, 4, reinterpret_cast < uint64_t > ( room.of.picture.at ) );

	if ( shelf.current == room.slot ) {

		shelf.current = -1;
		shelf.face = 0;

	}

	went = slot.key != key || ( !slot.known && !slot.refused );

	if ( !went )
		return true;

	stock::text problem;

	slot.key = key;
	slot.busy = false;
	slot.known = surrounds_load ( drawer, list, room.of, room.slot, steps, problem );
	slot.refused = !slot.known;
	room.known = slot.known;

	if ( slot.refused )
		notes_say ( drawer.said, problem );

	for ( surround_room& one : light.rooms )
		if ( one.slot == room.slot )
			one.known = slot.known;

	return true;

}

bool graphics::surrounds_paint ( surround_shelf& shelf, gpu::commands list, const surround_slot& slot, bool looked ) {

	float knobs [ AIR_KNOBS ] = { };
	bool fine = !looked || air_brush_draw ( shelf.brushes [ 0 ], list, slot.levels [ 0 ], AIR_PANORAMA_WIDE, shelf.seen, knobs );

	for ( int32_t i = 1; fine && i < SURROUNDS_MIPS; i++ )
		fine = air_brush_draw ( shelf.brushes [ 1 ], list, slot.levels [ i ], AIR_PANORAMA_WIDE >> i, slot.smaller [ i ], knobs );

	for ( int32_t i = 0; fine && i < SURROUNDS_ROUGHS; i++ ) {

		air_rough_knobs ( i, AIR_PANORAMA_WIDE, knobs );
		fine = air_brush_draw ( shelf.brushes [ 2 ], list, slot.roughs [ i ], AIR_ROUGH_WIDE >> i, slot.spread, knobs );

	}

	return fine && air_brush_draw ( shelf.brushes [ 3 ], list, slot.lit, AIR_PANORAMA_WIDE >> SURROUNDS_LIT_MIP, slot.gathered, knobs );

}

bool graphics::surrounds_step ( mesh_drawer& drawer, gpu::commands list, const scene_view& view, mesh_light& light, int32_t which, bool& went ) {

	surround_shelf& shelf = drawer.surrounds;
	surround_room& room = shelf.rooms [ which ];
	surround_slot& slot = shelf.slots [ room.slot ];

	if ( !room.of.picture.empty ( ) )
		return surrounds_pictured ( drawer, list, light, room, went );

	uint64_t key = surrounds_key ( drawer, view, room.of );

	went = room.of.live || slot.busy || !slot.known || slot.key != key;

	if ( !went )
		return true;

	if ( !slot.busy || ( slot.key != key && shelf.face == 0 ) ) {

		slot.busy = true;
		slot.key = key;
		slot.round = 0;

	}

	shelf.current = room.slot;

	if ( !surrounds_face ( drawer, list, view, room.of, light ) )
		return false;

	shelf.face++;

	if ( shelf.face < SURROUNDS_FACES )
		return true;

	shelf.face = 0;
	shelf.current = -1;
	slot.known = true;
	slot.round++;
	slot.busy = slot.round <= room.of.bounces;
	room.known = true;

	for ( surround_room& one : light.rooms )
		one.known = one.known || one.slot == room.slot;

	return surrounds_paint ( shelf, list, slot, true );

}

bool graphics::surrounds_draw ( mesh_drawer& drawer, gpu::commands list, scene_view& view ) {

	surround_shelf& shelf = drawer.surrounds;

	view.light.rooms.clear ( );

	if ( view.surrounds.empty ( ) || view.light.output != MESH_OUTPUT_LIT )
		return true;

	tools::mark_scope marked ( "surrounds", tools::mark_group::PASS );

	if ( ( !shelf.seen.value && !surrounds_begin ( shelf, drawer.on ) ) || !surrounds_choose ( drawer, view.surrounds, view.light.sees ) ) {

		drawer.problem = shelf.problem.empty ( ) ? stock::text ( "the pictures of what surrounds a place do not fit on the graphics card" ) : shelf.problem;

		return false;

	}

	mesh_light light = view.light;
	float finer = drawer.finer;
	int32_t rooms = shelf.rooms.count ( );
	bool fine = meshes_samples ( drawer, 1 );
	int32_t held = -1;
	bool fresh = rooms > 0;

	light.sun_size = 0.0f;
	light.rooms = shelf.rooms;
	drawer.finer = 0.0f;

	for ( int32_t i = 0; i < rooms; i++ ) {

		held = shelf.rooms [ i ].slot == shelf.current ? i : held;
		fresh = fresh && !shelf.rooms [ i ].known;

	}

	bool taken = !fresh && held < 0 && shelf.current >= 0 && shelf.uses - shelf.slots [ shelf.current ].used < SURROUNDS_PATIENCE;

	if ( held < 0 && !taken ) {

		shelf.current = -1;
		shelf.face = 0;

	}

	if ( !fresh ) {

		bool went = false;

		for ( int32_t i = 0; fine && !went && !taken && i < rooms; i++ ) {

			int32_t which = held >= 0 ? held : ( shelf.turn + i ) % rooms;

			fine = surrounds_step ( drawer, list, view, light, which, went );
			shelf.turn = went && shelf.face == 0 ? ( which + 1 ) % rooms : shelf.turn;

		}

	} else {

		for ( int32_t round = 0; fine && round <= SURROUNDS_BOUNCES_MOST; round++ )
			for ( int32_t i = 0; fine && i < rooms; i++ )
				for ( int32_t side = 0; fine && round <= shelf.rooms [ i ].of.bounces && side < SURROUNDS_FACES; side++ ) {

					bool went = false;

					fine = surrounds_step ( drawer, list, view, light, i, went );

				}

	}

	drawer.finer = finer;

	for ( const surround_room& one : shelf.rooms )
		if ( one.known )
			view.light.rooms.push ( one );

	return fine;

}

int64_t graphics::surrounds_bytes ( const mesh_light& light ) {

	return static_cast < int64_t > ( light.rooms.count ( ) ) * SURROUNDS_ROW_FLOATS * 4;

}

void graphics::surrounds_write ( const mesh_drawer& drawer, const mesh_light& light, float* into ) {

	for ( int32_t i = 0; i < light.rooms.count ( ); i++ ) {

		const surround_room& one = light.rooms [ i ];
		float* row = into + i * SURROUNDS_ROW_FLOATS;

		stock::bytes_copy ( row, one.of.inward, 48 );
		stock::bytes_copy ( row + 12, one.of.half, 12 );
		row [ 15 ] = one.of.soft;
		stock::bytes_copy ( row + 16, one.of.place, 12 );
		row [ 19 ] = static_cast < float > ( one.slot );
		row [ 20 ] = one.of.strength;
		row [ 21 ] = one.of.light;
		row [ 22 ] = one.known ? 1.0f : 0.0f;
		row [ 23 ] = static_cast < float > ( drawer.surrounds.room );

	}

}