#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "play/characters/characters.h"

#define FIGURES_BYTES_MOST 256
#define FIGURES_TICKS_MOST 4096
#define FIGURES_SECONDS_MOST 1.0
#define FIGURES_VALUE_CLOSE 0.01f
#define FIGURES_PHASE_CLOSE 0.004f
#define FIGURES_FADE_CLOSE 0.02f

namespace net {

	struct figure {

		int64_t tick = -1;
		stock::list < uint8_t > bytes;

	};

	struct figure_run {

		int64_t from = -1;
		int64_t at = -1;
		play::character_work work;

	};

	bool figures_same ( const figure& a, const figure& b );

	void figures_write ( const figure& now, const figure* base, stock::pack_writer& out );

	bool figures_read ( stock::pack_reader& in, const figure* base, figure& out );

	bool figures_start ( const world::world& in, world::entity one, const figure& from, figure_run& out );

	bool figures_again ( const world::world& in, world::entity one, figure_run& of );

	void figures_advance ( figure_run& of, int64_t to, double step );

	bool figures_at ( const world::world& in, world::entity one, const figure& from, double when, double step, figure_run& kept, play::character_work& out );

	bool figures_close ( const play::character_work& a, const play::character_work& b );

	bool figures_near ( float a, float b, float apart );

	void figures_capture ( const world::world& in, world::entity one, int64_t tick, double step, figure_run& kept, figure& out );

}