#pragma once

#include "basics.h"
#include "report.h"

namespace lathe {

	enum class pane_look : int32_t {

		PLAIN,
		HEADING,
		QUIET,
		WARNING,
		FAULT

	};

	struct pane_calls {

		void ( *words ) ( void* self, pane_look look, const char* words, const report_value* given, int32_t count ) = nullptr;
		bool ( *button ) ( void* self, const char* title ) = nullptr;
		bool ( *check ) ( void* self, const char* title, bool value ) = nullptr;
		bool ( *number ) ( void* self, const char* title, double* value, double least, double most, bool slides ) = nullptr;
		const char* ( *text ) ( void* self, const char* title, const char* fallback ) = nullptr;
		int32_t ( *choice ) ( void* self, const char* title, const char* const* names, int32_t count, int32_t now ) = nullptr;
		void ( *row ) ( void* self, bool begins ) = nullptr;
		double* ( *keep ) ( void* self, const char* key, double fallback, bool shared ) = nullptr;
		void ( *run ) ( void* self, const char* command, const report_value* given, int32_t count ) = nullptr;
		const char* ( *answer ) ( void* self ) = nullptr;
		int32_t ( *selected_count ) ( void* self ) = nullptr;
		uint64_t ( *selected ) ( void* self, int32_t index ) = nullptr;
		int32_t ( *find ) ( void* self, const char* component ) = nullptr;
		uint64_t ( *found ) ( void* self, int32_t index ) = nullptr;
		const char* ( *name ) ( void* self, uint64_t id ) = nullptr;
		const char* ( *read ) ( void* self, uint64_t id, const char* field ) = nullptr;
		bool ( *playing ) ( void* self ) = nullptr;
		uint64_t ( *owner ) ( void* self ) = nullptr;
		void ( *field ) ( void* self, const char* name ) = nullptr;
		void ( *set ) ( void* self, const char* field, const report_value* value ) = nullptr;

	};

	struct pane {

		const pane_calls* calls = nullptr;
		void* self = nullptr;

		template < typename... kinds >
		void words ( const char* said, const kinds&... given ) {

			write ( pane_look::PLAIN, said, given... );

		}

		template < typename... kinds >
		void heading ( const char* said, const kinds&... given ) {

			write ( pane_look::HEADING, said, given... );

		}

		template < typename... kinds >
		void quiet ( const char* said, const kinds&... given ) {

			write ( pane_look::QUIET, said, given... );

		}

		template < typename... kinds >
		void warning ( const char* said, const kinds&... given ) {

			write ( pane_look::WARNING, said, given... );

		}

		template < typename... kinds >
		void fault ( const char* said, const kinds&... given ) {

			write ( pane_look::FAULT, said, given... );

		}

		template < typename... kinds >
		void write ( pane_look look, const char* said, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->words ( self, look, said, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		bool button ( const char* title ) {

			return calls->button ( self, title );

		}

		bool check ( const char* title, bool& value ) {

			if ( !calls->check ( self, title, value ) )
				return false;

			value = !value;

			return true;

		}

		bool number ( const char* title, double& value, double least = -1.0e9, double most = 1.0e9 ) {

			return calls->number ( self, title, &value, least, most, false );

		}

		bool slider ( const char* title, double& value, double least, double most ) {

			return calls->number ( self, title, &value, least, most, true );

		}

		const char* text ( const char* title, const char* fallback = "" ) {

			return calls->text ( self, title, fallback );

		}

		template < int32_t count >
		int32_t choice ( const char* title, const char* const ( &names ) [ count ], int32_t now ) {

			return calls->choice ( self, title, names, count, now );

		}

		void begin_row ( ) {

			calls->row ( self, true );

		}

		void end_row ( ) {

			calls->row ( self, false );

		}

		double& keep ( const char* key, double fallback = 0.0 ) {

			return *calls->keep ( self, key, fallback, false );

		}

		double& share ( const char* key, double fallback = 0.0 ) {

			return *calls->keep ( self, key, fallback, true );

		}

		template < typename... kinds >
		void run ( const char* command, const kinds&... given ) {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			calls->run ( self, command, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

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

		int32_t find ( const char* component ) {

			return calls->find ( self, component );

		}

		uint64_t found ( int32_t index ) const {

			return calls->found ( self, index );

		}

		const char* name ( uint64_t id ) {

			return calls->name ( self, id );

		}

		const char* read ( uint64_t id, const char* field ) {

			return calls->read ( self, id, field );

		}

		uint64_t owner ( ) const {

			return calls->owner ( self );

		}

		void fields ( ) {

			calls->field ( self, "" );

		}

		void field ( const char* name ) {

			calls->field ( self, name );

		}

		template < typename kind >
		void set ( const char* field, const kind& value ) {

			const report_value given ( value );

			calls->set ( self, field, &given );

		}

		bool playing ( ) const {

			return calls->playing ( self );

		}

	};

}