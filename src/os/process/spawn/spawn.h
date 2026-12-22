#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define SPAWN_FOREVER -1
#define SPAWN_KILLED_CODE 255

namespace os {

	struct spawn_run;

	struct spawn_pipe;

	enum class spawn_environment : int32_t {

		INHERIT,
		ADD,
		REPLACE

	};

	struct spawn_settings {

		stock::text program;
		stock::list < stock::text > arguments;
		stock::text folder;
		spawn_environment environment_mode = spawn_environment::INHERIT;
		stock::list < stock::text > environment;
		stock::text input;
		stock::text desktop;

	};

	struct spawn_hub {

		void* port = nullptr;
		void* job = nullptr;
		int64_t made = 0;
		stock::list < spawn_run* > runs;

		spawn_hub ( ) = default;

		spawn_hub ( const spawn_hub& ) = delete;

		spawn_hub& operator = ( const spawn_hub& ) = delete;

		~spawn_hub ( );

		bool open ( );

		void close ( );

		bool pump ( int64_t nanoseconds );

		int32_t running ( ) const;

	};

	struct process {

		spawn_run* run = nullptr;

		process ( ) = default;

		process ( const process& ) = delete;

		process ( process&& other );

		process& operator = ( const process& ) = delete;

		process& operator = ( process&& other );

		~process ( );

		bool start ( const spawn_settings& settings, spawn_hub* hub = nullptr );

		bool started ( ) const;

		bool finished ( ) const;

		bool wait ( int64_t nanoseconds = SPAWN_FOREVER );

		void kill ( );

		void close ( );

		bool killed ( ) const;

		int32_t exit_code ( ) const;

		uint32_t id ( ) const;

		const stock::list < char >& output ( ) const;

		const stock::list < char >& error ( ) const;

		stock::text output_text ( ) const;

		stock::text error_text ( ) const;

	};

	bool spawn_find_program ( const stock::text& program, stock::text& out );

	bool spawn_is_batch ( const stock::text& program );
	bool spawn_batch_fine ( const stock::list < stock::text >& arguments );
	bool spawn_batch_line ( stock::text& program, stock::list < char >& line );

	void spawn_quote ( const stock::text& argument, stock::list < char >& into );

	bool spawn_command_line ( const stock::text& program, const stock::list < stock::text >& arguments, stock::list < char >& into );

	bool spawn_environment_block ( const spawn_settings& settings, stock::list < wchar_t >& into );

	void spawn_backslashes ( stock::list < wchar_t >& path );

	bool spawn_name_less ( const wchar_t* a, const wchar_t* b );

	bool spawn_name_same ( const wchar_t* entry, const wchar_t* name );

	bool spawn_pipe_make ( spawn_run* run, int32_t which, void*& child_end );

	bool spawn_read ( spawn_pipe& pipe );

	void spawn_pipe_close ( spawn_pipe& pipe );

	void spawn_settle ( spawn_run* run );

	void spawn_drain ( spawn_run* run );

	void spawn_forget ( spawn_run* run );

	bool spawn_gone ( uint32_t id, int64_t nanoseconds );

}