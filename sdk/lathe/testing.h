#pragma once

#include "basics.h"
#include "report.h"
#include "registry.h"
#include "engine.h"
#include "world.h"
#include "logging.h"
#include "ui.h"

namespace lathe {

	enum class widget_verb : uint8_t {

		CLICK,
		SLIDE,
		WRITE,
		DRAG,
		STEER,
		CONFIRM,
		BACK

	};

	struct widget_act {

		widget_verb verb = widget_verb::CLICK;
		report_spot name;
		const char* words = "";
		ui_kind kind = ui_kind::END;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct widget {

		int32_t count = 0;
		ui_kind kind = ui_kind::END;
		const char* path = "";
		const char* words = "";
		const char* value = "";
		float amount = 0.0f;
		bool on = false;
		bool enabled = false;
		bool focused = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

		operator bool ( ) const {

			return count > 0;

		}

		bool says ( const char* wanted ) const {

			return same ( words, wanted );

		}

		bool holds ( const char* wanted ) const {

			return same ( value, wanted );

		}

		bool same ( const char* a, const char* b ) const {

			while ( *a && *a == *b ) {

				a++;
				b++;

			}

			return *a == *b;

		}

	};

	struct trial;

	struct trial_line {

		double delay = 0.0;
		double jitter = 0.0;
		double loss = 0.0;
		uint64_t seed = 1;

	};

	struct picture_area {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct picture_rules {

		float far = 0.04f;
		float share = 0.001f;
		picture_area leave [ 8 ];

	};

	struct trial_calls {

		bool ( *step ) ( void* self, int64_t ticks ) = nullptr;
		int64_t ( *tick ) ( void* self ) = nullptr;
		double ( *length ) ( void* self ) = nullptr;
		bool ( *hold ) ( void* self, const report_spot* action, int64_t ticks, float x, float y, int32_t player ) = nullptr;
		void ( *fail ) ( void* self, const report_spot* where, const report_value* given, int32_t count ) = nullptr;
		int32_t ( *ask ) ( void* self, const query_info* asked ) = nullptr;
		void ( *settle ) ( void* self ) = nullptr;
		entity ( *made ) ( void* self, entity which ) = nullptr;
		entity ( *named ) ( void* self, const char* name ) = nullptr;
		const void* ( *look ) ( void* self, entity which, int32_t type ) = nullptr;
		int32_t ( *faults ) ( void* self ) = nullptr;
		void ( *screen ) ( void* self, float width, float height ) = nullptr;
		void ( *find ) ( void* self, const char* name, ui_kind kind, widget* out ) = nullptr;
		bool ( *act ) ( void* self, const widget_act* wanted ) = nullptr;
		bool ( *picture ) ( void* self, const report_spot* title, const picture_rules* rules ) = nullptr;
		bool ( *serve ) ( void* self, const report_spot* where, int32_t players, const trial_line* line ) = nullptr;
		void ( *player ) ( void* self, int32_t player, trial* out ) = nullptr;
		void ( *leave ) ( void* self ) = nullptr;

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

		bool hold ( const report_spot& action, double seconds, float x = 1.0f, float y = 0.0f, int32_t player = 0 ) const {

			return calls->hold ( self, &action, ticks_in ( seconds ), x, y, player );

		}

		bool press ( const report_spot& action, int32_t player = 0 ) const {

			return calls->hold ( self, &action, 1, 1.0f, 0.0f, player );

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

		void screen ( float width, float height ) const {

			calls->screen ( self, width, height );

		}

		widget find ( const char* name, ui_kind kind = ui_kind::END ) const {

			widget found;

			calls->find ( self, name, kind, &found );

			return found;

		}

		bool click ( const report_spot& name, ui_kind kind = ui_kind::END ) const {

			return act ( { .verb = widget_verb::CLICK, .name = name, .kind = kind } );

		}

		bool slide ( const report_spot& name, float share ) const {

			return act ( { .verb = widget_verb::SLIDE, .name = name, .x = share } );

		}

		bool write ( const report_spot& name, const char* words ) const {

			return act ( { .verb = widget_verb::WRITE, .name = name, .words = words } );

		}

		bool drag ( const report_spot& name, const char* onto ) const {

			return act ( { .verb = widget_verb::DRAG, .name = name, .words = onto } );

		}

		bool drag ( const report_spot& name, float across, float down ) const {

			return act ( { .verb = widget_verb::DRAG, .name = name, .x = across, .y = down } );

		}

		bool steer ( float across, float down, const report_spot& from = "" ) const {

			return act ( { .verb = widget_verb::STEER, .name = from, .x = across, .y = down } );

		}

		bool confirm ( const report_spot& from = "" ) const {

			return act ( { .verb = widget_verb::CONFIRM, .name = from } );

		}

		bool back ( const report_spot& from = "" ) const {

			return act ( { .verb = widget_verb::BACK, .name = from } );

		}

		bool act ( const widget_act& wanted ) const {

			return calls->act ( self, &wanted );

		}

		bool picture ( const report_spot& title, const picture_rules& rules = { } ) const {

			return calls->picture ( self, &title, &rules );

		}

		bool serve ( int32_t players, const trial_line& line = { }, const report_spot& from = "" ) const {

			return calls->serve ( self, &from, players, &line );

		}

		trial player ( int32_t which ) const {

			trial made = *this;

			calls->player ( self, which, &made );

			return made;

		}

		void leave ( ) const {

			calls->leave ( self );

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