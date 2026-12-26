#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/text/text.h"
#include "animation/clips/clips.h"
#include "content/guests/casting/casting.h"
#include "content/guests/miming/miming.h"
#include "content/guests/turning/turning.h"

#define PUPPETING_OLD 111
#define PUPPETING_OBJECT 1
#define PUPPETING_CAMERA 20
#define PUPPETING_SOUND 82
#define PUPPETING_LIGHT 108
#define PUPPETING_SPRITE 212
#define PUPPETING_CLIPS_MOST 256
#define PUPPETING_KEYS_MOST 20000
#define PUPPETING_SAMPLES 2000
#define PUPPETING_STEPS 8
#define PUPPETING_KEY_CLIP 30
#define PUPPETING_STEEP 1000.0

namespace content {

	struct guest_dot {

		double time = 0.0;
		double value = 0.0;
		double in = 0.0;
		double out = 0.0;
		double before = 1.0 / 3.0;
		double after = 1.0 / 3.0;
		bool held = false;

	};

	struct guest_puppet {

		guest_turn& turn;
		int32_t stand = CENSUS_NONE;
		const sheet* from = nullptr;
		int32_t node = SHEETS_NONE;
		double start = 0.0;
		double length = 1.0;
		double rate = 60.0;
		animation::clip_data made;

	};

	struct guest_dial {

		int32_t kind = 0;
		const char* from = nullptr;
		const char* to = nullptr;
		int32_t flat = 0;
		double scale = 1.0;
		bool stepped = false;

	};

	struct guest_role {

		int32_t stand = CENSUS_NONE;
		uint32_t target = CLIPS_SELF;
		double across = 1.0;
		bool mirrored = false;

	};

	void puppeting_put ( guest_turn& turn, int32_t stand, uint64_t key );

	void puppeting_old ( guest_turn& turn, const guest_part& part, stock::list < guest_link >& out, double& pace );

	void puppeting_machine ( guest_turn& turn, const guest_link& link, stock::list < guest_link >& out, double& pace );

	void puppeting_swap ( const sheet& from, int32_t body, stock::list < guest_link >& out );

	void puppeting_add ( stock::list < guest_link >& out, const guest_link& link );

	bool puppeting_clip ( guest_turn& turn, int32_t stand, uint64_t key, const guest_link& link, int32_t order, uint64_t& made );

	bool puppeting_role ( guest_puppet& in, const stock::text& path, guest_role& out );

	bool puppeting_turned ( const guest_turn& turn, const guest_stand& stand );

	uint32_t puppeting_channel ( guest_puppet& in, const char* name );

	void puppeting_dots ( const guest_puppet& in, int32_t curve, const char* part, stock::list < guest_dot >& out );

	double puppeting_slope ( const sheet& from, int32_t node, const char* name, const char* part, bool& held );

	void puppeting_track ( guest_puppet& in, uint32_t target, uint32_t channel, const stock::list < guest_dot >& dots, double scale, bool stepped );

	void puppeting_key ( animation::clip_track& to, double time, double value, uint32_t curve );

	double puppeting_between ( const guest_dot& a, const guest_dot& b, double share );

	void puppeting_moves ( guest_puppet& in );

	void puppeting_sizes ( guest_puppet& in );

	void puppeting_angles ( guest_puppet& in );

	void puppeting_turns ( guest_puppet& in );

	void puppeting_turn ( guest_puppet& in, const guest_role& role, const mime_curve& curve );

	void puppeting_floats ( guest_puppet& in );

	void puppeting_pictures ( guest_puppet& in );

	void puppeting_picture ( guest_puppet& in, const guest_role& role, int32_t curve );

	void puppeting_events ( guest_puppet& in );

	const guest_part* puppeting_part ( const guest_turn& turn, int32_t stand, int32_t type );

}