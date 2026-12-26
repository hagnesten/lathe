#include "shade/program/program.h"
#include "shade/parser/parser.h"
#include "shade/checker/checker.h"
#include "shade/layout/layout.h"
#include "shade/spirv/emit/emit.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/text/text.h"

constinit const shade::compile_keeper* shade::keeper_now = nullptr;

shade::node* shade::compile_imports ( const request& from, store& memory, stock::list < source >& files, problems& report, node* tree, int32_t depth ) {

	node* imported = nullptr;
	node** imported_end = &imported;

	for ( node* top = tree; top; top = top->next ) {

		if ( top->kind != node_kind::IMPORT || top->name.size == 0 )
			continue;

		if ( !from.reader ) {

			fail ( report, top->where, "imports need a file reader" );

			continue;

		}

		if ( depth > 16 ) {

			fail ( report, top->where, "imports are nested too deeply" );

			continue;

		}

		stock::text wanted ( top->name.letters, top->name.size );
		stock::text path;
		stock::text text;
		const source& parent = files [ top->where.file ];
		stock::text parent_path ( parent.path.letters, parent.path.size );

		if ( !from.reader ( from.reader_context, wanted.get ( ), parent_path.get ( ), path, text ) ) {

			fail ( report, top->where, "% could not be read", top->name );

			continue;

		}

		bool seen = false;

		for ( const source& each : files )
			seen = seen || ( each.path.size == path.size ( ) && slice_is ( each.path, path.get ( ) ) );

		if ( seen )
			continue;

		source added;

		added.path = memory.keep ( path.get ( ), path.size ( ) );
		added.letters = memory.keep ( text.get ( ), text.size ( ) ).letters;
		added.size = text.size ( );
		files.push ( added );

		node* inner = parse ( added.letters, added.size, files.count ( ) - 1, memory, report );

		inner = compile_imports ( from, memory, files, report, inner, depth + 1 );
		*imported_end = inner;

		while ( *imported_end )
			imported_end = &( *imported_end )->next;

	}

	*imported_end = tree;

	return imported;

}

void shade::compile_key_add ( compile_key& into, const void* bytes, int64_t size ) {

	into.first = stock::hash_bytes ( bytes, size, into.first + 1 );
	into.second = stock::hash_bytes ( bytes, size, into.second ^ HASH_SECOND );

}

void shade::compile_key_number ( compile_key& into, int64_t value ) {

	compile_key_add ( into, &value, sizeof ( value ) );

}

shade::compile_key shade::compile_key_of ( const request& from, const stock::list < source >& files ) {

	compile_key key;

	compile_key_number ( key, static_cast < int64_t > ( from.to ) );
	compile_key_number ( key, from.guarded ? 1 : 0 );
	compile_key_add ( key, from.entry, stock::length ( from.entry ) );

	for ( const source& each : files ) {

		compile_key_number ( key, each.size );
		compile_key_add ( key, each.path.letters, each.path.size );
		compile_key_add ( key, each.letters, each.size );

	}

	for ( const option& each : from.options ) {

		compile_key_add ( key, each.name.get ( ), each.name.size ( ) );
		compile_key_number ( key, static_cast < int64_t > ( each.type ) );
		compile_key_number ( key, each.value );

	}

	compile_key_number ( key, from.previous ? from.previous->count ( ) : -1 );

	for ( int32_t i = 0; from.previous && i < from.previous->count ( ); i++ ) {

		const stage_value& each = ( *from.previous ) [ i ];

		compile_key_add ( key, each.name.get ( ), each.name.size ( ) );
		compile_key_number ( key, static_cast < int64_t > ( each.type.of ) );
		compile_key_number ( key, each.type.rows );
		compile_key_number ( key, each.type.columns );
		compile_key_number ( key, each.location );
		compile_key_number ( key, static_cast < int64_t > ( each.built ) );

	}

	return key;

}

bool shade::compile_kept ( const compile_keeper& keeper, const compile_key& key, result& into ) {

	if ( keeper.find ( key, into ) )
		return true;

	into.words.clear ( );
	into.reflect = reflection ( );

	return false;

}

