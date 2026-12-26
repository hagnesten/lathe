#include "play/staging/staging.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"

void play::staging_add ( world::schedule& plan, hearing_state* heard ) {

	if ( world::schedule_find ( plan, STAGING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( STAGING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = staging_tick;
	made.given = heard;
	made.module = -1;
	made.before.push ( stock::text ( ANIMATING_SYSTEM ) );
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::staging_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	stock::list < world::entity > all;
	world::query_walk walk;
	world::query_chunk chunk;
	double step = STAGING_STEP;

	if ( in.types.cutscene < 0 || in.types.cut_part < 0 )
		return;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	while ( world::query_each ( in, in.types.cutscene, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			all.push ( chunk.ids [ r ] );

	stock::sort_stable ( all, [ & ] ( world::entity a, world::entity b ) { return world::scene_key ( in, a ) < world::scene_key ( in, b ); } );

	for ( world::entity one : all ) {

		lathe::cutscene scene;
		staging_run run;

		if ( !world::cells_read ( in, one, in.types.cutscene, scene ) || scene.driven || ( !scene.playing && scene.seen < 0.0f ) )
			continue;

		run.in = &in;
		run.commands = context.commands;
		run.heard = context.record ? static_cast < hearing_state* > ( context.record->given ) : nullptr;

		float length = stock::max ( scene.length, 0.0f );
		float now = scene.seen < 0.0f ? scene.time : scene.time + static_cast < float > ( step ) * stock::max ( scene.speed, 0.0f );
		bool over = now >= length;

		run.jumped = scene.seen >= 0.0f && stock::abs ( scene.time - scene.seen ) > STAGING_JUMP;

		if ( !scene.playing ) {

			staging_step ( run, one, stock::max ( scene.seen, 0.0f ), true, 0 );
			now = scene.time;
			over = true;

		} else {

			staging_step ( run, one, stock::min ( now, length ), over, 0 );

		}

		if ( !world::entities_alive ( in.entities, one ) || !world::cells_read ( in, one, in.types.cutscene, scene ) )
			continue;

		bool again = over && scene.playing && scene.loop && length > 0.0f;

		scene.time = again ? 0.0f : scene.playing ? stock::min ( now, length ) : now;
		scene.playing = scene.playing && ( !over || again );
		scene.seen = scene.playing && !again ? scene.time : -1.0f;
		world::cells_write ( in, one, in.types.cutscene, scene );

	}

}

void play::staging_parts ( const world::world& in, world::entity one, stock::list < world::entity >& out ) {

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, one, below );

	for ( int32_t i = 0; i < count; i++ )
		if ( world::world_has ( in, below [ i ], in.types.cut_part ) )
			out.push ( below [ i ] );

}

void play::staging_step ( staging_run& run, world::entity one, float now, bool ends, int32_t deep ) {

	world::world& in = *run.in;
	stock::list < world::entity > parts;
	lathe::cutscene scene;

	if ( deep >= STAGING_DEEP || !world::cells_read ( in, one, in.types.cutscene, scene ) )
		return;

	float before = scene.seen < 0.0f ? now - 0.0001f : scene.seen;

	staging_parts ( in, one, parts );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( world::entity each : parts ) {

			lathe::cut_part part;

			if ( !world::cells_read ( in, each, in.types.cut_part, part ) )
				continue;

			float end = part.start + stock::max ( part.length, 0.0f );
			bool within = !ends && now >= part.start && now < end;
			bool passed = !part.active && scene.playing && part.start > before && part.start <= now && !within;
			world::entity target = world::cells_link ( in, part.target );

			if ( pass == 0 && part.active && !within ) {

				staging_during ( run, target, part, stock::clamp ( now, part.start, end ) - part.start, true, deep );
				staging_end ( run, target, part );
				part.active = false;

			} else if ( pass == 1 && passed ) {

				staging_begin ( run, target, part );
				staging_during ( run, target, part, stock::max ( part.length, 0.0f ), true, deep );
				staging_end ( run, target, part );

			} else if ( pass == 1 && within ) {

				if ( !part.active )
					staging_begin ( run, target, part );

				part.active = true;
				staging_during ( run, target, part, now - part.start, false, deep );

			} else {

				continue;

			}

			world::cells_write ( in, each, in.types.cut_part, part );

		}

	}

}

void play::staging_unseen ( world::world& in, world::entity one, bool hides, int32_t deep ) {

	if ( in.types.unseen < 0 || deep >= STAGING_BELOW || !world::entities_alive ( in.entities, one ) )
		return;

	bool now = world::world_has ( in, one, in.types.unseen );

	if ( hides && !now )
		world::world_add ( in, one, in.types.unseen );
	else if ( !hides && now )
		world::world_remove ( in, one, in.types.unseen );

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, one, below );
	stock::list < world::entity > children;

	for ( int32_t i = 0; i < count; i++ )
		children.push ( below [ i ] );

	for ( world::entity child : children )
		staging_unseen ( in, child, hides, deep + 1 );

}

void play::staging_begin ( staging_run& run, world::entity target, lathe::cut_part& part ) {

	world::world& in = *run.in;
	bool there = world::entities_alive ( in.entities, target );
	lathe::sound_3d source;

	part.held = 0;

	if ( part.kind == lathe::CUT_CAMERA && there ) {

		lathe::shot live;

		if ( !world::cells_read ( in, target, in.types.shot, live ) )
			world::world_add ( in, target, in.types.shot );

		part.held = live.rank;
		live.rank = STAGING_RANK + part.lane;
		live.ease = stock::max ( part.ease, 0.0f );
		world::cells_write ( in, target, in.types.shot, live );

	} else if ( part.kind == lathe::CUT_SOUND && there && world::cells_read ( in, target, in.types.sound_3d, source ) ) {

		stock::text file ( world::cells_text ( in, part.file ) );

		if ( !file.empty ( ) )
			characters_text_set ( in, target, in.types.sound_3d, 0, file );

		world::cells_read ( in, target, in.types.sound_3d, source );
		part.held = source.playing ? 1 : 0;
		source.playing = true;
		source.volume = part.value;
		source.pitch = stock::max ( part.speed, 0.05f );
		world::cells_write ( in, target, in.types.sound_3d, source );

	} else if ( part.kind == lathe::CUT_SOUND && !run.jumped && run.heard ) {

		lathe::sound_request wish;

		wish.name = world::cells_text ( in, part.file );
		wish.value = part.value;
		wish.pitch = stock::max ( part.speed, 0.05f );

		if ( wish.name [ 0 ] )
			hearing_output_ask ( run.heard, wish );

	} else if ( part.kind == lathe::CUT_WORDS && !run.jumped && run.heard ) {

		lathe::sound_request wish;

		wish.act = lathe::sound_act::CAPTION;
		wish.name = world::cells_text ( in, part.words );
		wish.setting = world::cells_text ( in, part.speaker );
		wish.seconds = stock::max ( part.length, 0.0f );
		wish.value = 1.0f;

		if ( wish.name [ 0 ] )
			hearing_output_ask ( run.heard, wish );

	} else if ( part.kind == lathe::CUT_SEND && in.types.deed_sent >= 0 && run.commands ) {

		lathe::deed_sent word;
		stock::text said ( world::cells_text ( in, part.words ) );

		word.word = lathe::event_key ( said.get ( ) );
		word.from = part.target;
		word.value = part.value;

		if ( !said.empty ( ) )
			world::commands_emit ( *run.commands, in.types.deed_sent, &word, sizeof ( word ) );

	} else if ( ( part.kind == lathe::CUT_SHOW || part.kind == lathe::CUT_HIDE ) && there && in.types.unseen >= 0 ) {

		part.held = world::world_has ( in, target, in.types.unseen ) ? 1 : 0;
		staging_unseen ( in, target, part.kind == lathe::CUT_HIDE, 0 );

	} else if ( part.kind == lathe::CUT_MOTION && there ) {

		stock::text motion ( world::cells_text ( in, part.words ) );
		lathe::animation_3d clip;
		lathe::animator_3d body;

		if ( world::cells_read ( in, target, in.types.animation_3d, clip ) ) {

			part.held = clip.playing ? 1 : 0;
			characters_text_set ( in, target, in.types.animation_3d, 0, motion );

		} else if ( world::cells_read ( in, target, in.types.animator_3d, body ) ) {

			bool fades = part.ease > 0.0f;

			characters_text_set ( in, target, in.types.animator_3d, fades ? 16 : 8, motion );
			world::cells_read ( in, target, in.types.animator_3d, body );
			( fades ? body.next_time : body.time ) = part.from;
			body.fade = stock::max ( part.ease, 0.0f );
			body.faded = 0.0f;
			body.speed = part.speed;
			body.loop = part.loop;
			body.playing = true;
			world::cells_write ( in, target, in.types.animator_3d, body );

		}

	} else if ( part.kind == lathe::CUT_CLIP && there ) {

		lathe::animator_2d mover;

		if ( world::cells_read ( in, target, in.types.animator_2d, mover ) )
			part.held = mover.playing ? 1 : 0;

	} else if ( part.kind == lathe::CUT_SCENE && there ) {

		lathe::cutscene inner;

		if ( world::cells_read ( in, target, in.types.cutscene, inner ) ) {

			inner.seen = -1.0f;
			inner.playing = false;
			inner.driven = true;
			world::cells_write ( in, target, in.types.cutscene, inner );

		}

	}

}

void play::staging_during ( staging_run& run, world::entity target, const lathe::cut_part& part, float passed, bool ends, int32_t deep ) {

	world::world& in = *run.in;
	float time = part.from + passed * part.speed;

	if ( !world::entities_alive ( in.entities, target ) )
		return;

	if ( part.kind == lathe::CUT_MOTION ) {

		lathe::animation_3d clip;

		if ( !world::cells_read ( in, target, in.types.animation_3d, clip ) )
			return;

		clip.time = time;
		clip.loop = part.loop;
		clip.playing = false;
		world::cells_write ( in, target, in.types.animation_3d, clip );

	} else if ( part.kind == lathe::CUT_CLIP ) {

		lathe::animator_2d mover;

		if ( !world::cells_read ( in, target, in.types.animator_2d, mover ) )
			return;

		if ( world::cells_link ( in, part.with ).valid ( ) )
			mover.clip = part.with;

		mover.next = lathe::entity ( );
		mover.time = time;
		mover.playing = false;
		world::cells_write ( in, target, in.types.animator_2d, mover );

	} else if ( part.kind == lathe::CUT_SCENE ) {

		lathe::cutscene inner;

		if ( !world::cells_read ( in, target, in.types.cutscene, inner ) || !inner.driven || inner.playing )
			return;

		inner.playing = true;
		world::cells_write ( in, target, in.types.cutscene, inner );
		time = stock::clamp ( time, 0.0f, stock::max ( inner.length, 0.0f ) );
		staging_step ( run, target, time, ends || time >= inner.length, deep + 1 );

		if ( !world::cells_read ( in, target, in.types.cutscene, inner ) )
			return;

		inner.playing = false;
		inner.time = time;
		inner.seen = time;
		world::cells_write ( in, target, in.types.cutscene, inner );

	}

}

void play::staging_end ( staging_run& run, world::entity target, lathe::cut_part& part ) {

	world::world& in = *run.in;

	if ( !world::entities_alive ( in.entities, target ) )
		return;

	if ( part.kind == lathe::CUT_CAMERA ) {

		lathe::shot live;

		if ( !world::cells_read ( in, target, in.types.shot, live ) || live.rank != STAGING_RANK + part.lane )
			return;

		live.rank = part.held;
		world::cells_write ( in, target, in.types.shot, live );

	} else if ( part.kind == lathe::CUT_SOUND ) {

		lathe::sound_3d source;

		if ( !world::cells_read ( in, target, in.types.sound_3d, source ) )
			return;

		source.playing = part.held != 0;
		world::cells_write ( in, target, in.types.sound_3d, source );

	} else if ( part.kind == lathe::CUT_SHOW || part.kind == lathe::CUT_HIDE ) {

		staging_unseen ( in, target, part.held != 0, 0 );

	} else if ( part.kind == lathe::CUT_MOTION ) {

		lathe::animation_3d clip;

		if ( !world::cells_read ( in, target, in.types.animation_3d, clip ) )
			return;

		clip.playing = part.held != 0;
		world::cells_write ( in, target, in.types.animation_3d, clip );

	} else if ( part.kind == lathe::CUT_SCENE ) {

		lathe::cutscene inner;

		if ( !world::cells_read ( in, target, in.types.cutscene, inner ) )
			return;

		inner.playing = false;
		inner.driven = false;
		inner.seen = -1.0f;
		world::cells_write ( in, target, in.types.cutscene, inner );

	}

}