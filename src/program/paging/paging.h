#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "graphics/offscreen/offscreen.h"
#include "jobs/pool/pool.h"
#include "net/web/visits/visits.h"
#include "program/running/running.h"

#define PAGING_PORT 8080
#define PAGING_RATE 60
#define PAGING_RATE_MOST 240
#define PAGING_FLYING 2
#define PAGING_QUALITY 80
#define PAGING_QUALITY_LEAST 30
#define PAGING_QUALITY_STEP 5
#define PAGING_STEADY 30
#define PAGING_TURN_MOST 10000.0f
#define PAGING_NUMBER_MOST 1.0e6f
#define PAGING_CODES 127

namespace program {

	enum class paging_kind : uint8_t {

		PICTURE = 1,
		SOUND = 2

	};

	struct paging {

		net::visit_desk desk;
		net::visit* player = nullptr;
		jobs::pool workers;
		uint32_t drawn = 0;
		int32_t quality = PAGING_QUALITY;
		int32_t steady = 0;

	};

	extern const char* const paging_codes [ PAGING_CODES ];

	int32_t paging_run ( ship::player_state& state, const stock::list < stock::text >& arguments );

	int32_t paging_loop ( paging& of, ship::player_state& state, gpu::device on, int64_t interval );

	void paging_visits ( paging& of, running_turn& turn, int64_t now );

	void paging_hear ( paging& of, net::visit& from, running_turn& turn );

	bool paging_read ( const stock::text& words, const ship::game_manifest& game, os::event& out );

	os::key paging_key ( const stock::text& code );

	bool paging_numbers ( const stock::text& words, float* out, int32_t count );

	void paging_take ( running_turn& turn, const os::event& got );

	void paging_release ( running_turn& turn );

	void paging_sound ( paging& of, play::hearing_state& heard );

	bool paging_waits ( const paging& of );

	bool paging_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void paging_picture ( paging& of, const stock::list < uint8_t >& picture );

	void paging_adapt ( paging& of, bool ready );

}