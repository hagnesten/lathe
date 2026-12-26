#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/guests/turning/turning.h"

#define SPARKING_KIND 198
#define SPARKING_DRAWN 199
#define SPARKING_KEYS 8
#define SPARKING_GRAVITY 9.81
#define SPARKING_MOST 4096
#define SPARKING_TIME 65535.0
#define SPARKING_CONE 4
#define SPARKING_NOT_DRAWN 5
#define SPARKING_MESH 4

namespace content {

	struct guest_ramp {

		double at [ SPARKING_KEYS ] = { };
		double colors [ SPARKING_KEYS ] [ 4 ] = { };
		int32_t count = 0;

	};

	void sparking_put ( guest_turn& turn, const guest_stand& stand, const guest_part& part, uint64_t key, const stock::text& name );

	double sparking_level ( const guest_part& part, const char* module, const char* field, double otherwise );

	double sparking_curve ( const sheet& from, int32_t curve, bool last );

	double sparking_spread ( const guest_part& part );

	bool sparking_on ( const guest_part& part, const char* module );

	int32_t sparking_node ( const guest_part& part, const char* module, const char* field );

	void sparking_color ( const sheet& from, int32_t node, double out [ 4 ] );

	void sparking_channels ( const sheet& from, int32_t node, double out [ 4 ] );

	void sparking_ramp ( const sheet& from, int32_t gradient, guest_ramp& out );

	void sparking_keys ( const sheet& from, int32_t gradient, const char* time, const char* count, guest_ramp& out );

	void sparking_mixed ( const guest_ramp& from, double at, double out [ 4 ] );

	void sparking_time ( guest_ramp& into, double at );

	void sparking_ramp_write ( guest_turn& turn, uint64_t key, const guest_ramp& ramp );

}