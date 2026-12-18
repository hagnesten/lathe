#include "jobs/graph/graph.h"

int32_t jobs::graph::add ( job_entry entry, void* given, const uint32_t* reads, int32_t read_count, const uint32_t* writes, int32_t write_count ) {

	graph_task& task = tasks.emplace ( );

	task.entry = entry;
	task.given = given;
	task.index = tasks.count ( ) - 1;

	for ( int32_t i = 0; i < read_count; i++ )
		if ( !task.reads.has ( reads [ i ] ) )
			task.reads.push ( reads [ i ] );

	for ( int32_t i = 0; i < write_count; i++ )
		if ( !task.writes.has ( writes [ i ] ) )
			task.writes.push ( writes [ i ] );

	built = false;

	return task.index;

}

void jobs::graph::build ( ) {

	stock::list < graph_resource > resources;

	for ( graph_task& task : tasks ) {

		task.after.clear ( );
		task.needs = 0;
		task.owner = this;

	}

	for ( int32_t at = 0; at < tasks.count ( ); at++ ) {

		graph_task& task = tasks [ at ];

		for ( uint32_t id : task.reads ) {

			graph_resource& resource = graph_resource_find ( resources, id );

			if ( resource.writer >= 0 )
				link ( resource.writer, at );

		}

		for ( uint32_t id : task.writes ) {

			graph_resource& resource = graph_resource_find ( resources, id );

			if ( resource.writer >= 0 )
				link ( resource.writer, at );

			for ( int32_t reader : resource.readers )
				link ( reader, at );

		}

		for ( uint32_t id : task.reads ) {

			graph_resource& resource = graph_resource_find ( resources, id );

			if ( !resource.readers.has ( at ) )
				resource.readers.push ( at );

		}

		for ( uint32_t id : task.writes ) {

			graph_resource& resource = graph_resource_find ( resources, id );

			resource.writer = at;
			resource.readers.clear ( );

		}

	}

	built = true;

}

bool jobs::graph::run ( pool& with, int64_t nanoseconds ) {

	if ( !built )
		build ( );

	if ( tasks.empty ( ) )
		return true;

	counter finished;

	on = &with;
	done = &finished;

	for ( graph_task& task : tasks ) {

		task.owner = this;
		task.waiting.store ( task.needs );

	}

	for ( graph_task& task : tasks )
		if ( task.needs == 0 )
			with.add ( graph_task_run, &task, &finished );

	if ( !with.wait ( finished, nanoseconds ) )
		return false;

	on = nullptr;
	done = nullptr;

	return true;

}

void jobs::graph::clear ( ) {

	tasks.clear ( );
	built = false;

}

int32_t jobs::graph::edges ( ) const {

	int32_t total = 0;

	for ( const graph_task& task : tasks )
		total += task.after.count ( );

	return total;

}

bool jobs::graph::before ( int32_t first, int32_t second ) const {

	if ( first < 0 || first >= tasks.count ( ) || second < 0 || second >= tasks.count ( ) || first >= second )
		return false;

	stock::list < uint8_t > seen;
	stock::list < int32_t > next;

	seen.fill ( tasks.count ( ), 0 );
	next.push ( first );
	seen [ first ] = 1;

	while ( !next.empty ( ) ) {

		int32_t at = next.back ( );

		next.pop ( );

		for ( int32_t later : tasks [ at ].after ) {

			if ( later == second )
				return true;

			if ( seen [ later ] == 0 && later < second ) {

				seen [ later ] = 1;
				next.push ( later );

			}

		}

	}

	return false;

}

void jobs::graph::link ( int32_t from, int32_t to ) {

	if ( from == to || tasks [ from ].after.has ( to ) )
		return;

	tasks [ from ].after.push ( to );
	tasks [ to ].needs++;

}

jobs::graph_resource& jobs::graph_resource_find ( stock::list < graph_resource >& resources, uint32_t id ) {

	for ( graph_resource& resource : resources )
		if ( resource.id == id )
			return resource;

	graph_resource& made = resources.emplace ( );

	made.id = id;

	return made;

}

void jobs::graph_task_run ( void* given ) {

	graph_task* task = static_cast < graph_task* > ( given );
	graph* owner = task->owner;

	task->entry ( task->given );

	for ( int32_t later : task->after ) {

		graph_task& next = owner->tasks [ later ];

		if ( next.waiting.subtract ( 1 ) == 0 )
			owner->on->add ( graph_task_run, &next, owner->done );

	}

}