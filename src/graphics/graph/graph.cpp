#include "graphics/graph/graph.h"
#include "gpu/formats/formats.h"
#include "gpu/timing/timing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void graphics::graph_begin ( graph& frame, gpu::device on, graph_pool& pool, int32_t width, int32_t height ) {

	frame = graph ( );
	frame.on = on;
	frame.pool = &pool;
	frame.width = width;
	frame.height = height;
	pool.frame++;

}

graphics::graph_texture graphics::graph_import ( graph& frame, gpu::texture texture, const char* name ) {

	graph_texture made;
	const gpu::texture_desc* about = gpu::texture_about ( frame.on, texture );

	if ( !about ) {

		graph_fail ( frame, "an imported texture is not a live texture", "", name );

		return made;

	}

	graph_resource resource;

	resource.name = stock::text ( name ? name : "" );
	resource.real = *about;
	resource.desc.pixels = about->pixels;
	resource.desc.width = about->width;
	resource.desc.height = about->height;
	resource.desc.mips = about->mips;
	resource.texture = texture;
	resource.imported = true;
	frame.resources.push ( resource );
	made.value = static_cast < uint32_t > ( frame.resources.count ( ) );

	return made;

}

graphics::graph_texture graphics::graph_create ( graph& frame, const graph_texture_desc& desc ) {

	graph_resource resource;
	graph_texture made;

	resource.name = stock::text ( desc.name ? desc.name : "" );
	resource.desc = desc;
	resource.desc.name = nullptr;
	frame.resources.push ( resource );
	made.value = static_cast < uint32_t > ( frame.resources.count ( ) );

	return made;

}

int32_t graphics::graph_add ( graph& frame, const char* name, graph_work work, void* data ) {

	graph_pass pass;

	pass.name = stock::text ( name ? name : "" );
	pass.work = work;
	pass.data = data;
	frame.passes.push ( pass );
	frame.compiled = false;

	return frame.passes.count ( ) - 1;

}

bool graphics::graph_fail ( graph& frame, const char* message, const char* pass, const char* resource ) {

	if ( !frame.problem.empty ( ) )
		return false;

	stock::writer line;

	line.add ( message );

	if ( pass && pass [ 0 ] )
		line.add ( "; pass " ).add ( pass );

	if ( resource && resource [ 0 ] )
		line.add ( "; texture " ).add ( resource );

	frame.problem = stock::text ( line.get ( ) );

	return false;

}

bool graphics::graph_access_add ( graph& frame, int32_t pass, graph_texture texture, graph_use use, bool writes, gpu::load_choice load, const gpu::clear_value& clear ) {

	if ( pass < 0 || pass >= frame.passes.count ( ) )
		return graph_fail ( frame, "an access names a pass that does not exist", "", "" );

	graph_pass& into = frame.passes [ pass ];
	int32_t index = static_cast < int32_t > ( texture.value ) - 1;

	if ( index < 0 || index >= frame.resources.count ( ) )
		return graph_fail ( frame, "an access names a texture that does not exist", into.name.get ( ), "" );

	bool writing_use = use == graph_use::COLOR || use == graph_use::DEPTH || use == graph_use::STORAGE_WRITE || use == graph_use::COPY_TARGET;

	if ( writing_use != writes )
		return graph_fail ( frame, writes ? "this use only reads" : "this use writes", into.name.get ( ), frame.resources [ index ].name.get ( ) );

	if ( into.access_count >= GRAPH_ACCESSES_MOST )
		return graph_fail ( frame, "a pass uses at most 16 textures", into.name.get ( ), "" );

	graph_access& made = into.accesses [ into.access_count++ ];

	made.resource = index;
	made.use = use;
	made.writes = writes;
	made.load = load;
	made.clear = clear;
	frame.compiled = false;

	return true;

}

bool graphics::graph_reads ( graph& frame, int32_t pass, graph_texture texture, graph_use use ) {

	return graph_access_add ( frame, pass, texture, use, false, gpu::load_choice::LOAD, gpu::clear_value ( ) );

}

bool graphics::graph_writes ( graph& frame, int32_t pass, graph_texture texture, graph_use use ) {

	return graph_access_add ( frame, pass, texture, use, true, gpu::load_choice::LOAD, gpu::clear_value ( ) );

}

bool graphics::graph_clears ( graph& frame, int32_t pass, graph_texture texture, graph_use use, const gpu::clear_value& clear ) {

	if ( use != graph_use::COLOR && use != graph_use::DEPTH )
		return graph_fail ( frame, "only color and depth targets clear", "", "" );

	return graph_access_add ( frame, pass, texture, use, true, gpu::load_choice::CLEAR, clear );

}

