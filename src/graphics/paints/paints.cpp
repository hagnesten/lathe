#include "graphics/paints/paints.h"
#include "graphics/herding/herding.h"
#include "graphics/holes/holes.h"
#include "graphics/impostors/impostors.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/palettes/palettes.h"
#include "graphics/panels/panels.h"
#include "graphics/softness/softness.h"
#include "graphics/layering/layering.h"
#include "graphics/lobes/lobes.h"
#include "graphics/priming/priming.h"
#include "graphics/facings/facings.h"
#include "graphics/glazes/glazes.h"
#include "graphics/mixing/mixing.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "graphics/shading/shading.h"
#include "gpu/drawing/drawing.h"
#include "gpu/formats/formats.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/traced/walking/walking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::paints_surface_source =
	"struct surface {\n"
	"\tfloat4 color;\n"
	"\tfloat3 bump;\n"
	"\tfloat metal;\n"
	"\tfloat rough;\n"
	"\tfloat3 glow;\n"
	"\tfloat shade;\n"
	"\tfloat coat;\n"
	"\tfloat coat_rough;\n"
	"\tfloat3 cloth;\n"
	"\tfloat cloth_rough;\n"
	"\tfloat3 through;\n"
	"\tfloat3 soft;\n"
	"\tfloat soft_depth;\n"
	"\tfloat soft_spread;\n"
	"\tfloat stretch;\n"
	"\tfloat stretch_turn;\n"
	"\tfloat hair;\n"
	"\tfloat hair_lift;\n"
	"\tfloat3 strand;\n"
	"\tfloat nearer;\n"
	"\tfloat glass;\n"
	"\tfloat bend;\n"
	"\tfloat thick;\n"
	"}\n"
	"\n"
	"struct surface_place {\n"
	"\tfloat3 world;\n"
	"\tfloat3 normal;\n"
	"\tfloat3 toward_eye;\n"
	"\tfloat2 uv;\n"
	"\tfloat time;\n"
	"\tfloat4 own;\n"
	"\tfloat4 tint;\n"
	"\tfloat below;\n"
	"\tfloat quality;\n"
	"}\n"
	"\n"
	"struct light_ray {\n"
	"\tfloat3 normal;\n"
	"\tfloat3 toward_light;\n"
	"\tfloat3 toward_eye;\n"
	"\tfloat3 color;\n"
	"\tfloat open;\n"
	"}\n"
	"\n";

constinit const char* const graphics::paints_plain_source =
	"surface paint ( surface made, surface_place at ) {\n"
	"\treturn made;\n"
	"}\n"
	"\n";

bool graphics::paints_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	paint_program& into = *static_cast < paint_program* > ( context );

	path = stock::text ( name );

	if ( path == PAINTS_SURFACE ) {

		source = stock::writer ( ).add ( wind_values_source ).add ( paints_surface_source ).take ( );

		return true;

	}

	if ( waters_code ( path, source ) || impostors_code ( path, source ) )
		return true;

	if ( !paints_file_read ( into, path, source ) || ( models::wires_is ( path ) && !paints_weave ( into, models::wire_use::MATERIAL, source ) ) )
		return false;

	into.timed = into.timed || source.find ( "time" ) >= 0;

	return true;

}

