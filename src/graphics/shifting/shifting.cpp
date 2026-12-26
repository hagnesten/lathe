#include "graphics/shifting/shifting.h"
#include "graphics/herding/herding.h"
#include "graphics/meshes/meshes.h"
#include "graphics/materials/materials.h"
#include "graphics/modeling/modeling.h"
#include "graphics/notes/notes.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "graphics/skinning/skinning.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::shifting_shader_head =
	"struct moving_point {\n"
	"\tfloat3 at;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat3 middle;\n"
	"\tfloat time;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"[material] sampler mesh_picture_filter;\n"
	"\n";

constinit const char* const graphics::shifting_shader_source =
	"[draw] uniform mesh_shift_knobs {\n"
	"\tuint from;\n"
	"\tuint count;\n"
	"\tuint into;\n"
	"\tfloat step;\n"
	"\tfloat3 middle;\n"
	"\tfloat time;\n"
	"\tfloat4 own;\n"
	"\tfloat4 spare;\n"
	"}\n"
	"\n"
	"[pass] buffer < uint2 > mesh_shift_points;\n"
	"[pass] rw_buffer < uint2 > mesh_shift_into;\n"
	"\n"
	"compute ( 64, 1, 1 ) void shift_run ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= mesh_shift_knobs.count )\n"
	"\t\treturn;\n"
	"\tuint read = mesh_shift_knobs.from + thread.x * 7u;\n"
	"\tuint write = mesh_shift_knobs.into + thread.x * 7u;\n"
	"\tfloat4 first = as_float ( uint4 ( mesh_shift_points [ read ], mesh_shift_points [ read + 1u ] ) );\n"
	"\tfloat4 second = as_float ( uint4 ( mesh_shift_points [ read + 2u ], mesh_shift_points [ read + 3u ] ) );\n"
	"\tfloat4 third = as_float ( uint4 ( mesh_shift_points [ read + 4u ], mesh_shift_points [ read + 5u ] ) );\n"
	"\tfloat3 still = first.xyz;\n"
	"\tfloat3 facing = float3 ( first.w, second.xy );\n"
	"\tfloat3 along = third.xyz - facing * dot ( facing, third.xyz );\n"
	"\tif ( dot ( along, along ) < 0.000001 )\n"
	"\t\talong = cross ( facing, abs ( facing.y ) < 0.9 ? float3 ( 0, 1, 0 ) : float3 ( 1, 0, 0 ) );\n"
	"\talong = normalize ( along );\n"
	"\tfloat3 over = cross ( facing, along );\n"
	"\tmoving_point place;\n"
	"\tplace.at = still;\n"
	"\tplace.normal = facing;\n"
	"\tplace.uv = second.zw;\n"
	"\tplace.middle = mesh_shift_knobs.middle;\n"
	"\tplace.time = mesh_shift_knobs.time;\n"
	"\tplace.own = mesh_shift_knobs.own;\n"
	"\tfloat3 here = move ( place );\n"
	"\tplace.at = still + along * mesh_shift_knobs.step;\n"
	"\tfloat3 ahead = ( move ( place ) - here ) / mesh_shift_knobs.step;\n"
	"\tplace.at = still + over * mesh_shift_knobs.step;\n"
	"\tfloat3 aside = ( move ( place ) - here ) / mesh_shift_knobs.step;\n"
	"\tfloat3 turned = cross ( ahead, aside );\n"
	"\tif ( dot ( turned, turned ) > 0.000001 ) {\n"
	"\t\tfacing = normalize ( turned );\n"
	"\t\talong = normalize ( ahead );\n"
	"\t}\n"
	"\tmesh_shift_into [ write ] = as_uint ( here.xy );\n"
	"\tmesh_shift_into [ write + 1u ] = as_uint ( float2 ( here.z, facing.x ) );\n"
	"\tmesh_shift_into [ write + 2u ] = as_uint ( facing.yz );\n"
	"\tmesh_shift_into [ write + 3u ] = as_uint ( second.zw );\n"
	"\tmesh_shift_into [ write + 4u ] = as_uint ( along.xy );\n"
	"\tmesh_shift_into [ write + 5u ] = as_uint ( float2 ( along.z, third.w ) );\n"
	"\tmesh_shift_into [ write + 6u ] = mesh_shift_points [ read + 6u ];\n"
	"}\n";