void graphics::graph_keep ( graph& frame, int32_t pass ) {

	if ( pass >= 0 && pass < frame.passes.count ( ) )
		frame.passes [ pass ].keep = true;

}

void graphics::graph_export ( graph& frame, graph_texture texture ) {

	int32_t index = static_cast < int32_t > ( texture.value ) - 1;

	if ( index >= 0 && index < frame.resources.count ( ) )
		frame.resources [ index ].exported = true;

}

uint32_t graphics::graph_uses_of ( const graph& frame, int32_t resource ) {

	uint32_t uses = frame.resources [ resource ].exported ? GPU_TEXTURE_SAMPLED : 0;

	for ( const graph_pass& pass : frame.passes ) {

		if ( !pass.kept )
			continue;

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			const graph_access& access = pass.accesses [ a ];

			if ( access.resource != resource )
				continue;

			switch ( access.use ) {

				case graph_use::SAMPLED: uses |= GPU_TEXTURE_SAMPLED; break;
				case graph_use::STORAGE_READ:
				case graph_use::STORAGE_WRITE: uses |= GPU_TEXTURE_STORAGE; break;
				case graph_use::COLOR: uses |= GPU_TEXTURE_COLOR_TARGET; break;
				case graph_use::DEPTH:
				case graph_use::DEPTH_READ: uses |= GPU_TEXTURE_DEPTH_TARGET; break;
				case graph_use::COPY_SOURCE: uses |= GPU_TEXTURE_COPY_SOURCE; break;
				case graph_use::COPY_TARGET: uses |= GPU_TEXTURE_COPY_TARGET; break;

			}

		}

	}

	return uses;

}

bool graphics::graph_pool_take ( graph& frame, graph_resource& resource ) {

	graph_pool& pool = *frame.pool;
	const gpu::texture_desc& wanted = resource.real;

	for ( int32_t i = 0; i < pool.entries.count ( ); i++ ) {

		graph_pool_entry& entry = pool.entries [ i ];
		const gpu::texture_desc& have = entry.desc;

		if ( entry.taken || have.pixels != wanted.pixels || have.width != wanted.width || have.height != wanted.height || have.mips != wanted.mips || have.uses != wanted.uses )
			continue;

		entry.taken = true;
		entry.last_frame = pool.frame;
		resource.texture = entry.texture;
		resource.pool_slot = i;

		return true;

	}

	graph_pool_entry made;

	made.desc = wanted;
	made.desc.name = nullptr;
	made.texture = gpu::texture_make ( frame.on, wanted );

	if ( made.texture.value == 0 )
		return graph_fail ( frame, "a transient texture could not be made", "", resource.name.get ( ) );

	made.taken = true;
	made.last_frame = pool.frame;
	pool.entries.push ( made );
	pool.made++;
	resource.texture = made.texture;
	resource.pool_slot = pool.entries.count ( ) - 1;

	return true;

}

void graphics::graph_pool_give ( graph& frame, graph_resource& resource ) {

	if ( resource.pool_slot >= 0 && resource.pool_slot < frame.pool->entries.count ( ) )
		frame.pool->entries [ resource.pool_slot ].taken = false;

}

void graphics::graph_pool_trim ( graph_pool& pool, gpu::device on, uint64_t idle_frames ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < pool.entries.count ( ); i++ ) {

		graph_pool_entry& entry = pool.entries [ i ];

		if ( !entry.taken && pool.frame - entry.last_frame > idle_frames ) {

			gpu::texture_destroy ( on, entry.texture );

			continue;

		}

		pool.entries [ kept++ ] = entry;

	}

	pool.entries.cut ( kept );

}

void graphics::graph_pool_drop ( graph_pool& pool, gpu::device on ) {

	for ( graph_pool_entry& entry : pool.entries )
		gpu::texture_destroy ( on, entry.texture );

	pool.entries.clear ( );

}