bool graphics::paints_file_read ( paint_program& into, const stock::text& path, stock::text& source ) {

	stock::text file = stock::path_under ( into.root, path );
	stock::list < uint8_t > bytes;
	bool wires = models::wires_is ( path );
	stock::text why;

	if ( into.files.find ( file ) < 0 ) {

		into.files.push ( file );
		into.names.push ( path );

	}

	if ( !content::mounting_fetch ( file, wires ? "a graph" : "shader code", wires ? WIRES_BYTES_MOST : PAINTS_CODE_BYTES_MOST, bytes, why, path.get ( ) ) ) {

		if ( content::mounting_exists ( file ) )
			into.woven_problem = why;

		return false;

	}

	source.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool graphics::paints_part ( void* given, const stock::text& path, stock::text& source ) {

	return paints_file_read ( *static_cast < paint_program* > ( given ), path, source );

}

bool graphics::paints_weave ( paint_program& into, models::wire_use use, stock::text& source ) {

	models::wire_graph read;
	models::woven made;

	if ( models::wires_parse ( source.get ( ), source.size ( ), read, made.problem ) && models::weaving_run ( read, use, paints_part, &into, made ) ) {

		into.usual = stock::move ( made.usual );
		source = stock::move ( made.source );

		return true;

	}

	if ( into.woven_problem.empty ( ) )
		into.woven_problem = stock::move ( made.problem );

	into.woven_at = made.at;

	return false;

}

void graphics::paints_usual ( paint_program& into ) {

	for ( const models::wire_usual& one : into.usual ) {

		for ( paint_knob& knob : into.knobs )
			if ( knob.name == one.name )
				stock::bytes_copy ( knob.usual, one.values, 16 );

		for ( paint_picture& picture : into.pictures )
			if ( picture.name == one.name )
				picture.usual = one.picture;

	}

}

const stock::text& graphics::paints_picture ( const models::material& look, const paint_picture& of ) {

	const models::material_knob* set = models::material_knob_find ( look, of.name );

	return set ? set->picture : of.usual;

}

bool graphics::paints_learn ( paint_program& into ) {

	for ( const shade::resource& one : into.made.reflect.resources ) {

		if ( one.name.starts ( "mesh_" ) )
			continue;

		if ( one.set != 2 || ( one.kind != shade::resource_kind::UNIFORM && one.kind != shade::resource_kind::BUFFER && ( one.kind != shade::resource_kind::TEXTURE || one.shape != shade::texture_shape::TWO_D ) ) ) {

			into.problem = stock::writer ( ).add ( paints_named ( into.asked ) ).add ( ": " ).add ( one.name ).add ( " must be a [material] uniform, a [material] texture2d or a [material] buffer" ).take ( );

			return false;

		}

		if ( one.kind == shade::resource_kind::BUFFER ) {

			into.pictures.push ( paint_picture { .name = one.name, .binding = one.binding, .shown = false, .row_bytes = one.size } );

			continue;

		}

		if ( one.kind == shade::resource_kind::TEXTURE ) {

			into.pictures.push ( paint_picture { one.name, one.binding, !one.name.ends ( "_data" ) } );

			continue;

		}

		if ( into.value_binding >= 0 || one.size > PAINTS_VALUE_BYTES_MOST ) {

			into.problem = stock::writer ( ).add ( paints_named ( into.asked ) ).add ( ": " ).add ( one.name ).add ( into.value_binding >= 0 ? " is a second uniform, and a material has room for one" : " is too big" ).take ( );

			return false;

		}

		into.value_binding = one.binding;
		into.value_bytes = one.size;

		for ( const shade::member& each : one.members ) {

			if ( each.type.of != shade::scalar::FLOAT || each.type.columns != 1 || ( each.count > 1 && each.type.rows != 4 ) || !each.members.empty ( ) ) {

				into.problem = stock::writer ( ).add ( paints_named ( into.asked ) ).add ( ": " ).add ( each.name ).add ( " must be a float, float2, float3 or float4" ).take ( );

				return false;

			}

			for ( int32_t i = 0; i < stock::max ( each.count, 1 ); i++ )
				into.knobs.push ( paint_knob { each.count > 1 ? stock::writer ( ).add ( each.name ).add ( "_" ).number ( i ).take ( ) : each.name, each.offset + i * 16, each.type.rows, each.type.rows >= 3 && each.name.ends ( "color" ) } );

		}

	}

	paints_usual ( into );

	if ( into.pictures.count ( ) <= PAINTS_PICTURES_MOST )
		return true;

	into.problem = stock::writer ( ).add ( paints_named ( into.asked ) ).add ( ": it has more than " ).number ( PAINTS_PICTURES_MOST ).add ( " pictures and buffers" ).take ( );

	return false;

}

graphics::paint_ask graphics::paints_ask ( const models::material& look ) {

	paint_ask out;

	out.code = look.code;
	out.shading = look.shading;
	out.layered = models::material_layered ( look );
	out.holed = !look.code.empty ( ) && look.cutout > 0.0f && models::material_solid ( look );

	return out;

}

bool graphics::paints_same ( const paint_ask& one, const paint_ask& other ) {

	return one.code == other.code && one.shading == other.shading && one.layered == other.layered && one.holed == other.holed;

}

const stock::text& graphics::paints_named ( const paint_ask& of ) {

	return of.code.empty ( ) ? of.shading : of.code;

}

stock::text graphics::paints_source ( const paint_ask& ask, paint_use as, const char* met ) {

	stock::writer source;

	source.add ( "import \"" PAINTS_SURFACE "\";\n" );

	if ( ask.code.empty ( ) )
		source.add ( paints_plain_source );
	else
		source.add ( "import \"" ).add ( ask.code ).add ( "\";\n" );

	if ( !ask.shading.empty ( ) )
		source.add ( "import \"" ).add ( ask.shading ).add ( "\";\n" );

	if ( ask.layered )
		layering_source ( source );
	else
		source.add ( layering_plain_source );

	source.add ( wind_source ).add ( details_source ).add ( panels_shader_source ).add ( lobes_shared_source );
	source.add ( ask.shading.empty ( ) ? lobes_full_source : lobes_own_source ).add ( softness_source ).add ( mirrors_source ).add ( fogs_share_source ).add ( fogs_source ).add ( reveals_source ).add ( facings_source ).add ( mixing_source ).add ( palettes_single_source ).add ( mesh_shader_source ).add ( met ).add ( as == paint_use::LIQUID ? liquids_source : liquids_plain_source );

	if ( as == paint_use::DECAL )
		source.add ( decals_source );
	else if ( as == paint_use::GLAZE )
		source.add ( glazes_source );

	return source.take ( );

}

bool graphics::paints_compile ( const stock::text& root, const paint_ask& ask, paint_use as, paint_program& out ) {

	stock::text source = paints_source ( ask, as, meeting_plain_source );
	shade::request asked;

	out = paint_program ( );
	out.root = root;
	out.asked = ask;
	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = as == paint_use::DECAL ? "decal_pixel" : as == paint_use::GLAZE ? "glaze_pixel" : "mesh_pixel";
	asked.reader = paints_read;
	asked.reader_context = &out;
	asked.guarded = true;

	bool fine = shade::compile ( asked, out.made );

	if ( fine && ask.traced && as != paint_use::DECAL ) {

		stock::text met = stock::writer ( ).add ( walking_source ( ask.walked ) ).add ( meeting_source ).take ( );

		source = paints_source ( ask, as, met.get ( ) );
		asked.source = source.get ( );
		asked.entry = "met_pixel";
		fine = shade::compile ( asked, out.met );

		if ( !fine )
			out.made.errors = out.met.errors;

	}

	if ( fine && ask.holed && as == paint_use::MESH ) {

		source = stock::writer ( ).add ( paints_source ( ask, as, meeting_plain_source ) ).add ( holes_source ).take ( );
		asked.source = source.get ( );
		asked.entry = "hole_pixel";
		fine = shade::compile ( asked, out.hole );

		if ( !fine )
			out.made.errors = out.hole.errors;

	}

	if ( fine )
		return paints_learn ( out );

	paints_say ( out, paints_named ( ask ), asked.file );

	return false;

}

void graphics::paints_say ( paint_program& out, const stock::text& named, const stock::text& built_in ) {

	const shade::error& first = out.made.errors [ 0 ];

	if ( !out.woven_problem.empty ( ) )
		out.problem = stock::writer ( ).add ( named ).add ( ": " ).add ( out.woven_problem ).take ( );
	else if ( first.file == built_in )
		out.problem = stock::writer ( ).add ( named ).add ( ": " ).add ( first.message ).take ( );
	else
		out.problem = stock::writer ( ).add ( first.file ).add ( ", line " ).number ( first.line ).add ( ": " ).add ( first.message ).take ( );

}

bool graphics::paints_needed ( const models::material& look ) {

	return !look.code.empty ( ) || !look.shading.empty ( ) || models::material_layered ( look ) || models::material_special ( look );

}

int32_t graphics::paints_find ( const mesh_drawer& drawer, const models::material& look ) {

	paint_ask ask = paints_ask ( look );

	for ( int32_t i = 0; i < drawer.paints.count ( ); i++ )
		if ( paints_same ( drawer.paints [ i ].program.asked, ask ) )
			return i;

	return -1;

}

int32_t graphics::paints_add ( mesh_drawer& drawer, paint_program& read ) {

	if ( drawer.paints.count ( ) >= PAINTS_MOST )
		return -1;

	paint_slot made;

	made.program.asked = read.asked;
	paints_fill ( drawer, made, read );
	drawer.paints.push ( stock::move ( made ) );

	return drawer.paints.count ( ) - 1;

}

int32_t graphics::paints_file ( mesh_drawer& drawer, const models::material& look ) {

	if ( !paints_needed ( look ) )
		return -1;

	int32_t at = paints_find ( drawer, look );

	if ( at >= 0 )
		return at;

	if ( drawer.paints.count ( ) >= PAINTS_MOST ) {

		notes_limit ( drawer.said, PAINTS_MOST, "materials with code of their own" );

		return -1;

	}

	if ( drawer.priming ) {

		paint_slot waiting;

		waiting.program.asked = paints_ask ( look );
		drawer.paints.push ( stock::move ( waiting ) );
		priming_ask ( drawer, paints_ask ( look ) );

		return drawer.paints.count ( ) - 1;

	}

	paint_program read;
	paint_ask ask = paints_ask ( look );

	ask.traced = drawer.met != nullptr;
	ask.walked = drawer.walks;
	paints_compile ( drawer.content_root, ask, paint_use::MESH, read );

	return paints_add ( drawer, read );

}

void graphics::paints_fill ( mesh_drawer& drawer, paint_slot& made, paint_program& read ) {

	gpu::bind_layout layouts [ 4 ];
	const shade::reflection* stages [ 1 ] = { &read.made.reflect };

	made.problem = read.problem;

	if ( !read.problem.empty ( ) ) {

		notes_say ( drawer.said, read.problem );
		made.program.files = stock::move ( read.files );

		return;

	}

	gpu::shader pixel = shaders_make ( drawer.on, read.made );

	if ( !shaders_layouts ( drawer.on, stages, 1, layouts ) || !pixel.value ) {

		made.problem = stock::writer ( ).add ( paints_named ( read.asked ) ).add ( " could not be made on this graphics card" ).take ( );
		notes_say ( drawer.said, made.problem );
		gpu::shader_destroy ( drawer.on, pixel );

		for ( gpu::bind_layout one : layouts )
			gpu::bind_layout_destroy ( drawer.on, one );

		return;

	}

	for ( int32_t i = 0; i < 4; i++ )
		if ( i != 2 )
			gpu::bind_layout_destroy ( drawer.on, layouts [ i ] );

	paints_drop ( drawer, made );
	made.program = stock::move ( read );
	made.pixel = pixel;
	made.met = made.program.asked.traced ? shaders_make ( drawer.on, made.program.met ) : gpu::shader ( );
	made.hole = made.program.asked.holed ? shaders_make ( drawer.on, made.program.hole ) : gpu::shader ( );
	made.layout = layouts [ 2 ];
	made.version = ++drawer.paint_versions;

}

void graphics::paints_drop ( mesh_drawer& drawer, paint_slot& from ) {

	if ( from.pixel.value )
		switching_halt ( drawer );

	for ( paint_pipeline& one : from.pipelines )
		sampling_drop ( drawer.on, one.own );

	from.pipelines.clear ( );
	gpu::shader_destroy ( drawer.on, from.pixel );
	gpu::shader_destroy ( drawer.on, from.met );
	gpu::shader_destroy ( drawer.on, from.hole );
	gpu::bind_layout_destroy ( drawer.on, from.layout );

	for ( gpu::pipeline& one : from.holes ) {

		gpu::pipeline_destroy ( drawer.on, one );
		one = gpu::pipeline ( );

	}

}

int32_t graphics::paints_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( paint_slot& one : drawer.paints ) {

		if ( path.empty ( ) && one.met.value )
			continue;

		bool waiting = drawer.priming && one.program.files.empty ( );

		if ( !waiting && !path.empty ( ) && one.program.files.find ( path ) < 0 )
			continue;

		done++;

		if ( drawer.priming ) {

			priming_ask ( drawer, one.program.asked );

			continue;

		}

		paint_program read;
		paint_ask ask = one.program.asked;

		ask.traced = drawer.met != nullptr;
		ask.walked = drawer.walks;
		paints_compile ( drawer.content_root, ask, paint_use::MESH, read );
		paints_fill ( drawer, one, read );

	}

	return done;

}

