#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define NETWORK_NARROW 640.0f
#define NETWORK_TICK_WIDTH 60.0f
#define NETWORK_PLAYER_WIDTH 40.0f
#define NETWORK_HIT_WIDTH 40.0f
#define NETWORK_REWOUND_WIDTH 56.0f
#define NETWORK_RESULT_WIDTH 40.0f
#define NETWORK_LIST_SHARE 3.0f
#define NETWORK_PICTURE_SHARE 2.0f
#define NETWORK_REACH 1.0
#define NETWORK_ROOM 1.4
#define NETWORK_MARK 5.0f

namespace workshop {

	void views_network ( shell& made );

	void views_network_shots ( shell& made, bool narrow );

	void views_network_head ( shell& made, const char* key, const char* rows );

	int32_t views_network_cell ( shell& made, const char* words, float width, float share, gui::tone ink );

	void views_network_result ( shell& made, const char* words, float width, float share, bool waiting, bool good );

	void views_network_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_network_place ( const net::shot& one, const double* place, double& along, double& across );

}