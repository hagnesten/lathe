#include "graphics/passes/passes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/notes/notes.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::passes_shader_head =
	"float4 first_at ( float2 uv ) {\n"
	"\treturn sample_level ( post_source, post_filter, uv, 0.0 );\n"
	"}\n"
	"\n"
	"float4 second_at ( float2 uv ) {\n"
	"\treturn sample_level ( post_grading, post_filter, uv, 0.0 );\n"
	"}\n"
	"\n"
	"float4 third_at ( float2 uv ) {\n"
	"\treturn sample_level ( post_table, post_filter, uv, 0.0 );\n"
	"}\n"
	"\n";

constinit const char* const graphics::passes_shader_source =
	"pixel float4 pass_pixel ( post_to_pixel from ) {\n"
	"\tfilter_place at;\n"
	"\tat.uv = from.uv;\n"
	"\tat.size = post_knobs.a.xy;\n"
	"\tat.time = post_knobs.a.z;\n"
	"\tat.own = post_knobs.b;\n"
	"\tat.quality = post_knobs.d.w;\n"
	"\treturn pass ( at );\n"
	"}";

constinit const char* const graphics::passes_lay_source =
	"pixel float4 pass_lay_pixel ( post_to_pixel from ) {\n"
	"\treturn load ( post_source, int2 ( from.position.xy ), 0 );\n"
	"}";

bool graphics::passes_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	path = stock::text ( name );

	if ( path == PASSES_BUILT_IN ) {

		source = stock::writer ( ).add ( post_shader_head ).add ( filters_shader_head ).add ( passes_shader_head ).take ( );

		return true;

	}

	return paints_file_read ( *static_cast < paint_program* > ( context ), path, source );

}

bool graphics::passes_compile ( const stock::text& root, const stock::text& code, paint_program& out ) {

	stock::text source = stock::writer ( ).add ( "import \"" PASSES_BUILT_IN "\";\nimport \"" ).add ( code ).add ( "\";\n" ).add ( passes_shader_source ).take ( );

	return filters_build ( root, code, "pass_pixel", source, passes_read, "a pass has its four own numbers, three pictures it reads and one of its own", out );

}

void graphics::passes_ready ( mesh_drawer& meshes, post_drawer& post, pass_state& state, stock::list < pass_item >& items, bool& deep, bool& marks ) {

	const stock::name shown [ 2 ] = { stock::name ( PASSES_PICTURE ), stock::name ( PASSES_LIGHT ) };

	for ( int32_t i = 0; i < items.count ( ); ) {

		const filter_slot& slot = state.slots [ filters_file ( meshes, post, state.slots, items [ i ].file, passes_compile ) ];
		bool lit = passes_lit ( items [ i ].stage );
		bool misplaced = items [ i ].writes == shown [ lit ? 0 : 1 ];

		if ( misplaced )
			notes_say ( meshes.said, stock::writer ( ).add ( items [ i ].file.get ( ) ).add ( lit ? ": a pass of this stage cannot write picture" : ": a pass of this stage cannot write light" ).take ( ) );

		if ( misplaced || !slot.over_light.value ) {

			items.remove ( i );

			continue;

		}

		deep = deep || slot.deep;
		marks = marks || slot.marks;
		items [ i ].keep = items [ i ].keep && items [ i ].writes != shown [ 0 ] && items [ i ].writes != shown [ 1 ];
		picturing_file ( meshes, items [ i ].picture, false );
		i++;

	}

}

bool graphics::passes_lit ( pass_stage stage ) {

	return stage == pass_stage::LIGHT || stage == pass_stage::SOLID;

}

int32_t graphics::passes_count ( const stock::list < pass_item >& items, pass_stage stage ) {

	int32_t count = 0;

	for ( const pass_item& one : items )
		count += one.stage == stage ? 1 : 0;

	return count;

}

int32_t graphics::passes_last ( const stock::list < pass_item >& items, pass_stage stage, stock::name writes ) {

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- )
		if ( items [ i ].stage == stage && items [ i ].writes == writes )
			return i;

	return -1;

}

bool graphics::passes_replace ( const stock::list < pass_item >& items, pass_stage stage ) {

	const stock::name shown ( passes_lit ( stage ) ? PASSES_LIGHT : PASSES_PICTURE );

	for ( const pass_item& one : items ) {

		if ( one.stage != stage )
			continue;

		for ( const stock::name& read : one.reads )
			if ( read == shown )
				return false;

		if ( one.writes == shown )
			return true;

	}

	return false;

}

graphics::graph_texture graphics::passes_found ( const stock::list < pass_named >& named, stock::name name ) {

	for ( const pass_named& one : named )
		if ( one.name == name )
			return one.now;

	return graph_texture ( );

}

void graphics::passes_name ( stock::list < pass_named >& named, stock::name name, graph_texture now ) {

	for ( pass_named& one : named ) {

		if ( one.name != name )
			continue;

		one.now = now;

		return;

	}

	named.push ( { name, now } );

}