bool graphics::graph_compile ( graph& frame ) {

	frame.compiled = false;

	if ( !frame.problem.empty ( ) )
		return false;

	int32_t count = frame.resources.count ( );
	stock::list < uint8_t > written;

	written.fill ( count, 0 );

	for ( int32_t r = 0; r < count; r++ )
		written [ r ] = frame.resources [ r ].imported ? 1 : 0;

	for ( graph_pass& pass : frame.passes ) {

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			graph_access& access = pass.accesses [ a ];
			const graph_resource& resource = frame.resources [ access.resource ];

			if ( !written [ access.resource ] ) {

				if ( !access.writes )
					return graph_fail ( frame, "a pass reads a texture before any pass writes it", pass.name.get ( ), resource.name.get ( ) );

				if ( access.load == gpu::load_choice::LOAD )
					access.load = gpu::load_choice::DISCARD;

			}

		}

		for ( int32_t a = 0; a < pass.access_count; a++ )
			if ( pass.accesses [ a ].writes )
				written [ pass.accesses [ a ].resource ] = 1;

	}

	for ( graph_resource& resource : frame.resources )
		resource.needed = resource.imported || resource.exported;

	for ( int32_t p = frame.passes.count ( ) - 1; p >= 0; p-- ) {

		graph_pass& pass = frame.passes [ p ];
		bool kept = pass.keep;

		for ( int32_t a = 0; a < pass.access_count; a++ )
			if ( pass.accesses [ a ].writes && frame.resources [ pass.accesses [ a ].resource ].needed )
				kept = true;

		pass.kept = kept;

		if ( !kept )
			continue;

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			const graph_access& access = pass.accesses [ a ];
			bool whole = ( access.use == graph_use::COLOR || access.use == graph_use::DEPTH ) && access.load != gpu::load_choice::LOAD;

			if ( access.writes && whole )
				frame.resources [ access.resource ].needed = false;

		}

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			const graph_access& access = pass.accesses [ a ];
			bool whole = ( access.use == graph_use::COLOR || access.use == graph_use::DEPTH ) && access.load != gpu::load_choice::LOAD;

			if ( !access.writes || !whole )
				frame.resources [ access.resource ].needed = true;

		}

	}

	for ( int32_t r = 0; r < count; r++ ) {

		graph_resource& resource = frame.resources [ r ];

		resource.first_use = -1;
		resource.last_use = -1;

		for ( int32_t p = 0; p < frame.passes.count ( ); p++ ) {

			const graph_pass& pass = frame.passes [ p ];

			if ( !pass.kept )
				continue;

			for ( int32_t a = 0; a < pass.access_count; a++ ) {

				if ( pass.accesses [ a ].resource != r )
					continue;

				if ( resource.first_use < 0 )
					resource.first_use = p;

				resource.last_use = p;

			}

		}

		if ( resource.exported )
			resource.last_use = frame.passes.count ( );

		if ( resource.imported )
			continue;

		resource.real = gpu::texture_desc ( );
		resource.real.pixels = resource.desc.pixels;
		resource.real.width = resource.desc.width > 0 ? resource.desc.width : stock::max ( 1, static_cast < int32_t > ( stock::round ( static_cast < float > ( frame.width ) * resource.desc.scale ) ) );
		resource.real.height = resource.desc.height > 0 ? resource.desc.height : stock::max ( 1, static_cast < int32_t > ( stock::round ( static_cast < float > ( frame.height ) * resource.desc.scale ) ) );
		resource.real.mips = resource.desc.mips;
		resource.real.uses = graph_uses_of ( frame, r );
		resource.real.name = resource.name.get ( );

	}

	for ( int32_t p = 0; p < frame.passes.count ( ); p++ ) {

		graph_pass& pass = frame.passes [ p ];

		if ( !pass.kept )
			continue;

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			graph_access& access = pass.accesses [ a ];
			const graph_resource& resource = frame.resources [ access.resource ];

			access.store = resource.imported || resource.exported || resource.last_use > p ? gpu::store_choice::STORE : gpu::store_choice::DISCARD;

		}

	}

	for ( int32_t p = 0; p < frame.passes.count ( ); p++ ) {

		if ( !frame.passes [ p ].kept )
			continue;

		for ( graph_resource& resource : frame.resources )
			if ( !resource.imported && resource.first_use == p && !graph_pool_take ( frame, resource ) )
				return false;

		for ( graph_resource& resource : frame.resources )
			if ( !resource.imported && resource.last_use == p )
				graph_pool_give ( frame, resource );

	}

	frame.compiled = true;

	return true;

}