void graphics::paints_unmet ( mesh_drawer& drawer ) {

	switching_halt ( drawer );

	for ( paint_slot& one : drawer.paints ) {

		for ( int32_t i = one.pipelines.count ( ) - 1; i >= 0; i-- ) {

			if ( !one.pipelines [ i ].plain->traced )
				continue;

			sampling_drop ( drawer.on, one.pipelines [ i ].own );
			one.pipelines.remove ( i );

		}

		gpu::shader_destroy ( drawer.on, one.met );
		one.met = gpu::shader ( );

	}

	for ( liquid_look& one : drawer.liquids ) {

		if ( !one.traced )
			continue;

		liquids_drop ( drawer, one );
		one.version = ~0ull;
		one.traced = false;

	}

}

void graphics::paints_end ( mesh_drawer& drawer ) {

	for ( paint_slot& one : drawer.paints )
		paints_drop ( drawer, one );

}

void graphics::paints_values ( const paint_program& of, const models::material& look, stock::list < uint8_t >& out ) {

	out.clear ( );
	out.resize ( of.value_bytes );

	if ( of.value_bytes > 0 )
		stock::bytes_zero ( out.data ( ), of.value_bytes );

	for ( const paint_knob& knob : of.knobs ) {

		const models::material_knob* set = models::material_knob_find ( look, knob.name );
		const float* from = set ? set->values : knob.usual;
		float values [ 4 ] = { };

		if ( knob.color )
			gpu::format_srgb_light ( from, values );
		else
			stock::bytes_copy ( values, from, 16 );

		stock::bytes_copy ( out.data ( ) + knob.offset, values, static_cast < int64_t > ( knob.count ) * 4 );

	}

}