bool graphics::shifting_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	path = stock::text ( name );

	if ( waters_code ( path, source ) )
		return true;

	if ( !( path == SHIFTING_BUILT_IN ) )
		return paints_file_read ( *static_cast < paint_program* > ( context ), path, source );

	source = stock::text ( shifting_shader_head );

	return true;

}

bool graphics::shifting_compile ( const stock::text& root, const stock::text& code, paint_program& out ) {

	shade::request asked;
	stock::text source = stock::writer ( ).add ( "import \"" SHIFTING_BUILT_IN "\";\nimport \"" ).add ( code ).add ( "\";\n" ).add ( shifting_shader_source ).take ( );

	out = paint_program ( );
	out.root = root;
	out.asked.code = code;
	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = "shift_run";
	asked.reader = shifting_read;
	asked.reader_context = &out;
	asked.guarded = true;

	if ( shade::compile ( asked, out.made ) )
		return paints_learn ( out );

	paints_say ( out, code, asked.file );

	return false;

}

void graphics::shifting_add ( const paint_program& from, paint_program& into ) {

	int32_t knobs = into.knobs.count ( );
	int32_t pictures = into.pictures.count ( );

	for ( const stock::text& file : from.files )
		if ( into.files.find ( file ) < 0 )
			into.files.push ( file );

	for ( const paint_knob& one : from.knobs ) {

		bool known = false;

		for ( int32_t i = 0; i < knobs; i++ )
			known = known || into.knobs [ i ].name == one.name;

		if ( !known )
			into.knobs.push ( one );

	}

	for ( const paint_picture& one : from.pictures ) {

		bool known = false;

		for ( int32_t i = 0; i < pictures; i++ )
			known = known || into.pictures [ i ].name == one.name;

		if ( !known )
			into.pictures.push ( one );

	}

	if ( into.problem.empty ( ) )
		into.problem = from.problem;

}

void graphics::shifting_clear ( mesh_drawer& drawer, shift_slot& which ) {

	gpu::pipeline_destroy ( drawer.on, which.pipeline );
	gpu::shader_destroy ( drawer.on, which.code );

	for ( gpu::bind_layout& one : which.layouts ) {

		gpu::bind_layout_destroy ( drawer.on, one );
		one = gpu::bind_layout ( );

	}

	which.pipeline = gpu::pipeline ( );
	which.code = gpu::shader ( );

}

void graphics::shifting_fill ( mesh_drawer& drawer, shift_slot& into ) {

	shift_slot made;

	made.file = into.file;

	if ( shifting_compile ( drawer.content_root, into.file, made.program ) ) {

		const shade::reflection* stage = &made.program.made.reflect;
		gpu::pipeline_desc desc;

		made.code = shaders_make ( drawer.on, made.program.made );

		if ( made.code.value && shaders_layouts ( drawer.on, &stage, 1, made.layouts ) ) {

			desc.compute = made.code;
			desc.layout_count = 3;

			for ( int32_t i = 0; i < 3; i++ )
				desc.layouts [ i ] = made.layouts [ i ];

			desc.draw_data_size = SHIFTING_KNOBS;
			desc.name = "moved points";
			made.pipeline = gpu::pipeline_make ( drawer.on, desc );

		}

		if ( !made.pipeline.value )
			made.program.problem = stock::writer ( ).add ( into.file ).add ( ": the graphics card refused it" ).take ( );

	}

	notes_say ( drawer.said, made.program.problem );

	if ( made.pipeline.value ) {

		shifting_clear ( drawer, into );
		into = stock::move ( made );

	} else {

		shifting_clear ( drawer, made );
		into.program.files = stock::move ( made.program.files );
		into.program.problem = stock::move ( made.program.problem );

	}

}

