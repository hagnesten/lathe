#pragma once

#include "basics.h"

namespace lathe {

	enum cut_kind : uint32_t {

		CUT_CAMERA,
		CUT_SOUND,
		CUT_WORDS,
		CUT_MOTION,
		CUT_CLIP,
		CUT_SHOW,
		CUT_HIDE,
		CUT_SEND,
		CUT_SCENE

	};

	struct cutscene {

		float length = 10.0f;
		float rate = 30.0f;
		float time = 0.0f;
		float speed = 1.0f;
		bool playing = false;
		bool loop = false;
		bool driven = false;
		bool spare = false;
		float seen = -1.0f;

		void play ( float from = 0.0f ) {

			time = from;
			seen = -1.0f;
			playing = true;

		}

		void skip ( ) {

			time = playing ? length : time;

		}

	};

	struct cut_part {

		entity target;
		entity with;
		text file;
		text words;
		text speaker;
		uint32_t kind = CUT_CAMERA;
		int32_t lane = 0;
		float start = 0.0f;
		float length = 2.0f;
		float ease = 0.0f;
		float from = 0.0f;
		float value = 1.0f;
		float speed = 1.0f;
		bool loop = false;
		bool active = false;
		bool spare [ 2 ] = { };
		int32_t held = 0;

	};

}