#include "graphics/shaders/shaders.h"
#include "stock/strings/writer/writer.h"

bool graphics::shaders_compile ( const char* source, const char* entry, shade::result& into, stock::text& problem ) {

	shade::request asked;

	asked.file = "built-in.shade";
	asked.source = source;
	asked.entry = entry;

	if ( shade::compile ( asked, into ) && into.words.count ( ) > 5 )
		return true;

	stock::writer line;

	line.add ( "the built-in shader " ).add ( entry ).add ( " does not compile" );

	if ( !into.errors.empty ( ) )
		line.add ( ": " ).number ( into.errors [ 0 ].line ).letter ( ':' ).number ( into.errors [ 0 ].column ).letter ( ' ' ).add ( into.errors [ 0 ].message );

	problem = stock::text ( line.get ( ) );

	return false;

}

gpu::shader graphics::shaders_make ( gpu::device on, const shade::result& compiled ) {

	gpu::shader_desc desc;
	const gpu::shader_stage stages [ 3 ] = { gpu::shader_stage::VERTEX, gpu::shader_stage::PIXEL, gpu::shader_stage::COMPUTE };

	desc.stage = stages [ static_cast < int32_t > ( compiled.reflect.of ) ];
	desc.words = compiled.words.data ( );
	desc.word_count = compiled.words.count ( );
	desc.name = compiled.reflect.entry.get ( );

	return gpu::shader_make ( on, desc );

}

bool graphics::shaders_layouts ( gpu::device on, const shade::reflection* const* stages, int32_t stage_count, gpu::bind_layout* layouts ) {

	gpu::bind_layout_desc sets [ 4 ];
	const uint32_t stage_bits [ 3 ] = { GPU_STAGE_VERTEX, GPU_STAGE_PIXEL, GPU_STAGE_COMPUTE };
	const gpu::bind_kind kinds [ static_cast < int32_t > ( shade::resource_kind::COUNT ) ] = { gpu::bind_kind::UNIFORM_BUFFER, gpu::bind_kind::UNIFORM_BUFFER, gpu::bind_kind::STORAGE_BUFFER, gpu::bind_kind::STORAGE_BUFFER, gpu::bind_kind::SAMPLED_TEXTURE, gpu::bind_kind::SAMPLED_TEXTURE, gpu::bind_kind::STORAGE_TEXTURE, gpu::bind_kind::SAMPLER, gpu::bind_kind::SAMPLER, gpu::bind_kind::RAY_SCENE };

	for ( int32_t s = 0; s < stage_count; s++ ) {

		for ( const shade::resource& each : stages [ s ]->resources ) {

			if ( each.kind == shade::resource_kind::DRAW_CONSTANTS || each.set < 0 || each.set > 3 )
				continue;

			gpu::bind_layout_desc& set = sets [ each.set ];
			gpu::bind_entry* found = nullptr;

			for ( int32_t e = 0; e < set.count; e++ )
				if ( set.entries [ e ].slot == each.binding )
					found = &set.entries [ e ];

			if ( !found ) {

				if ( set.count >= GPU_BIND_ENTRIES_MOST )
					return false;

				found = &set.entries [ set.count++ ];
				found->slot = each.binding;
				found->count = each.count;
				found->kind = kinds [ static_cast < int32_t > ( each.kind ) ];
				found->stages = 0;

			}

			found->stages |= stage_bits [ static_cast < int32_t > ( stages [ s ]->of ) ];

			if ( each.set == 2 && each.kind == shade::resource_kind::UNIFORM )
				found->stages |= GPU_STAGE_VERTEX;

		}

	}

	bool made = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		layouts [ i ] = gpu::bind_layout_make ( on, sets [ i ] );
		made = made && layouts [ i ].value != 0;

	}

	return made;

}

int32_t graphics::shaders_binding ( const shade::reflection& seen, const char* name ) {

	for ( const shade::resource& each : seen.resources )
		if ( each.name == name )
			return each.binding;

	return -1;

}