#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "graphics/offscreen/offscreen.h"
#include "jobs/pool/pool.h"
#include "net/web/visits/visits.h"
#include "program/running/running.h"
#include "video/vp8_writing/vp8_writing.h"

#define PAGING_PORT 8080
#define PAGING_RATE 60
#define PAGING_RATE_MOST 240
#define PAGING_FLYING 2
#define PAGING_WHOLE_REST 1000000000ll
#define PAGING_FINER_STEP 4
#define PAGING_FINEST 4
#define PAGING_BUSY 8
#define PAGING_QUALITY 80
#define PAGING_QUALITY_LEAST 30
#define PAGING_QUALITY_STEP 5
#define PAGING_STEADY 30
#define PAGING_TURN_MOST 10000.0f
#define PAGING_NUMBER_MOST 1.0e6f
#define PAGING_CODES 127
#define PAGING_TOUCHES 4
#define PAGING_TOUCH_NUMBERS 10
#define PAGING_TOUCH_IDS 65536.0f
#define PAGING_TILT_MOST 90.0f
#define PAGING_TWIST_MOST 360.0f
#define PAGING_UNIT_LEAST 0.1f
#define PAGING_UNIT_MOST 10.0f

namespace program {

	enum class paging_kind : uint8_t {

		PICTURE = 1,
		SOUND = 2,
		FILM = 3

	};

	struct paging {

		net::visit_desk desk;
		net::visit* player = nullptr;
		jobs::pool workers;
		video::vp8_writer film;
		int64_t whole_from = 0;
		int32_t finer = 0;
		uint32_t drawn = 0;
		int32_t quality = PAGING_QUALITY;
		int32_t steady = 0;
		stock::text typing;

	};

	extern const char* const paging_codes [ PAGING_CODES ];

	int32_t paging_run ( ship::player_state& state, const stock::list < stock::text >& arguments );

	int32_t paging_loop ( paging& of, ship::player_state& state, gpu::device on, int64_t interval );

	void paging_visits ( paging& of, running_turn& turn, int64_t now );

	void paging_ask ( paging& of, play::play_state& shown, int64_t now );

	stock::text paging_typing ( const gui::context& ui );

	bool paging_sense ( const stock::text& words, play::phoning_state& into, int64_t now );

	void paging_hear ( paging& of, net::visit& from, running_turn& turn, int64_t now );

	bool paging_read ( const stock::text& words, const ship::game_manifest& game, os::event& out );

	bool paging_touch ( const stock::text& words, os::event_kind kind, const ship::game_manifest& game, os::event& out );

	bool paging_unit ( const stock::text& words, float& out );

	os::key paging_key ( const stock::text& code );

	template < typename real > bool paging_numbers ( const stock::text& words, real* out, int32_t count ) {

		int32_t at = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( i > 0 && ( at >= words.size ( ) || words [ at++ ] != ' ' ) )
				return false;

			stock::scanned read = stock::scan_real ( words.get ( ) + at, words.size ( ) - at, out [ i ] );

			if ( !read.fine || !( stock::abs ( out [ i ] ) <= PAGING_NUMBER_MOST ) )
				return false;

			at += read.used;

		}

		return at == words.size ( );

	}

	void paging_take ( running_turn& turn, const os::event& got );

	void paging_release ( running_turn& turn );

	void paging_sound ( paging& of, play::hearing_state& heard );

	bool paging_ready ( const net::visit& one );

	bool paging_waits ( const paging& of );

	const net::visit* paging_leader ( const paging& of );

	bool paging_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void paging_show ( paging& of, const stock::list < uint8_t >& pixels, int32_t width, int32_t height, int64_t now );

	void paging_picture ( paging& of, const stock::list < uint8_t >& picture );

	void paging_film ( paging& of, const stock::list < uint8_t >& pixels, int32_t width, int32_t height, int64_t now );

	void paging_adapt ( paging& of, bool ready );

}