bool graphics::graph_record ( graph& frame, gpu::commands list ) {

	if ( !frame.compiled )
		return graph_fail ( frame, "the graph is recorded before it compiles", "", "" );

	for ( int32_t p = 0; p < frame.passes.count ( ); p++ ) {

		graph_pass& pass = frame.passes [ p ];

		if ( !pass.kept )
			continue;

		gpu::pass_desc targets;
		bool drawing = false;

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			const graph_access& access = pass.accesses [ a ];
			const graph_resource& resource = frame.resources [ access.resource ];
			gpu::pass_target* target = nullptr;

			if ( access.use == graph_use::COLOR && targets.color_count < 8 )
				target = &targets.colors [ targets.color_count++ ];
			else if ( access.use == graph_use::DEPTH || access.use == graph_use::DEPTH_READ )
				target = &targets.depth;

			if ( !target )
				continue;

			target->target = gpu::texture_view ( frame.on, resource.texture );
			target->load = access.use == graph_use::DEPTH_READ ? gpu::load_choice::LOAD : access.load;
			target->clear = access.clear;
			target->store = access.use == graph_use::DEPTH_READ ? gpu::store_choice::STORE : access.store;

			if ( !drawing ) {

				targets.width = resource.real.width;
				targets.height = resource.real.height;

			}

			drawing = true;

		}

		bool marked = tools::marks_on ( );

		if ( marked )
			tools::marks_begin ( tools::marks_name ( pass.name.get ( ), pass.name.size ( ) ), tools::mark_group::PASS );

		gpu::timing_begin ( list, pass.name.get ( ) );

		if ( drawing ) {

			targets.name = pass.name.get ( );

			if ( !gpu::pass_begin ( list, targets ) ) {

				gpu::timing_end ( list );

				if ( marked )
					tools::marks_end ( );

				return graph_fail ( frame, "a pass could not begin drawing", pass.name.get ( ), "" );

			}

		}

		graph_context context;

		context.on = frame.on;
		context.list = list;
		context.frame = &frame;
		context.pass = p;

		if ( pass.work )
			pass.work ( context, pass.data );

		if ( drawing )
			gpu::pass_end ( list );

		gpu::timing_end ( list );

		if ( marked )
			tools::marks_end ( );

	}

	return true;

}

void graphics::graph_end ( graph& frame ) {

	if ( frame.pool )
		for ( graph_resource& resource : frame.resources )
			if ( !resource.imported && resource.pool_slot >= 0 )
				graph_pool_give ( frame, resource );

	frame.compiled = false;

}

gpu::texture graphics::graph_real ( const graph_context& context, graph_texture texture ) {

	int32_t index = static_cast < int32_t > ( texture.value ) - 1;

	if ( !context.frame || index < 0 || index >= context.frame->resources.count ( ) )
		return gpu::texture ( );

	return context.frame->resources [ index ].texture;

}

const char* graphics::graph_use_name ( graph_use use ) {

	const char* names [ 8 ] = { "sampled", "storage read", "storage write", "color", "depth", "depth read", "copy source", "copy target" };

	return names [ static_cast < int32_t > ( use ) ];

}

void graphics::graph_write_text ( const graph& frame, stock::writer& out ) {

	int32_t kept = 0;

	for ( const graph_pass& pass : frame.passes )
		kept += pass.kept ? 1 : 0;

	out.add ( "graph " ).number ( frame.width ).letter ( 'x' ).number ( frame.height ).add ( ", " ).number ( frame.passes.count ( ) ).add ( " passes, " ).number ( kept ).add ( " kept\n" );

	for ( int32_t p = 0; p < frame.passes.count ( ); p++ ) {

		const graph_pass& pass = frame.passes [ p ];

		out.add ( "pass " ).number ( p ).letter ( ' ' ).add ( pass.name ).add ( pass.kept ? "" : " (culled)" ).letter ( '\n' );

		for ( int32_t a = 0; a < pass.access_count; a++ ) {

			const graph_access& access = pass.accesses [ a ];

			out.add ( access.writes ? "  writes " : "  reads " ).add ( frame.resources [ access.resource ].name ).add ( " as " ).add ( graph_use_name ( access.use ) );

			if ( access.use == graph_use::COLOR || access.use == graph_use::DEPTH ) {

				const char* loads [ 3 ] = { "load", "clear", "discard" };

				out.add ( ", " ).add ( loads [ static_cast < int32_t > ( access.load ) ] ).add ( access.store == gpu::store_choice::STORE ? " then store" : " then discard" );

			}

			out.letter ( '\n' );

		}

	}

	for ( const graph_resource& resource : frame.resources ) {

		out.add ( "texture " ).add ( resource.name ).letter ( ' ' ).number ( resource.real.width ).letter ( 'x' ).number ( resource.real.height ).letter ( ' ' ).add ( gpu::format_name ( resource.real.pixels ) );

		if ( resource.imported )
			out.add ( ", imported" );
		else if ( resource.first_use < 0 )
			out.add ( ", unused" );
		else
			out.add ( ", pool slot " ).number ( resource.pool_slot );

		out.letter ( '\n' );

	}

}