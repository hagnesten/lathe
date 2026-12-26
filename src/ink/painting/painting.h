#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "ink/drawing/drawing.h"
#include "ink/effects/effects.h"
#include "ink/sweeps/sweeps.h"
#include "jobs/pool/pool.h"

#define PAINTING_BAND 128
#define PAINTING_LAYERS_MOST 32
#define PAINTING_SIDE_MOST 8192
#define PAINTING_TURNS 0.15915494f
#define PAINTING_REACH_MOST 512.0f
#define PAINTING_TILE_MOST 2048
#define PAINTING_TILE_LESS 256
#define PAINTING_TILES_MANY 16
#define PAINTING_FINER 1.4f
#define PAINTING_RED 0.2125f
#define PAINTING_GREEN 0.7154f
#define PAINTING_BLUE 0.0721f

namespace ink {

	struct paint_work {

		sweep_runs line;
		sweep_runs dashes;
		sweep_runs swept;
		stock::list < float > cells;
		stock::list < float > cover;
		stock::list < float > mask;
		stock::list < paint_layer > layers;
		effect_work effects;

	};

	struct paint_job {

		const drawing* of = nullptr;
		const drawing* whole = nullptr;
		stock::list < sheet > tiles;
		int32_t reach_x = 0;
		int32_t reach_y = 0;
		int32_t band = PAINTING_BAND;
		int32_t width = 0;
		int32_t height = 0;
		uint8_t* rgba = nullptr;

	};

	bool painting_run ( const drawing& of, int32_t width, int32_t height, uint8_t* rgba, jobs::pool* on = nullptr, const drawing* whole = nullptr );

	void painting_tiles ( paint_job& job );

	void painting_edges ( int32_t width, int32_t height, uint8_t* rgba );

	void painting_bands ( const paint_job& job, int32_t first, int32_t last );

	void painting_band ( const paint_job& job, const sweep_box& band, paint_work& work );

	void painting_shape ( const paint_job& job, const item& one, const fonts::placement& scale, const sweep_box& band, paint_work& work, paint_layer& into );

	void painting_fill ( const paint_job& job, const paint& with, const fonts::placement& back, const sweep_box& box, const sweep_box& band, const stock::list < float >& cover, paint_layer& into );

	const uint8_t* painting_texel ( const sheet_level& of, int32_t x, int32_t y, bool again );

	void painting_sheet ( const sheet& of, const paint& with, float x, float y, float far, float* out );

	void painting_color ( const paint& with, float x, float y, float* out );

	void painting_mask ( const cutout& cut, const fonts::placement& scale, const sweep_box& band, paint_work& work );

	void painting_lay ( const paint_layer& from, float opacity, const stock::list < float >* mask, mix_kind how, paint_layer& into );

	void painting_hide ( const paint_layer& by, bool alpha, const stock::list < float >* mask, paint_layer& into );

}