int32_t graphics::shifting_file ( mesh_drawer& drawer, const models::material& look ) {

	shift_state& state = drawer.shifting;

	if ( look.moving.empty ( ) )
		return -1;

	for ( int32_t i = 0; i < state.slots.count ( ); i++ )
		if ( state.slots [ i ].file == look.moving )
			return i;

	if ( state.slots.count ( ) >= SHIFTING_MOST ) {

		notes_limit ( drawer.said, SHIFTING_MOST, "files of code that moves points" );

		return -1;

	}

	shift_slot made;

	made.file = look.moving;
	shifting_fill ( drawer, made );
	state.slots.push ( stock::move ( made ) );

	return state.slots.count ( ) - 1;

}

void graphics::shifting_gather ( mesh_drawer& drawer, const material_slot& look ) {

	if ( look.shift < 0 )
		return;

	for ( const paint_picture& one : drawer.shifting.slots [ look.shift ].program.pictures )
		picturing_file ( drawer, stock::name ( paints_picture ( look.look, one ) ), one.shown, look.look.packing );

}

const graphics::material_slot* graphics::shifting_moves ( const mesh_drawer& drawer, stock::name material ) {

	const material_slot* look = materials_find ( drawer, material );

	return look && look->shift >= 0 && drawer.shifting.slots [ look->shift ].pipeline.value ? look : nullptr;

}

uint64_t graphics::shifting_key ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = item.file.empty ( ) || item.sheet.get ( ) ? nullptr : shifting_moves ( drawer, item.material );

	if ( !look )
		return 0;

	const uint64_t names [ 3 ] = { reinterpret_cast < uint64_t > ( item.file.at ), reinterpret_cast < uint64_t > ( item.material.at ), look->version };
	uint64_t key = stock::hash_bytes ( names, sizeof ( names ), 14695981039346656037ull );

	key = stock::hash_bytes ( &item.model [ 12 ], 12, stock::hash_bytes ( item.own, sizeof ( item.own ), key ) );
	key = stock::hash_bytes ( item.weights.data ( ), static_cast < int64_t > ( item.weights.count ( ) ) * 4, stock::hash_bytes ( &drawer.shifting.time, 4, key ) );

	return ( item.weights.empty ( ) ? key : stock::hash_bytes ( &item.clip_time, 4, key ) ) | 2;

}

float graphics::shifting_reach ( const mesh_drawer& drawer, stock::name material ) {

	const material_slot* look = shifting_moves ( drawer, material );

	return look ? look->look.moving_reach : 0.0f;

}

int64_t graphics::shifting_wanted ( mesh_drawer& drawer, const mesh_item* items, int32_t count ) {

	int64_t wanted = 0;

	if ( drawer.shifting.slots.empty ( ) )
		return 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t look = items [ i ].file.empty ( ) ? -1 : materials_slot ( drawer, items [ i ].material );
		int32_t slot = look >= 0 && drawer.looks [ look ].shift >= 0 ? modeling_find ( drawer, items [ i ].file ) : -1;

		if ( slot < 0 )
			continue;

		const mesh_model_slot& file = drawer.files [ slot ];

		wanted += gpu::buffer_about ( drawer.on, file.points )->size;
		wanted += file.skinning.skinned ? gpu::buffer_about ( drawer.on, file.skinning.bound )->size : 0;

	}

	return wanted;

}

bool graphics::shifting_turn ( mesh_drawer& drawer, int64_t wanted ) {

	shift_state& state = drawer.shifting;
	int64_t most = static_cast < int64_t > ( SHIFTING_POINTS_MOST ) * SHIFTING_POINT_BYTES;
	int64_t room = stock::max < int64_t > ( state.room, SHIFTING_POINTS_LEAST * SHIFTING_POINT_BYTES );

	state.spots.clear ( );
	state.used = 0;
	state.moved = 0;

	for ( int32_t i = state.looks.count ( ) - 1; i >= 0; i-- ) {

		if ( gpu::frame_number ( drawer.on ) - state.looks [ i ].used <= 120 )
			continue;

		gpu::buffer_destroy ( drawer.on, state.looks [ i ].values );
		state.looks.remove_fast ( i );

	}

	if ( wanted > most )
		notes_limit ( drawer.said, SHIFTING_POINTS_MOST, "points moved by code in a frame" );

	while ( room < wanted && room < most )
		room = stock::min ( room * 2, most );

	if ( wanted == 0 || room == state.room )
		return true;

	gpu::buffer_desc desc;

	gpu::buffer_destroy ( drawer.on, state.points );
	desc.size = room;
	desc.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE;
	desc.name = "moved points";
	state.points = gpu::buffer_make ( drawer.on, desc );
	state.room = state.points.value ? room : 0;

	return state.points.value != 0;

}

