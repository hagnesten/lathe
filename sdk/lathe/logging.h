#pragma once

#include "basics.h"
#include "report.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct report {

		context* at = nullptr;

		template < typename... kinds >
		void say ( report_level level, const char* words, const kinds&... given ) const {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			if ( at->calls->report_say )
				at->calls->report_say ( at, level, words, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		template < typename... kinds >
		void detail ( const char* words, const kinds&... given ) const {

			say ( report_level::DETAIL, words, given... );

		}

		template < typename... kinds >
		void note ( const char* words, const kinds&... given ) const {

			say ( report_level::NOTE, words, given... );

		}

		template < typename... kinds >
		void warning ( const char* words, const kinds&... given ) const {

			say ( report_level::WARNING, words, given... );

		}

		template < typename... kinds >
		void fault ( const char* words, const kinds&... given ) const {

			say ( report_level::FAULT, words, given... );

		}

		template < typename... kinds >
		bool check ( bool held, const report_spot& words, const kinds&... given ) const {

			if ( held )
				return true;

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			if ( at->calls->report_check )
				at->calls->report_check ( at, &words, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

			return false;

		}

	};

}