#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/motions/motions.h"
#include "content/guests/acting/acting.h"
#include "content/guests/sheets/sheets.h"
#include "content/guests/turning/turning.h"

#define MIMING_LONGEST 3600.0f
#define MIMING_SHORTEST 0.01f
#define MIMING_SAMPLES 20000
#define MIMING_KEYS_MOST 65536
#define MIMING_CURVES_MOST 4096
#define MIMING_WITHIN 0.0002f
#define MIMING_BODY 95

namespace content {

	enum class mime_kind : uint8_t {

		TURN,
		MOVE,
		SIZE,
		ANGLES

	};

	struct mime_key {

		float time = 0.0f;
		float value [ 4 ] = { };
		float in [ 4 ] = { };
		float out [ 4 ] = { };
		bool held [ 4 ] = { };

	};

	struct mime_curve {

		stock::text joint;
		mime_kind kind = mime_kind::TURN;
		stock::list < mime_key > keys;

	};

	void miming_clip ( const sheet& from, int32_t node, guest_tally& tally, guest_clip& out );

	void miming_list ( const sheet& from, int32_t list, mime_kind kind, guest_tally& tally, stock::list < mime_curve >& out );

	bool miming_curve ( const sheet& from, int32_t node, mime_curve& out );

	float miming_slope ( const sheet& from, int32_t node, const char* name, const char* part, bool& held );

	void miming_floats ( const sheet& from, int32_t list, guest_tally& tally );

	void miming_track ( const mime_curve& from, float start, float length, animation::motion_track& out );

	int32_t miming_before ( const mime_curve& from, float time );

	void miming_sample ( const mime_curve& from, float time, float* out );

	void miming_mirror ( mime_kind kind, const float* in, float* out );

}