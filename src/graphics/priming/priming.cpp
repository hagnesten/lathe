#include "graphics/priming/priming.h"
#include "graphics/meshes/meshes.h"
#include "graphics/readying/readying.h"
#include "graphics/shaders/shaders.h"

bool graphics::priming_start ( prime_crew& crew ) {

	os::thread_settings how;

	how.name = "lathe materials";
	how.priority = os::thread_priority::LOW;
	how.driver = true;
	crew.stopping = false;

	return crew.thread.start ( priming_work, &crew, how );

}

void graphics::priming_stop ( prime_crew& crew ) {

	crew.guard.take ( );
	crew.stopping = true;
	crew.work.wake_all ( );
	crew.guard.give ( );
	crew.thread.join ( );

}

void graphics::priming_ask ( mesh_drawer& drawer, const paint_ask& ask ) {

	prime_crew& crew = *drawer.priming;
	os::lock_hold held ( crew.guard );

	for ( prime_job* job : crew.jobs ) {

		if ( !paints_same ( job->asked, ask ) )
			continue;

		job->again = job->again || job->busy || job->step != prime_step::CODE;

		return;

	}

	prime_job* made = stock::create < prime_job > ( stock::memory_tag::ASSETS );

	made->root = drawer.content_root;
	made->asked = ask;
	made->asked.traced = drawer.met != nullptr;
	made->asked.walked = drawer.walks;
	made->liquid = drawer.pours;
	crew.jobs.push ( made );
	crew.work.wake_all ( );

}

void graphics::priming_step ( mesh_drawer& drawer ) {

	if ( !drawer.priming || drawer.priming->finished.load ( ) == drawer.priming->seen )
		return;

	prime_crew& crew = *drawer.priming;
	os::lock_hold held ( crew.guard );

	crew.seen = crew.finished.load ( );

	for ( int32_t i = crew.jobs.count ( ) - 1; i >= 0; i-- ) {

		prime_job& job = *crew.jobs [ i ];

		if ( job.busy || priming_waits ( job ) )
			continue;

		if ( job.again || ( job.step == prime_step::READ && drawer.pours && !job.liquid ) ) {

			priming_drop ( drawer, job );
			job.again = false;
			job.liquid = drawer.pours;
			job.asked.traced = drawer.met != nullptr;
			job.asked.walked = drawer.walks;
			job.step = prime_step::CODE;

		} else if ( job.step == prime_step::READ )
			priming_make ( drawer, job );

		if ( job.step != prime_step::BUILT ) {

			crew.work.wake_all ( );

			continue;

		}

		priming_show ( drawer, job );
		stock::destroy ( crew.jobs [ i ] );
		crew.jobs.remove ( i );

	}

}

void graphics::priming_finish ( mesh_drawer& drawer ) {

	if ( !drawer.priming )
		return;

	prime_crew& crew = *drawer.priming;

	while ( true ) {

		priming_step ( drawer );

		os::lock_hold held ( crew.guard );

		if ( crew.jobs.empty ( ) )
			return;

		while ( crew.finished.load ( ) == crew.seen )
			crew.rest.wait ( crew.guard );

	}

}

void graphics::priming_end ( mesh_drawer& drawer ) {

	if ( !drawer.priming )
		return;

	prime_crew& crew = *drawer.priming;
	os::lock_hold held ( crew.guard );

	for ( prime_job* job : crew.jobs ) {

		while ( job->busy )
			crew.rest.wait ( crew.guard );

		priming_drop ( drawer, *job );
		stock::destroy ( job );

	}

	crew.jobs.clear ( );

}

bool graphics::priming_waits ( const prime_job& job ) {

	return job.step == prime_step::CODE || job.step == prime_step::PIPELINES;

}