graphics::pass_kept* graphics::passes_keep ( gpu::device on, const pass_order& order, const pass_item& item ) {

	int32_t width = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( order.run.width ) * item.size ) ), 1 );
	int32_t height = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( order.run.height ) * item.size ) ), 1 );
	int32_t at = 0;

	while ( at < order.kept->count ( ) && ( ( *order.kept ) [ at ].name != item.writes || ( *order.kept ) [ at ].stage != item.stage ) )
		at++;

	if ( at == order.kept->count ( ) )
		order.kept->push ( pass_kept ( ) );

	pass_kept& one = ( *order.kept ) [ at ];

	one.name = item.writes;
	one.stage = item.stage;
	one.used = true;

	if ( one.width != width || one.height != height ) {

		gpu::texture_desc desc;

		desc.width = width;
		desc.height = height;
		desc.pixels = gpu::format::RGBA16_FLOAT;
		desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
		desc.name = "kept by a pass";

		for ( gpu::texture& picture : one.pictures ) {

			gpu::texture_destroy ( on, picture );
			picture = gpu::texture_make ( on, desc );

		}

		one.width = width;
		one.height = height;
		one.filled = false;

	}

	return one.pictures [ 0 ].value && one.pictures [ 1 ].value ? &one : nullptr;

}

void graphics::passes_work ( graph_context& context, void* data ) {

	pass_work& work = *static_cast < pass_work* > ( data );
	const filter_run& run = *work.run;
	const gpu::texture_desc* about = gpu::texture_about ( context.on, graph_real ( context, work.into ) );
	gpu::texture reads [ PASSES_READS ];
	float knobs [ POST_KNOBS ] = { };

	for ( int32_t i = 0; i < PASSES_READS; i++ )
		reads [ i ] = work.reads [ i ].value ? graph_real ( context, work.reads [ i ] ) : work.post->black;

	const gpu::texture pictures [ POST_PICTURES ] = { reads [ 0 ], run.surfaces ? run.surfaces->deep : gpu::texture ( ), run.marks ? run.marks->numbers : gpu::texture ( ), run.marks ? run.marks->deep : gpu::texture ( ), reads [ 1 ], reads [ 2 ], picturing_found ( *work.meshes, work.item->picture, false ) };

	filters_knobs ( run, knobs );
	knobs [ 0 ] = static_cast < float > ( about->width );
	knobs [ 1 ] = static_cast < float > ( about->height );
	stock::bytes_copy ( knobs + 4, work.item->own, 16 );
	work.fine = post_fill ( *work.post, context.list, about->pixels == gpu::format::RGBA8_UNORM ? work.slot->over_picture : work.slot->over_light, about->width, about->height, pictures, knobs );

}

bool graphics::passes_draw ( mesh_drawer& meshes, post_drawer& post, pass_state& state, gpu::commands list, const pass_order& order, gpu::texture& out ) {

	const stock::list < pass_item >& items = *order.items;
	const stock::name shown [ 2 ] = { stock::name ( PASSES_PICTURE ), stock::name ( PASSES_LIGHT ) };
	stock::list < pass_named > named;
	stock::list < pass_work > works;
	graph frame;
	bool fine = post_black ( post, list );
	bool lit = passes_lit ( order.stage );

	graph_begin ( frame, post.on, state.pool, order.run.width, order.run.height );
	passes_name ( named, shown [ lit ? 1 : 0 ], graph_import ( frame, order.from, lit ? PASSES_LIGHT : PASSES_PICTURE ) );

	if ( order.light.value )
		passes_name ( named, shown [ 1 ], graph_import ( frame, order.light, PASSES_LIGHT ) );

	for ( const pass_kept& one : *order.kept )
		if ( one.filled && one.stage != order.stage )
			passes_name ( named, one.name, graph_import ( frame, one.pictures [ one.now ], one.name.get ( ) ) );

	works.resize ( items.count ( ) );

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		const pass_item& one = items [ i ];

		if ( one.stage != order.stage || !one.keep || passes_last ( items, order.stage, one.writes ) != i )
			continue;

		const pass_kept* kept = passes_keep ( post.on, order, one );

		if ( kept && kept->filled )
			passes_name ( named, one.writes, graph_import ( frame, kept->pictures [ kept->now ], one.writes.get ( ) ) );

	}

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		const pass_item& one = items [ i ];

		if ( one.stage != order.stage )
			continue;

		bool last = passes_last ( items, order.stage, one.writes ) == i;
		bool pictured = one.writes == shown [ 0 ];
		pass_kept* kept = last && one.keep ? passes_keep ( post.on, order, one ) : nullptr;
		stock::text name = stock::path_stem ( stock::text ( one.file.get ( ) ) );
		int32_t at = graph_add ( frame, name.get ( ), passes_work, &works [ i ] );
		pass_work& work = works [ i ];

		work.meshes = &meshes;
		work.post = &post;
		work.slot = &state.slots [ filters_find ( state.slots, one.file ) ];
		work.item = &one;
		work.run = &order.run;

		for ( int32_t r = 0; r < PASSES_READS; r++ ) {

			if ( one.reads [ r ].empty ( ) )
				continue;

			work.reads [ r ] = passes_found ( named, one.reads [ r ] );

			if ( work.reads [ r ].value )
				graph_reads ( frame, at, work.reads [ r ], graph_use::SAMPLED );
			else if ( !one.keep || one.reads [ r ] != one.writes )
				notes_say ( meshes.said, stock::writer ( ).add ( one.file.get ( ) ).add ( ": no pass before it writes " ).add ( one.reads [ r ].get ( ) ).take ( ) );

		}

		if ( pictured && last ) {

			work.into = graph_import ( frame, order.into, PASSES_PICTURE );

		} else if ( kept ) {

			work.into = graph_import ( frame, kept->pictures [ 1 - kept->now ], one.writes.get ( ) );

		} else {

			graph_texture_desc desc;

			desc.pixels = pictured ? gpu::format::RGBA8_UNORM : post.light;
			desc.scale = pictured || one.writes == shown [ 1 ] ? 1.0f : one.size;
			desc.name = one.writes.get ( );
			work.into = graph_create ( frame, desc );

		}

		graph_clears ( frame, at, work.into, graph_use::COLOR, gpu::clear_value ( ) );
		passes_name ( named, one.writes, work.into );

	}

	graph_texture light = passes_found ( named, shown [ 1 ] );

	if ( lit )
		graph_export ( frame, light );

	fine = fine && graph_compile ( frame ) && graph_record ( frame, list );

	for ( const pass_work& one : works )
		fine = fine && one.fine;

	if ( fine && lit )
		out = frame.resources [ static_cast < int32_t > ( light.value ) - 1 ].texture;
	else if ( fine )
		out = order.into;

	if ( !frame.problem.empty ( ) )
		notes_say ( meshes.said, frame.problem );

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		const pass_item& one = items [ i ];

		if ( !fine || one.stage != order.stage || !one.keep || passes_last ( items, order.stage, one.writes ) != i )
			continue;

		if ( pass_kept* kept = passes_keep ( post.on, order, one ) ) {

			kept->now = 1 - kept->now;
			kept->filled = true;

		}

	}

	graph_end ( frame );
	graph_pool_trim ( state.pool, post.on, PASSES_IDLE );

	return fine;

}