gpu::buffer graphics::shifting_values ( mesh_drawer& drawer, gpu::commands list, const material_slot& from, const paint_program& program ) {

	shift_state& state = drawer.shifting;
	models::material look = from.look;
	int32_t at = 0;

	while ( at < state.looks.count ( ) && !( state.looks [ at ].material == from.path ) )
		at++;

	if ( at == state.looks.count ( ) ) {

		shift_look made;

		made.material = from.path;
		state.looks.push ( stock::move ( made ) );

	}

	shift_look& kept = state.looks [ at ];

	models::material_share ( look, drawer.shared.data ( ), drawer.shared.count ( ) );
	models::material_share ( look, from.given.data ( ), from.given.count ( ) );
	paints_values ( program, look, drawer.paint_bytes );
	kept.used = gpu::frame_number ( drawer.on );

	int32_t size = drawer.paint_bytes.count ( );
	uint64_t key = stock::hash_bytes ( drawer.paint_bytes.data ( ), size, 14695981039346656037ull );

	if ( kept.room != size ) {

		gpu::buffer_destroy ( drawer.on, kept.values );
		kept.values = gpu::buffer ( );
		kept.room = size;

	}

	if ( ( !kept.values.value || kept.key != key ) && !materials_send ( drawer, list, drawer.paint_bytes.data ( ), size, kept.values ) )
		return gpu::buffer ( );

	kept.key = key;

	return kept.values;

}

gpu::bind_set graphics::shifting_look_set ( mesh_drawer& drawer, gpu::commands list, const material_slot& from, const shift_slot& slot ) {

	const paint_program& program = slot.program;
	gpu::bind_item items [ PAINTS_PICTURES_MOST + 2 ];
	int32_t count = 1;

	items [ 0 ].slot = shaders_binding ( program.made.reflect, "mesh_picture_filter" );
	items [ 0 ].filter = drawer.picture_filter;

	for ( const paint_picture& one : program.pictures ) {

		if ( one.row_bytes > 0 ) {

			items [ count ].slot = one.binding;
			items [ count ].data = herding_found ( drawer, paints_picture ( from.look, one ), one.row_bytes );
			items [ count ].size = herding_bytes ( drawer, items [ count ].data, one.row_bytes );
			count++;

			continue;

		}

		gpu::texture found = picturing_found ( drawer, stock::name ( paints_picture ( from.look, one ) ), one.shown );

		items [ count ].slot = one.binding;
		items [ count++ ].picture = gpu::texture_view ( drawer.on, found.value ? found : drawer.white );

	}

	if ( program.value_bytes > 0 ) {

		items [ count ].slot = program.value_binding;
		items [ count ].data = shifting_values ( drawer, list, from, program );
		items [ count ].size = program.value_bytes;

		if ( !items [ count++ ].data.value )
			return gpu::bind_set ( );

	}

	return gpu::bind_set_make ( drawer.on, slot.layouts [ 2 ], items, count );

}