void graphics::priming_make ( mesh_drawer& drawer, prime_job& job ) {

	job.step = prime_step::BUILT;
	job.made.program.asked = job.asked;
	paints_fill ( drawer, job.made, job.program );

	if ( !job.made.pixel.value )
		return;

	if ( job.liquid && job.liquid_program.problem.empty ( ) )
		liquids_shaders ( drawer, job.liquid_program, job.made_liquid );

	stock::list < ready_plain > plains;

	for ( const material_slot& look : drawer.looks )
		if ( look.paint >= 0 && paints_same ( drawer.paints [ look.paint ].program.asked, job.asked ) )
			readying_plains ( drawer, look.look, plains );

	for ( const ready_plain& one : plains ) {

		if ( !one.liquid )
			paints_pipeline ( job.made, *one.plain );
		else if ( one.plain->traced ? job.made_liquid.met.value : job.made_liquid.pixel.value )
			liquids_pipeline ( job.made_liquid, job.made.layout, *one.plain, one.faces );

	}

	for ( int32_t i = 0; i < job.made.pipelines.count ( ); i++ )
		priming_plan ( drawer, job, *job.made.pipelines [ i ].plain, job.made.pipelines [ i ].own, i, false );

	for ( int32_t i = 0; i < job.made_liquid.pipelines.count ( ); i++ )
		priming_plan ( drawer, job, *job.made_liquid.pipelines [ i ].plain, job.made_liquid.pipelines [ i ].own, i, true );

	if ( !job.pipelines.empty ( ) )
		job.step = prime_step::PIPELINES;

}

void graphics::priming_plan ( mesh_drawer& drawer, prime_job& job, const sampled_pipeline& plain, const sampled_pipeline& own, int32_t at, bool liquid ) {

	for ( int32_t s = 0; s < SAMPLING_COUNTS; s++ ) {

		if ( !plain.made [ 0 ] [ s ].value )
			continue;

		prime_pipeline one;
		gpu::pipeline_desc desc = own.desc;

		sampling_shape ( desc, 1 << s );
		one.at = at;
		one.samples = s;
		one.liquid = liquid;

		if ( gpu::pipeline_prepare ( drawer.on, desc, one.work ) )
			job.pipelines.push ( stock::move ( one ) );

	}

}

void graphics::priming_show ( mesh_drawer& drawer, prime_job& job ) {

	for ( prime_pipeline& one : job.pipelines ) {

		sampled_pipeline& into = one.liquid ? job.made_liquid.pipelines [ one.at ].own : job.made.pipelines [ one.at ].own;

		into.made [ 0 ] [ one.samples ] = gpu::pipeline_finish ( drawer.on, one.work );

	}

	job.pipelines.clear ( );

	for ( int32_t i = 0; i < drawer.paints.count ( ); i++ ) {

		paint_slot& into = drawer.paints [ i ];

		if ( !paints_same ( into.program.asked, job.asked ) )
			continue;

		into.problem = job.made.problem;

		if ( !job.made.pixel.value ) {

			into.program.files = stock::move ( job.made.program.files );

			return;

		}

		paints_drop ( drawer, into );
		into = stock::move ( job.made );
		job.made = paint_slot ( );

		if ( job.made_liquid.pixel.value ) {

			job.made_liquid.paint = i;
			job.made_liquid.version = into.version;
			liquids_put ( drawer, job.made_liquid );

		}

		for ( material_slot& look : drawer.looks ) {

			look.sent = look.sent && look.paint != i;
			look.gathered = look.gathered && look.paint != i;

		}

		return;

	}

	priming_drop ( drawer, job );

}

void graphics::priming_drop ( mesh_drawer& drawer, prime_job& job ) {

	for ( prime_pipeline& one : job.pipelines )
		gpu::pipeline_destroy ( drawer.on, gpu::pipeline_finish ( drawer.on, one.work ) );

	job.pipelines.clear ( );
	paints_drop ( drawer, job.made );
	liquids_drop ( drawer, job.made_liquid );
	job.made = paint_slot ( );
	job.made_liquid = liquid_look ( );

}

void graphics::priming_work ( void* given ) {

	prime_crew& crew = *static_cast < prime_crew* > ( given );

	crew.guard.take ( );

	while ( !crew.stopping ) {

		prime_job* job = nullptr;

		for ( prime_job* one : crew.jobs )
			if ( !job && priming_waits ( *one ) )
				job = one;

		if ( !job ) {

			crew.work.wait ( crew.guard );

			continue;

		}

		bool code = job->step == prime_step::CODE;

		job->busy = true;
		crew.guard.give ( );

		if ( code ) {

			paints_compile ( job->root, job->asked, paint_use::MESH, job->program );

			if ( job->liquid )
				paints_compile ( job->root, job->asked, paint_use::LIQUID, job->liquid_program );

		} else {

			for ( prime_pipeline& one : job->pipelines )
				gpu::pipeline_build ( one.work );

		}

		crew.guard.take ( );
		job->busy = false;
		job->step = code ? prime_step::READ : prime_step::BUILT;
		crew.finished.add ( 1 );
		crew.rest.wake_all ( );

	}

	crew.guard.give ( );

}