bool graphics::passes_lay_ready ( post_drawer& post, pass_state& state ) {

	shade::result code;

	if ( state.copy.value )
		return true;

	if ( !shaders_compile ( stock::writer ( ).add ( post_shader_head ).add ( passes_lay_source ).take ( ).get ( ), "pass_lay_pixel", code, post.problem ) )
		return false;

	state.lay = shaders_make ( post.on, code );
	state.copy = post_pipeline ( post, state.lay, gpu::format::RGBA8_UNORM, gpu::blend_desc ( ), "copy for passes" );
	state.over = sampled_pipeline ( );
	state.over.desc = post_desc ( post, state.lay, post.light, gpu::blend_desc ( ), "passes over solid things" );
	state.over.desc.depth = gpu::format::D32_FLOAT;
	state.over.desc.depth_test = false;
	state.over.desc.depth_write = false;

	return state.copy.value != 0;

}

bool graphics::passes_lay ( post_drawer& post, pass_state& state, gpu::commands list, gpu::texture from, int32_t width, int32_t height, int32_t samples ) {

	const gpu::texture pictures [ POST_PICTURES ] = { from };
	const float knobs [ POST_KNOBS ] = { };

	return passes_lay_ready ( post, state ) && post_fill ( post, list, sampling_take ( post.on, state.over, samples ), width, height, pictures, knobs );

}

bool graphics::passes_copy ( post_drawer& post, pass_state& state, gpu::commands list, gpu::texture from, gpu::texture into ) {

	const gpu::texture_desc* about = gpu::texture_about ( post.on, into );
	const gpu::texture pictures [ POST_PICTURES ] = { from };
	const float knobs [ POST_KNOBS ] = { };

	return about && passes_lay_ready ( post, state ) && post_pass ( post, list, state.copy, into, about->width, about->height, false, pictures, knobs, "copy for passes" );

}

void graphics::passes_turn ( gpu::device on, stock::list < pass_kept >& kept ) {

	for ( int32_t i = kept.count ( ) - 1; i >= 0; i-- ) {

		if ( kept [ i ].used ) {

			kept [ i ].used = false;

			continue;

		}

		for ( gpu::texture one : kept [ i ].pictures )
			gpu::texture_destroy ( on, one );

		kept.remove ( i );

	}

}

void graphics::passes_drop ( gpu::device on, stock::list < pass_kept >& kept ) {

	for ( const pass_kept& one : kept )
		for ( gpu::texture picture : one.pictures )
			gpu::texture_destroy ( on, picture );

	kept.clear ( );

}

void graphics::passes_end ( post_drawer& post, pass_state& state ) {

	filters_end ( post, state.slots );
	graph_pool_drop ( state.pool, post.on );
	sampling_drop ( post.on, state.over );
	gpu::pipeline_destroy ( post.on, state.copy );
	gpu::shader_destroy ( post.on, state.lay );
	state.copy = gpu::pipeline ( );

}