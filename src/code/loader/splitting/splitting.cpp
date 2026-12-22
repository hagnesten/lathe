#include "code/loader/splitting/splitting.h"
#include "code/loader/host/host.h"
#include "jobs/loops/loops.h"
#include "tools/profiler/marks/marks.h"
#include "world/resources/resources.h"

void code::splitting_ready ( world::system_context& context ) {

	module_system* owner = static_cast < module_system* > ( context.record->given );
	module_split& split = owner->split;
	world::world& in = *context.in;
	world::query_walk walk;
	world::query_chunk block;

	split.blocks.clear ( );

	for ( world::query& query : owner->queries )
		world::query_update ( in, query );

	for ( int32_t type : context.record->reads ) {

		const world::type_record* record = world::types_at ( in.types, type );

		if ( record && record->role == world::type_role::RESOURCE && !world::resource_find ( in, type ) )
			world::resource_add ( in, type );

	}

	while ( world::query_next ( in, owner->queries [ 0 ], walk, block ) )
		split.blocks.push ( block );

	if ( split.lists.count ( ) < split.blocks.count ( ) )
		split.lists.resize ( split.blocks.count ( ) );

}

void code::splitting_block ( const world::system_context& context, int32_t block ) {

	module_system* owner = static_cast < module_system* > ( context.record->given );
	world::system_context part = context;
	module_bridge bridge;
	lathe::context at;
	tools::mark_scope marked ( "Block of entities", tools::mark_group::CODE, static_cast < uint32_t > ( block ) );

	part.commands = &owner->split.lists [ block ];
	world::commands_at ( *part.commands, context.position, static_cast < uint32_t > ( block ), 0 );
	bridge.system = &part;
	bridge.owner = owner;
	bridge.block = block;
	at.calls = &owner->host->calls;
	at.self = &bridge;
	at.position = context.position;
	owner->run ( at );

}

void code::splitting_run ( world::system_context& context ) {

	module_split& split = static_cast < module_system* > ( context.record->given )->split;

	splitting_ready ( context );

	int32_t count = split.blocks.count ( );
	jobs::pool* crew = jobs::pool_here ( );

	auto some = [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			splitting_block ( context, static_cast < int32_t > ( i ) );

	};

	if ( crew && count > 1 )
		jobs::parallel_for ( *crew, count, 1, some );
	else
		some ( jobs::piece { 0, 0, count } );

	for ( int32_t i = 0; i < count; i++ )
		world::commands_join ( *context.commands, split.lists [ i ] );

}