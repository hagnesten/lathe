#pragma once

#include "basics.h"
#include "vectors.h"
#include "report.h"
#include "math.h"

namespace lathe {

	struct aim_calls {

		void ( *line ) ( void* self, const vector3d* from, const vector3d* to, const vector4* ink ) = nullptr;
		void ( *words ) ( void* self, const vector3d* at, const char* said, const report_value* given, int32_t count ) = nullptr;
		void ( *say ) ( void* self, const char* said, const report_value* given, int32_t count ) = nullptr;
		void ( *run ) ( void* self, const char* command, const report_value* given, int32_t count ) = nullptr;
		const char* ( *answer ) ( void* self ) = nullptr;
		double* ( *keep ) ( void* self, const char* key, double fallback, bool shared ) = nullptr;
		int32_t ( *selected_count ) ( void* self ) = nullptr;
		uint64_t ( *selected ) ( void* self, int32_t index ) = nullptr;

	};

	struct aim {

		bool over = false;
		bool flat = false;
		bool pressed = false;
		bool held = false;
		bool released = false;
		bool shift = false;
		bool control = false;
		uint64_t on = 0;
		vector3d point;
		vector3 normal = { 0.0f, 1.0f, 0.0f };
		const aim_calls* calls = nullptr;
		void* self = nullptr;

		void line ( const vector3d& from, const vector3d& to, const vector4& ink ) {

			calls->line ( self, &from, &to, &ink );

		}

		void ring ( const vector3d& middle, const vector3& around, float radius, const vector4& ink ) {

			bool steep = around.y * around.y > 0.8f;
			vector3 side = steep ? vector3 { 0.0f, around.z, -around.y } : vector3 { -around.z, 0.0f, around.x };
			float long_side = sqrt ( side.x * side.x + side.y * side.y + side.z * side.z );

			if ( long_side <= 0.0f )
				return;

			side = { side.x / long_side, side.y / long_side, side.z / long_side };

			vector3 other = { around.y * side.z - around.z * side.y, around.z * side.x - around.x * side.z, around.x * side.y - around.y * side.x };
			vector3d last;

			for ( int32_t i = 0; i <= 32; i++ ) {

				float turn = 6.2831853f * static_cast < float > ( i ) / 32.0f;
				float along = radius * cos ( turn );
				float across = radius * sin ( turn );
				vector3d next = {
					middle.x + static_cast < double > ( side.x * along + other.x * across ),
					middle.y + static_cast < double > ( side.y * along + other.y * across ),
					middle.z + static_cast < double > ( side.z * along + other.z * across )
				};

				if ( i > 0 )
					line ( last, next, ink );

				last = next;

			}

		}

		template < typename... kinds >
		void words ( const vector3d& at, const char* said, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->words ( self, &at, said, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		template < typename... kinds >
		void say ( const char* said, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->say ( self, said, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		template < typename... kinds >
		void run ( const char* command, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->run ( self, command, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		const char* answer ( ) const {

			return calls->answer ( self );

		}

		double& keep ( const char* key, double fallback = 0.0 ) {

			return *calls->keep ( self, key, fallback, false );

		}

		double& share ( const char* key, double fallback = 0.0 ) {

			return *calls->keep ( self, key, fallback, true );

		}

		int32_t selected_count ( ) const {

			return calls->selected_count ( self );

		}

		uint64_t selected ( int32_t index ) const {

			return calls->selected ( self, index );

		}

	};

}