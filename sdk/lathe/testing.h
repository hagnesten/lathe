#pragma once

#include "basics.h"
#include "report.h"
#include "registry.h"
#include "engine.h"
#include "world.h"
#include "logging.h"

namespace lathe {

	struct trial_calls {

		bool ( *step ) ( void* self, int64_t ticks ) = nullptr;
		int64_t ( *tick ) ( void* self ) = nullptr;
		double ( *length ) ( void* self ) = nullptr;
		bool ( *hold ) ( void* self, const char* action, int64_t ticks, float x, float y, int32_t player ) = nullptr;
		void ( *fail ) ( void* self, const report_spot* where, const report_value* given, int32_t count ) = nullptr;
		int32_t ( *ask ) ( void* self, const query_info* asked ) = nullptr;
		void ( *settle ) ( void* self ) = nullptr;
		entity ( *made ) ( void* self, entity which ) = nullptr;
		entity ( *named ) ( void* self, const char* name ) = nullptr;
		const void* ( *look ) ( void* self, entity which, int32_t type ) = nullptr;
		int32_t ( *faults ) ( void* self ) = nullptr;

	};

	template < typename type >
	struct writes_to {

		enum : bool { value = false };

	};

	template < typename type >
	struct writes_to < type& > {

		enum : bool { value = !__is_const ( type ) };

	};

	struct trial {

		const trial_calls* calls = nullptr;
		void* self = nullptr;
		context* at = nullptr;

		bool step ( int64_t ticks = 1 ) const {

			return calls->step ( self, ticks );

		}

		int64_t tick ( ) const {

			return calls->tick ( self );

		}

		int64_t ticks_in ( double seconds ) const {

			double wanted = seconds / calls->length ( self );
			int64_t whole = static_cast < int64_t > ( wanted );

			return static_cast < double > ( whole ) + 0.001 < wanted ? whole + 1 : whole;

		}

		bool pass ( double seconds ) const {

			return calls->step ( self, ticks_in ( seconds ) );

		}

		template < typename condition >
		bool until ( double seconds, const condition& held ) const {

			int64_t last = tick ( ) + ticks_in ( seconds );

			while ( !held ( ) )
				if ( tick ( ) >= last || !step ( ) )
					return false;

			return true;

		}

		bool hold ( const char* action, double seconds, float x = 1.0f, float y = 0.0f, int32_t player = 0 ) const {

			return calls->hold ( self, action, ticks_in ( seconds ), x, y, player );

		}

		bool press ( const char* action, int32_t player = 0 ) const {

			return calls->hold ( self, action, 1, 1.0f, 0.0f, player );

		}

		template < typename... kinds >
		bool check ( bool held, const report_spot& words, const kinds&... given ) const {

			if ( held )
				return true;

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->fail ( self, &words, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

			return false;

		}

		commands change ( ) const {

			return { at };

		}

		template < typename... types >
		entity create ( ) const {

			return calls->made ( self, change ( ).create < types... > ( ) );

		}

		template < typename... places >
		entity place ( const char* pattern, const places&... where ) const {

			return calls->made ( self, change ( ).place ( pattern, where... ) );

		}

		report say ( ) const {

			return { at };

		}

		template < typename... parts >
		query < parts... > all ( ) const {

			int32_t types [ sizeof... ( parts ) + 1 ] = { };
			access accesses [ sizeof... ( parts ) + 1 ] = { };
			query_info asked;

			( add_term < parts > ( types, accesses, asked.count ), ... );
			asked.types = types;
			asked.accesses = accesses;

			return { at, calls->ask ( self, &asked ) };

		}

		template < typename type >
		events < type > heard ( ) const {

			return { at };

		}

		template < typename type >
		type& resource ( ) const {

			calls->settle ( self );

			return lathe::resource < type > ( *at, true );

		}

		entity named ( const char* name ) const {

			return calls->named ( self, name );

		}

		template < typename type >
		const type* look ( entity which ) const {

			return static_cast < const type* > ( calls->look ( self, which, id_of < type > ( ) ) );

		}

		int32_t faults ( ) const {

			return calls->faults ( self );

		}

		template < typename part >
		void add_term ( int32_t* types, access* accesses, int32_t& count ) const {

			if constexpr ( !is_entity < typename bare_of < part >::kind >::value ) {

				types [ count ] = id_of < typename bare_of < part >::kind > ( );
				accesses [ count++ ] = writes_to < part >::value ? access::WRITE : access::READ;

			}

		}

	};

	struct trial_info {

		const char* name = "";
		const char* title = "";
		const char* scene = "";
		const char* file = "";
		int32_t line = 0;
		double most = 60.0;
		void ( *run ) ( trial& at ) = nullptr;

	};

}