bool shade::compile ( const request& from, result& into ) {

	store memory;
	stock::list < source > files;
	problems report;
	source main;

	into.errors.clear ( );
	into.words.clear ( );
	into.reflect = reflection ( );
	report.into = &into.errors;
	report.files = &files;
	main.path = slice_of ( from.file ? from.file : "" );
	main.letters = from.source ? from.source : "";
	main.size = from.source_size > 0 ? from.source_size : stock::length ( main.letters );
	files.push ( main );

	const compile_keeper* keeper = keeper_now;
	bool keeps = keeper && from.to == target::SPIRV && from.entry && from.entry [ 0 ];
	bool alone = keeps && stock::text ( main.letters, main.size ).find ( "import" ) < 0;
	compile_key key;

	if ( alone ) {

		key = compile_key_of ( from, files );

		if ( compile_kept ( *keeper, key, into ) )
			return true;

	}

	node* tree = parse ( main.letters, main.size, 0, memory, report );

	tree = compile_imports ( from, memory, files, report, tree, 0 );

	if ( keeps && !alone && into.errors.empty ( ) ) {

		key = compile_key_of ( from, files );

		if ( compile_kept ( *keeper, key, into ) )
			return true;

	}

	checker state;

	checker_begin ( state, memory, report, &from.options );
	state.guarded = from.guarded;
	check_program ( state, tree );

	function* entry = nullptr;

	if ( from.entry && from.entry [ 0 ] ) {

		for ( function* each = state.functions; each; each = each->next )
			if ( each->entry && slice_is ( each->name, from.entry ) )
				entry = each;

		if ( !entry )
			fail ( report, spot { 0, 0 }, "there is no entry point named %", from.entry );

	}

	if ( into.errors.empty ( ) && entry )
		layout_program ( state, entry, from, into.reflect, report );

	if ( into.errors.empty ( ) && entry && from.to == target::SPIRV )
		emit_spirv ( state, entry, into.reflect, into.words, report );

	problems_sort ( report );

	if ( !into.errors.empty ( ) )
		into.words.clear ( );
	else if ( keeps && !into.words.empty ( ) )
		keeper->add ( key, into );

	return into.errors.empty ( );

}

const char* shade::stage_name ( stage of ) {

	const char* names [ static_cast < int32_t > ( stage::COUNT ) ] = { "vertex", "pixel", "compute" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::scalar_name ( scalar of ) {

	const char* names [ static_cast < int32_t > ( scalar::COUNT ) ] = { "none", "bool", "int", "uint", "float" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::built_in_name ( built_in of ) {

	const char* names [ static_cast < int32_t > ( built_in::COUNT ) ] = { "none", "position", "vertex_index", "instance_index", "front_facing", "depth", "thread_id", "group_id", "local_id", "coverage" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::resource_kind_name ( resource_kind of ) {

	const char* names [ static_cast < int32_t > ( resource_kind::COUNT ) ] = { "uniform", "draw_constants", "buffer", "rw_buffer", "texture", "depth_texture", "image", "sampler", "sampler_compare", "ray_scene" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::texture_shape_name ( texture_shape of ) {

	const char* names [ static_cast < int32_t > ( texture_shape::COUNT ) ] = { "none", "2d", "2d_array", "3d", "cube", "cube_array", "2d_samples" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::image_format_name ( image_format of ) {

	const char* names [ static_cast < int32_t > ( image_format::COUNT ) ] = { "none", "rgba32f", "rgba16f", "r32f", "rgba8", "rgba8_snorm", "rgba32i", "rgba16i", "rgba8i", "r32i", "rgba32ui", "rgba16ui", "rgba8ui", "r32ui", "rg32f", "rg16f", "rg11b10f", "r16f", "rgba16", "rgb10a2", "rg16", "rg8", "r16", "r8", "rgba16_snorm", "rg16_snorm", "rg8_snorm", "r16_snorm", "r8_snorm", "rg32i", "rg16i", "rg8i", "r16i", "r8i", "rgb10a2ui", "rg32ui", "rg16ui", "rg8ui", "r16ui", "r8ui" };

	return names [ static_cast < int32_t > ( of ) ];

}