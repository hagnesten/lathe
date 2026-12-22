#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "sound/mixing/voice/voice.h"

namespace sound {

	enum class mixer_order : int32_t {

		PLAY,
		STOP,
		PAUSE,
		RESUME,
		SEEK,
		VOLUME,
		PAN,
		PLACE,
		FACE,
		MATRIX,
		PITCH,
		SPEED,
		TONE,
		ECHO,
		LOOPING,
		PRIORITY,
		ROUTE,
		FORGET,
		BUS_OPEN,
		BUS_GAIN,
		BUS_MUTE,
		BUS_SOLO,
		BUS_MOST,
		BUS_SEND,
		BUS_INSERT,
		BUS_TAP,
		BUS_CLOSE,
		BUS_PARENT,
		EFFECT_SET,
		HEADPHONES

	};

	struct mixer_command {

		mixer_order order = mixer_order::PLAY;
		int32_t slot = 0;
		uint32_t generation = 0;
		int32_t number = 0;
		int32_t frames = 0;
		int64_t at = 0;
		int64_t due = -1;
		float value = 0.0f;
		const void* thing = nullptr;
		stream_source* stream = nullptr;
		voice_settings how;
		bool has_matrix = false;
		float matrix [ VOICE_MATRIX_ROOM ] = { };

	};

	struct command_queue {

		mixer_command* slots = nullptr;
		int64_t room = 0;
		stock::atomic < int64_t > head;
		stock::atomic < int64_t > tail;
		stock::spin producers;

		command_queue ( ) = default;

		~command_queue ( );

		command_queue ( const command_queue& ) = delete;

		command_queue& operator = ( const command_queue& ) = delete;

		bool make ( int32_t wanted );

		void clear ( );

		bool push ( const mixer_command& command );

		bool pop ( mixer_command& command );

		int64_t waiting ( ) const;

	};

}