gpu::pipeline graphics::paints_take ( mesh_drawer& drawer, int32_t paint, sampled_pipeline& plain ) {

	if ( paint < 0 )
		return sampling_take ( drawer.on, plain, drawer.samples, drawer.way );

	return sampling_take ( drawer.on, paints_pipeline ( drawer.paints [ paint ], plain ), drawer.samples, drawer.way );

}

graphics::sampled_pipeline& graphics::paints_pipeline ( paint_slot& from, const sampled_pipeline& plain ) {

	for ( paint_pipeline& one : from.pipelines )
		if ( one.plain == &plain )
			return one.own;

	paint_pipeline made;

	made.plain = &plain;
	made.own.desc = plain.desc;
	made.own.desc.pixel = plain.traced ? from.met : from.pixel;
	made.own.desc.layouts [ 2 ] = from.layout;

	return from.pipelines.push ( made ).own;

}

bool graphics::paints_use ( mesh_drawer& drawer, gpu::commands list, int32_t paint, sampled_pipeline& plain ) {

	if ( drawer.painting == paint )
		return true;

	drawer.painting = paint;

	return gpu::pipeline_set ( list, paints_take ( drawer, paint, plain ) );

}

gpu::bind_set graphics::paints_set ( mesh_drawer& drawer, material_slot& look, const gpu::texture* pictures, gpu::sampler filter ) {

	const paint_slot& from = drawer.paints [ look.paint ];
	const shade::reflection& seen = from.program.made.reflect;
	gpu::bind_item items [ PAINTS_BOUND_MOST + 4 ];
	uint32_t key [ PAINTS_BOUND_MOST ] = { };
	int32_t over = MESH_MATERIAL_PICTURES + from.program.pictures.count ( );
	int32_t bound = over + ( from.program.asked.layered ? LAYERING_PICTURES : 0 );
	int32_t count = 0;

	static_assert ( MESH_MATERIAL_PICTURES + PAINTS_PICTURES_MOST + LAYERING_PICTURES <= PAINTS_BOUND_MOST, "every picture of a material fits" );

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
		key [ p ] = pictures [ p ].value;

	for ( int32_t p = 0; p < from.program.pictures.count ( ); p++ ) {

		const paint_picture& one = from.program.pictures [ p ];

		if ( one.row_bytes > 0 ) {

			key [ MESH_MATERIAL_PICTURES + p ] = herding_found ( drawer, paints_picture ( look.look, one ), one.row_bytes ).value;

			continue;

		}

		gpu::texture found = picturing_found ( drawer, stock::name ( paints_picture ( look.look, one ) ), one.shown );

		key [ MESH_MATERIAL_PICTURES + p ] = found.value ? found.value : drawer.white.value;

	}

	if ( from.program.asked.layered )
		layering_pictures ( drawer, look.look, key + over );

	if ( look.painted.value && look.painted_version == from.version && look.painted_filter == filter.value && stock::bytes_equal ( key, look.painted_pictures, sizeof ( key ) ) )
		return look.painted;

	for ( int32_t p = 0; p < bound; p++ ) {

		if ( p >= MESH_MATERIAL_PICTURES && p < over && from.program.pictures [ p - MESH_MATERIAL_PICTURES ].row_bytes > 0 ) {

			gpu::buffer rows;

			rows.value = key [ p ];
			items [ count ].slot = from.program.pictures [ p - MESH_MATERIAL_PICTURES ].binding;
			items [ count ].data = rows;
			items [ count++ ].size = herding_bytes ( drawer, rows, from.program.pictures [ p - MESH_MATERIAL_PICTURES ].row_bytes );

			continue;

		}

		gpu::texture one;

		one.value = key [ p ];

		if ( p < MESH_MATERIAL_PICTURES )
			items [ count ].slot = shaders_binding ( seen, stock::writer ( ).add ( "mesh_" ).add ( layering_picture_names [ p ] ).take ( ).get ( ) );
		else
			items [ count ].slot = p < over ? from.program.pictures [ p - MESH_MATERIAL_PICTURES ].binding : shaders_binding ( seen, layering_binding ( p - over ).get ( ) );

		items [ count++ ].picture = gpu::texture_view ( drawer.on, one );

	}

	items [ count ].slot = shaders_binding ( seen, "mesh_picture_filter" );
	items [ count++ ].filter = filter;
	items [ count ].slot = shaders_binding ( seen, "mesh_material" );
	items [ count ].data = look.values;
	items [ count++ ].size = MATERIALS_BUFFER_BYTES;

	if ( from.program.value_bytes > 0 ) {

		items [ count ].slot = from.program.value_binding;
		items [ count ].data = look.paint_values;
		items [ count++ ].size = from.program.value_bytes;

	}

	if ( from.program.asked.layered ) {

		items [ count ].slot = shaders_binding ( seen, "mesh_over" );
		items [ count ].data = look.over_values;
		items [ count++ ].size = LAYERING_VALUE_BYTES;

	}

	gpu::bind_set_destroy ( drawer.on, look.painted );
	look.painted = gpu::bind_set_make ( drawer.on, from.layout, items, count );
	look.painted_version = from.version;
	look.painted_filter = filter.value;
	stock::bytes_copy ( look.painted_pictures, key, sizeof ( key ) );

	return look.painted;

}