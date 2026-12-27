#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "stock/containers/list/list.h"
#include "world/schedule/schedule.h"
#include "input/moments/moments.h"
#include "graphics/eclipsing/rules/rules.h"
#include "play/stenciling/stenciling.h"

#define TIMING_RATE 60
#define TIMING_RATE_LEAST 1
#define TIMING_RATE_MOST 1000
#define TIMING_CATCH_UP 5
#define TIMING_FRAMES_SCREEN ( -1 )
#define TIMING_FRAMES_MOST 1000
#define TIMING_CATCH_UP_MOST 120
#define TIMING_SPEED_LEAST 0.01
#define TIMING_KEEP 10.0
#define TIMING_KEEP_MOST 86400.0
#define TIMING_SPEED_MOST 100.0
#define TIMING_SECOND 1000000000.0
#define TIMING_EVERY_MOST 1000
#define TIMING_SEED 1
#define TIMING_SEED_NEW 0
#define TIMING_POSED_JOINTS_MOST 1000000

namespace play {

	struct system_rule {

		stock::text name;
		int32_t every = 1;
		int32_t offset = 0;
		bool off = false;

	};

	struct timing {

		int32_t rate = TIMING_RATE;
		int32_t catch_up = TIMING_CATCH_UP;
		int32_t frames = TIMING_FRAMES_SCREEN;
		double speed = 1.0;
		bool smooth = true;
		bool by_sound = false;
		int64_t seed = TIMING_SEED;
		int32_t posed_joints = 0;
		int32_t stencils = STENCILING_MOST;
		bool picture_pages = true;
		bool tight_sprites = true;
		graphics::cull_rules culling;
		input::moment_rules moments;
		double keep = TIMING_KEEP;
		stock::list < system_rule > rules;

	};

	double timing_step ( const timing& with );

	int64_t timing_interval ( const timing& with );

	double timing_speed_now ( double project, const world::world* in );

	int64_t timing_interval_now ( const timing& with, const world::world* in );

	uint64_t timing_seed ( const timing& with );

	bool timing_default ( const timing& with );

	bool timing_check ( const timing& with, stock::text& why );

	void timing_write ( const timing& with, stock::lines_writer& out );

	bool timing_read ( const stock::lines_document& document, int32_t line, timing& out, stock::text& why );

	bool timing_set ( timing& into, const stock::text& field, const stock::text& value, stock::text& why );

	bool timing_field ( const stock::text& field );

	bool timing_rule_read ( const stock::lines_document& document, int32_t line, timing& out, stock::text& why );

	bool timing_rule_set ( timing& into, const stock::text& name, int32_t every, int32_t offset, bool off, stock::text& why );

	const system_rule* timing_rule_find ( const timing& with, const stock::text& name );

	void timing_apply ( const timing& with, world::schedule& plan );

}