#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "match/joined/joined.h"
#include "sound/speech/microphone/microphone.h"
#include "sound/speech/talking/talking.h"

#define VOICES_QUIET 0.002f
#define VOICES_HANG 10
#define VOICES_KEPT 10000000000ll

namespace match {

	struct voice_sender {

		sound::microphone from;
		sound::talker mouth;
		uint32_t number = 0;
		int32_t quiet = VOICES_HANG;
		int64_t last = 0;
		float loud = 0.0f;
		stock::list < uint8_t > bytes;

	};

	struct voices {

		bool talking = false;
		bool refused = false;
		voice_sender* own = nullptr;

		voices ( ) = default;

		voices ( const voices& ) = delete;

		voices& operator = ( const voices& ) = delete;

		~voices ( );

	};

	void voices_talk ( voices& of, bool on );

	void voices_stop ( voices& of );

	bool voices_send ( voices& of, net::client_side& session, int64_t now );

	void voices_play ( joined& to, int64_t now );

	void voices_place ( world::world& in, play::hearing_state& ears, float range );

	void voices_shape ( const play::hearing_state& ears, const stock::vector3d& place, float range, play::speaker& one );

	bool voices_speaking ( const voices& of, const joined& at, int32_t slot );

}