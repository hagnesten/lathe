#pragma once

#include "basics.h"
#include "report.h"

namespace lathe {

	enum class errand_kind : int32_t {

		NUMBER,
		WHOLE,
		TRUTH,
		TEXT

	};

	struct errand_value {

		double number = 0.0;
		const char* text = "";

	};

	struct errand_input {

		const char* name = "";
		errand_kind kind = errand_kind::NUMBER;
		const char* fallback = "";
		bool required = true;

	};

	struct desk_calls {

		bool ( *run ) ( void* self, const char* command, const report_value* given, int32_t count ) = nullptr;
		const char* ( *answer ) ( void* self ) = nullptr;
		int32_t ( *selected_count ) ( void* self ) = nullptr;
		uint64_t ( *selected ) ( void* self, int32_t index ) = nullptr;
		void ( *say ) ( void* self, const char* words, const report_value* given, int32_t count ) = nullptr;
		void ( *refuse ) ( void* self, const char* words, const report_value* given, int32_t count ) = nullptr;
		uint64_t ( *owner ) ( void* self ) = nullptr;

	};

	struct desk {

		const desk_calls* calls = nullptr;
		void* self = nullptr;

		template < typename... kinds >
		bool run ( const char* command, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			return calls->run ( self, command, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		const char* answer ( ) const {

			return calls->answer ( self );

		}

		int32_t selected_count ( ) const {

			return calls->selected_count ( self );

		}

		uint64_t selected ( int32_t index ) const {

			return calls->selected ( self, index );

		}

		uint64_t owner ( ) const {

			return calls->owner ( self );

		}

		template < typename... kinds >
		void say ( const char* words, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->say ( self, words, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		template < typename... kinds >
		void refuse ( const char* words, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->refuse ( self, words, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

	};

	struct pane;

	struct aim;

	struct errand_info {

		const char* name = "";
		const char* title = "";
		const char* tip = "";
		const char* menu = "";
		const char* keys = "";
		const errand_input* inputs = nullptr;
		int32_t input_count = 0;
		void ( *run ) ( desk& at, const errand_value* given ) = nullptr;
		const char* const* parts = nullptr;
		int32_t part_count = 0;
		void ( *build ) ( desk& at, const void* const* parts ) = nullptr;
		void ( *show ) ( pane& at, const void* const* parts ) = nullptr;
		void ( *aims ) ( aim& at ) = nullptr;

	};

}