bool graphics::shifting_one ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item, int32_t file, bool bound, const material_slot& look ) {

	shift_state& state = drawer.shifting;
	const shift_slot& slot = state.slots [ look.shift ];
	const mesh_model_slot& of = drawer.files [ file ];
	uint64_t key = shifting_key ( drawer, item ) + ( bound ? 1 : 0 );
	int64_t size = gpu::buffer_about ( drawer.on, bound ? of.skinning.bound : of.points )->size;
	gpu::buffer points;
	int64_t points_at = 0;
	float across = 0.0f;
	shift_knobs knobs;
	shift_spot made;

	for ( const shift_spot& one : state.spots )
		if ( one.key == key )
			return true;

	if ( state.used + size > state.room )
		return true;

	if ( !meshes_item_points ( drawer, file, item, bound, points, points_at ) )
		return true;

	for ( int32_t c = 0; c < 3; c++ ) {

		across = stock::max ( across, of.high [ c ] - of.low [ c ] );
		knobs.middle [ c ] = static_cast < float > ( drawer.origin [ c ] + item.model [ 12 + c ] );

	}

	made.key = key;
	made.offset = state.used;
	knobs.from = static_cast < uint32_t > ( points_at / 8 );
	knobs.count = static_cast < uint32_t > ( size / SHIFTING_POINT_BYTES );
	knobs.into = static_cast < uint32_t > ( made.offset / 8 );
	knobs.step = waters_grid_is ( item.file ) ? WATERS_CELL * 0.5f : stock::max ( across, 0.0001f ) * SHIFTING_STEP;
	knobs.time = state.time;
	stock::bytes_copy ( knobs.own, item.own, sizeof ( knobs.own ) );

	gpu::bind_item items [ 2 ];

	items [ 0 ].slot = shaders_binding ( slot.program.made.reflect, "mesh_shift_points" );
	items [ 0 ].data = points;
	items [ 0 ].size = gpu::buffer_about ( drawer.on, points )->size;
	items [ 1 ].slot = shaders_binding ( slot.program.made.reflect, "mesh_shift_into" );
	items [ 1 ].data = state.points;
	items [ 1 ].size = state.room;

	gpu::bind_set where = gpu::bind_set_make ( drawer.on, slot.layouts [ 1 ], items, 2 );
	gpu::bind_set worn = shifting_look_set ( drawer, list, look, slot );
	bool fine = where.value && worn.value && gpu::pipeline_set ( list, slot.pipeline ) && gpu::draw_data ( list, &knobs, SHIFTING_KNOBS ) && gpu::bind_set_use ( list, 1, where ) && gpu::bind_set_use ( list, 2, worn );

	fine = fine && gpu::dispatch ( list, static_cast < int32_t > ( ( knobs.count + SHIFTING_GROUP - 1 ) / SHIFTING_GROUP ), 1, 1 );
	gpu::bind_set_destroy ( drawer.on, where );
	gpu::bind_set_destroy ( drawer.on, worn );

	if ( !fine )
		return false;

	state.used += size;
	state.moved++;
	state.spots.push ( made );

	return true;

}

bool graphics::shifting_run ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, float time ) {

	drawer.shifting.time = time;

	if ( drawer.shifting.slots.empty ( ) || !drawer.shifting.points.value )
		return true;

	for ( int32_t i = 0; i < count; i++ ) {

		const material_slot* look = shifting_key ( drawer, items [ i ] ) ? shifting_moves ( drawer, items [ i ].material ) : nullptr;
		int32_t file = look ? modeling_find ( drawer, items [ i ].file ) : -1;

		if ( file < 0 )
			continue;

		if ( !shifting_one ( drawer, list, items [ i ], file, false, *look ) || ( drawer.files [ file ].skinning.skinned && !shifting_one ( drawer, list, items [ i ], file, true, *look ) ) )
			return false;

	}

	return true;

}

void graphics::shifting_find ( const mesh_drawer& drawer, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset ) {

	uint64_t key = drawer.shifting.spots.empty ( ) ? 0 : shifting_key ( drawer, item );

	if ( key == 0 )
		return;

	for ( const shift_spot& one : drawer.shifting.spots ) {

		if ( one.key != key + ( bound ? 1 : 0 ) )
			continue;

		buffer = drawer.shifting.points;
		offset = one.offset;

		return;

	}

}

int32_t graphics::shifting_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( shift_slot& one : drawer.shifting.slots ) {

		if ( one.program.files.find ( path ) < 0 )
			continue;

		shifting_fill ( drawer, one );
		done++;

	}

	if ( done > 0 )
		materials_claim ( drawer );

	return done;

}

void graphics::shifting_end ( mesh_drawer& drawer ) {

	shift_state& state = drawer.shifting;

	for ( shift_slot& one : state.slots )
		shifting_clear ( drawer, one );

	for ( shift_look& one : state.looks )
		gpu::buffer_destroy ( drawer.on, one.values );

	gpu::buffer_destroy ( drawer.on, state.points );
	state = shift_state ( );

}