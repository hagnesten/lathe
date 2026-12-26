#include "os/process/spawn/spawn.h"
#include "os/windows/spawn/spawn.h"
#include "os/linux/spawn/spawn.h"
#include "os/linux/threads/threads.h"
#include "os/process/control/control.h"
#include "os/process/environment/environment.h"
#include "os/threading/threads/threads.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

os::spawn_hub::~spawn_hub ( ) {

	close ( );

}

int32_t os::spawn_hub::running ( ) const {

	int32_t count = 0;

	for ( const spawn_run* run : runs )
		count += run->finished ? 0 : 1;

	return count;

}

os::process::process ( process&& other ) : run ( other.run ) {

	other.run = nullptr;

}

os::process& os::process::operator = ( process&& other ) {

	if ( this != &other ) {

		close ( );
		run = other.run;
		other.run = nullptr;

	}

	return *this;

}

os::process::~process ( ) {

	close ( );

}

bool os::process::started ( ) const {

	return run != nullptr;

}

bool os::process::finished ( ) const {

	return run && run->finished;

}

bool os::process::wait ( int64_t nanoseconds ) {

	if ( !run )
		return false;

	int64_t until = nanoseconds < 0 ? -1 : clock_now ( ) + nanoseconds;

	for ( ;; ) {

		if ( run->finished )
			return true;

		if ( !run->hub )
			return false;

		int64_t left = until < 0 ? SPAWN_FOREVER : until - clock_now ( );

		run->hub->pump ( left < 0 && until >= 0 ? 0 : left );

		if ( run->finished )
			return true;

		if ( until >= 0 && clock_now ( ) >= until )
			return false;

	}

}

bool os::process::killed ( ) const {

	return run && run->killed;

}

int32_t os::process::exit_code ( ) const {

	return run ? run->code : -1;

}

uint32_t os::process::id ( ) const {

	return run ? run->id : 0;

}

const stock::list < char >& os::process::output ( ) const {

	LATHE_CHECK ( run );

	return run->output;

}

const stock::list < char >& os::process::error ( ) const {

	LATHE_CHECK ( run );

	return run->error;

}

stock::text os::process::output_text ( ) const {

	return run ? stock::text ( run->output.data ( ), run->output.count ( ) ) : stock::text ( );

}

stock::text os::process::error_text ( ) const {

	return run ? stock::text ( run->error.data ( ), run->error.count ( ) ) : stock::text ( );

}

void os::spawn_quote ( const stock::text& argument, stock::list < char >& into ) {

	bool plain = !argument.empty ( );

	for ( int32_t i = 0; i < argument.size ( ) && plain; i++ )
		plain = argument [ i ] != ' ' && argument [ i ] != '\t' && argument [ i ] != '\n' && argument [ i ] != '\v' && argument [ i ] != '"';

	if ( plain ) {

		into.add ( argument.get ( ), argument.size ( ) );

		return;

	}

	into.push ( '"' );

	for ( int32_t i = 0; i <= argument.size ( ); i++ ) {

		int32_t slashes = 0;

		while ( i < argument.size ( ) && argument [ i ] == '\\' ) {

			slashes++;
			i++;

		}

		if ( i == argument.size ( ) ) {

			for ( int32_t j = 0; j < slashes * 2; j++ )
				into.push ( '\\' );

			break;

		}

		if ( argument [ i ] == '"' ) {

			for ( int32_t j = 0; j < slashes * 2 + 1; j++ )
				into.push ( '\\' );

		} else {

			for ( int32_t j = 0; j < slashes; j++ )
				into.push ( '\\' );

		}

		into.push ( argument [ i ] );

	}

	into.push ( '"' );

}

bool os::spawn_command_line ( const stock::text& program, const stock::list < stock::text >& arguments, stock::list < char >& into ) {

	into.clear ( );

	if ( program.empty ( ) || program.find ( "\"" ) >= 0 )
		return false;

	into.push ( '"' );
	into.add ( program.get ( ), program.size ( ) );
	into.push ( '"' );

	for ( const stock::text& argument : arguments ) {

		into.push ( ' ' );
		spawn_quote ( argument, into );

	}

	return true;

}

void os::spawn_backslashes ( stock::list < wchar_t >& path ) {

	for ( wchar_t& letter : path )
		if ( letter == L'/' )
			letter = L'\\';

}

bool os::spawn_name_same ( const wchar_t* entry, const wchar_t* name ) {

	int32_t at = 0;

	for ( ;; ) {

		wchar_t a = entry [ at ];
		wchar_t b = name [ at ];
		bool a_end = a == 0 || ( a == L'=' && at > 0 );
		bool b_end = b == 0 || ( b == L'=' && at > 0 );

		if ( a_end || b_end )
			return a_end && b_end;

		if ( a >= L'a' && a <= L'z' )
			a = static_cast < wchar_t > ( a - 32 );

		if ( b >= L'a' && b <= L'z' )
			b = static_cast < wchar_t > ( b - 32 );

		if ( a != b )
			return false;

		at++;

	}

}

bool os::spawn_name_less ( const wchar_t* a, const wchar_t* b ) {

	int32_t at = 0;

	for ( ;; ) {

		uint32_t x = static_cast < uint16_t > ( a [ at ] );
		uint32_t y = static_cast < uint16_t > ( b [ at ] );

		if ( x == L'=' && at > 0 )
			x = 0;

		if ( y == L'=' && at > 0 )
			y = 0;

		if ( x >= L'a' && x <= L'z' )
			x -= 32;

		if ( y >= L'a' && y <= L'z' )
			y -= 32;

		if ( x != y || x == 0 )
			return x < y;

		at++;

	}

}

void os::spawn_forget ( spawn_run* run ) {

	if ( !run->hub )
		return;

	int32_t at = run->hub->runs.find ( run );

	if ( at >= 0 )
		run->hub->runs.remove ( at );

	run->hub = nullptr;

}

#if defined ( _WIN32 )

bool os::spawn_hub::open ( ) {

	if ( port )
		return true;

	port = CreateIoCompletionPort ( reinterpret_cast < void* > ( -1ll ), nullptr, 0, 1 );

	if ( !port )
		return false;

	job = CreateJobObjectW ( nullptr, nullptr );

	win32_spawn_limits limits = { };
	win32_spawn_port_link link = { reinterpret_cast < void* > ( static_cast < uintptr_t > ( SPAWN_KEY_JOB ) ), port };

	limits.basic.flags = WIN32_JOB_KILL_ON_CLOSE;

	if ( !job || !SetInformationJobObject ( job, WIN32_JOB_EXTENDED_LIMITS, &limits, sizeof ( limits ) ) ) {

		close ( );

		return false;

	}

	SetInformationJobObject ( job, WIN32_JOB_COMPLETION_PORT, &link, sizeof ( link ) );

	return true;

}

void os::spawn_hub::close ( ) {

	while ( runs.count ( ) > 0 ) {

		spawn_run* run = runs.back ( );

		if ( !run->finished && run->process ) {

			TerminateProcess ( run->process, SPAWN_KILLED_CODE );
			run->killed = true;

		}

		spawn_drain ( run );
		spawn_forget ( run );

	}

	if ( job )
		CloseHandle ( job );

	if ( port )
		CloseHandle ( port );

	job = nullptr;
	port = nullptr;

}

bool os::spawn_hub::pump ( int64_t nanoseconds ) {

	bool waiting = false;
	bool exit_due = false;

	for ( spawn_run* run : runs ) {

		if ( run->finished )
			continue;

		waiting = true;
		exit_due = exit_due || ( !run->pipes [ 0 ].pending && !run->pipes [ 1 ].pending && !run->pipes [ 2 ].pending && !run->pipes [ 1 ].handle && !run->pipes [ 2 ].handle );

	}

	if ( !port || !waiting )
		return false;

	int64_t span = nanoseconds;

	if ( exit_due && ( span < 0 || span > 10000000 ) )
		span = 10000000;

	win32_overlapped_entry entries [ SPAWN_BATCH ];
	uint32_t got = 0;

	if ( !GetQueuedCompletionStatusEx ( port, entries, SPAWN_BATCH, &got, thread_wait_span ( span ), 0 ) )
		got = 0;

	for ( uint32_t i = 0; i < got; i++ ) {

		if ( entries [ i ].key != SPAWN_KEY_PIPE || !entries [ i ].overlapped )
			continue;

		spawn_pipe& pipe = *reinterpret_cast < spawn_pipe* > ( entries [ i ].overlapped );
		spawn_run* run = pipe.owner;

		pipe.pending = false;

		if ( pipe.which == 1 && entries [ i ].transferred > 0 )
			run->output.add ( pipe.buffer, static_cast < int32_t > ( entries [ i ].transferred ) );

		if ( pipe.which == 2 && entries [ i ].transferred > 0 )
			run->error.add ( pipe.buffer, static_cast < int32_t > ( entries [ i ].transferred ) );

		if ( pipe.which == 0 || entries [ i ].internal != 0 || !spawn_read ( pipe ) )
			spawn_pipe_close ( pipe );

	}

	bool changed = false;

	for ( spawn_run* run : runs ) {

		if ( run->finished )
			continue;

		spawn_settle ( run );
		changed = changed || run->finished;

	}

	return changed;

}

bool os::spawn_find_program ( const stock::text& program, stock::text& out ) {

	const char* endings [ 5 ] = { "", ".exe", ".com", ".cmd", ".bat" };
	stock::text name = stock::path_normalize ( program );
	stock::text path;

	out = program;

	if ( name.find ( "/" ) >= 0 || name.find ( ":" ) >= 0 )
		return true;

	environment_get ( "PATH", path );

	for ( int32_t from = 0; from < path.size ( ); ) {

		int32_t end = path.find ( ";", from );

		if ( end < 0 )
			end = path.size ( );

		stock::text folder = stock::path_normalize ( path.part ( from, end - from ) );

		from = end + 1;

		if ( folder.find ( ":/" ) != 1 && !folder.starts ( "//" ) )
			continue;

		for ( int32_t i = name.find ( "." ) > 0 ? 0 : 1; i < 5; i++ ) {

			stock::text full = stock::path_join ( folder, stock::writer ( ).add ( name ).add ( endings [ i ] ).take ( ) );

			if ( !file_exists ( full ) || file_is_folder ( full ) )
				continue;

			out = full;

			return true;

		}

	}

	return false;

}

bool os::spawn_is_batch ( const stock::text& program ) {

	stock::text ending = stock::path_extension ( program );

	return stock::equal_folded ( ending.get ( ), "cmd" ) || stock::equal_folded ( ending.get ( ), "bat" );

}

bool os::spawn_batch_line ( stock::text& program, stock::list < char >& line ) {

	stock::text shell;
	stock::text whole = stock::writer ( ).add ( "cmd.exe /d /s /c \"" ).add ( line.data ( ), line.count ( ) ).letter ( '"' ).take ( );

	if ( !environment_get ( "COMSPEC", shell ) )
		return false;

	program = shell;
	line.clear ( );
	line.add ( whole.get ( ), whole.size ( ) );

	return true;

}

bool os::spawn_batch_fine ( const stock::list < stock::text >& arguments ) {

	const char* meant = "\"%&|<>^!\r\n";

	for ( const stock::text& one : arguments )
		for ( int32_t i = 0; i < one.size ( ); i++ )
			for ( const char* at = meant; *at; at++ )
				if ( one [ i ] == *at )
					return false;

	return true;

}

bool os::process::start ( const spawn_settings& settings, spawn_hub* hub ) {

	stock::text program;

	close ( );

	if ( settings.program.empty ( ) || !spawn_find_program ( settings.program, program ) )
		return false;

	bool batch = spawn_is_batch ( program );

	if ( batch && !spawn_batch_fine ( settings.arguments ) )
		return false;

	run = stock::construct < spawn_run > ( stock::allocate ( sizeof ( spawn_run ), stock::memory_tag::CODE ) );

	if ( !hub ) {

		run->own_hub = stock::construct < spawn_hub > ( stock::allocate ( sizeof ( spawn_hub ), stock::memory_tag::CODE ) );
		hub = run->own_hub;

	}

	run->hub = hub;
	run->input = settings.input;

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ ) {

		run->pipes [ i ].owner = run;
		run->pipes [ i ].which = i;

	}

	void* ends [ SPAWN_PIPES ] = { };
	bool fine = hub->open ( );

	for ( int32_t i = 0; i < SPAWN_PIPES && fine; i++ )
		fine = spawn_pipe_make ( run, i, ends [ i ] );

	stock::list < char > line;
	stock::list < wchar_t > wide_line;
	stock::list < wchar_t > wide_program;
	stock::list < wchar_t > wide_folder;
	stock::list < wchar_t > wide_desktop;
	stock::list < wchar_t > block;

	fine = fine && spawn_command_line ( program, settings.arguments, line ) && ( !batch || spawn_batch_line ( program, line ) );
	fine = fine && spawn_environment_block ( settings, block );

	if ( fine ) {

		stock::widen ( line.data ( ), line.count ( ), wide_line );
		stock::widen ( program.get ( ), program.size ( ), wide_program );
		stock::widen ( settings.folder.get ( ), settings.folder.size ( ), wide_folder );
		stock::widen ( settings.desktop.get ( ), settings.desktop.size ( ), wide_desktop );
		spawn_backslashes ( wide_program );
		spawn_backslashes ( wide_folder );
		fine = wide_line.count ( ) < 32767;

	}

	win32_spawn_information made = { };

	if ( fine ) {

		size_t size = 0;

		InitializeProcThreadAttributeList ( nullptr, 1, 0, &size );

		void* attributes = stock::allocate ( static_cast < int64_t > ( size ), stock::memory_tag::CODE );

		fine = InitializeProcThreadAttributeList ( attributes, 1, 0, &size ) != 0;

		if ( fine ) {

			win32_spawn_startup startup = { };

			fine = UpdateProcThreadAttribute ( attributes, 0, WIN32_ATTRIBUTE_HANDLE_LIST, ends, sizeof ( ends ), nullptr, nullptr ) != 0;
			startup.size = sizeof ( startup );
			startup.flags = WIN32_START_STD_HANDLES | WIN32_START_SHOW_WINDOW;
			startup.show = WIN32_SHOW_HIDE;
			startup.input = ends [ 0 ];
			startup.output = ends [ 1 ];
			startup.error = ends [ 2 ];
			startup.attributes = attributes;
			startup.desktop = settings.desktop.empty ( ) ? nullptr : wide_desktop.data ( );

			uint32_t flags = WIN32_CREATE_SUSPENDED | WIN32_CREATE_NO_WINDOW | WIN32_CREATE_UNICODE_ENVIRONMENT | WIN32_EXTENDED_STARTUP_INFO;

			fine = fine && CreateProcessW ( wide_program.data ( ), wide_line.data ( ), nullptr, nullptr, 1, flags, block.empty ( ) ? nullptr : block.data ( ), settings.folder.empty ( ) ? nullptr : wide_folder.data ( ), &startup, &made ) != 0;
			DeleteProcThreadAttributeList ( attributes );

		}

		stock::release ( attributes );

	}

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
		if ( ends [ i ] )
			CloseHandle ( ends [ i ] );

	if ( fine && !AssignProcessToJobObject ( hub->job, made.process ) ) {

		TerminateProcess ( made.process, SPAWN_KILLED_CODE );
		WaitForSingleObject ( made.process, WIN32_INFINITE );
		CloseHandle ( made.process );
		CloseHandle ( made.thread );
		fine = false;

	}

	if ( !fine ) {

		for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
			spawn_pipe_close ( run->pipes [ i ] );

		spawn_forget ( run );

		if ( run->own_hub ) {

			stock::destruct ( run->own_hub );
			stock::release ( run->own_hub );

		}

		stock::destruct ( run );
		stock::release ( run );
		run = nullptr;

		return false;

	}

	ResumeThread ( made.thread );
	CloseHandle ( made.thread );
	run->process = made.process;
	run->id = made.process_id;
	hub->runs.push ( run );

	spawn_pipe& feed = run->pipes [ 0 ];

	if ( run->input.empty ( ) ) {

		spawn_pipe_close ( feed );

	} else {

		feed.pending = true;

		if ( !WriteFile ( feed.handle, run->input.get ( ), static_cast < uint32_t > ( run->input.size ( ) ), nullptr, &feed.overlapped ) && GetLastError ( ) != WIN32_ERROR_IO_PENDING ) {

			feed.pending = false;
			spawn_pipe_close ( feed );

		}

	}

	for ( int32_t i = 1; i < SPAWN_PIPES; i++ )
		if ( !spawn_read ( run->pipes [ i ] ) )
			spawn_pipe_close ( run->pipes [ i ] );

	return true;

}

void os::process::kill ( ) {

	if ( !run || run->finished || !run->process )
		return;

	TerminateProcess ( run->process, SPAWN_KILLED_CODE );
	run->killed = true;

}

void os::process::close ( ) {

	if ( !run )
		return;

	kill ( );
	spawn_drain ( run );
	spawn_forget ( run );

	if ( run->process )
		CloseHandle ( run->process );

	if ( run->own_hub ) {

		stock::destruct ( run->own_hub );
		stock::release ( run->own_hub );

	}

	stock::destruct ( run );
	stock::release ( run );
	run = nullptr;

}

bool os::spawn_environment_block ( const spawn_settings& settings, stock::list < wchar_t >& into ) {

	into.clear ( );

	if ( settings.environment_mode == spawn_environment::INHERIT )
		return true;

	stock::list < stock::list < wchar_t > > entries;

	if ( settings.environment_mode == spawn_environment::ADD ) {

		wchar_t* block = GetEnvironmentStringsW ( );

		for ( const wchar_t* at = block; at && *at; ) {

			int32_t size = stock::wide_length ( at );
			stock::list < wchar_t >& entry = entries.emplace ( );

			entry.add ( at, size + 1 );
			at += size + 1;

		}

		if ( block )
			FreeEnvironmentStringsW ( block );

	}

	for ( const stock::text& given : settings.environment ) {

		stock::list < wchar_t > wide;

		stock::widen ( given.get ( ), given.size ( ), wide );
		wide.push ( 0 );

		if ( wide.count ( ) < 2 )
			continue;

		bool removal = given.find ( "=", 1 ) < 0;

		for ( int32_t i = entries.count ( ) - 1; i >= 0; i-- )
			if ( spawn_name_same ( entries [ i ].data ( ), wide.data ( ) ) )
				entries.remove ( i );

		if ( !removal )
			entries.push ( stock::move ( wide ) );

	}

	for ( int32_t i = 1; i < entries.count ( ); i++ )
		for ( int32_t j = i; j > 0 && spawn_name_less ( entries [ j ].data ( ), entries [ j - 1 ].data ( ) ); j-- )
			stock::swap ( entries [ j ], entries [ j - 1 ] );

	for ( const stock::list < wchar_t >& entry : entries )
		into.add ( entry.data ( ), entry.count ( ) );

	if ( entries.empty ( ) )
		into.push ( 0 );

	into.push ( 0 );

	return true;

}

bool os::spawn_pipe_make ( spawn_run* run, int32_t which, void*& child_end ) {

	stock::writer name;
	stock::list < wchar_t > wide;
	spawn_pipe& pipe = run->pipes [ which ];
	spawn_hub* hub = run->hub;

	name.add ( "\\\\.\\pipe\\lathe-spawn-" ).natural ( process_id ( ) ).letter ( '-' ).hex ( reinterpret_cast < uintptr_t > ( hub ), 16 ).letter ( '-' ).number ( hub->made++ );
	stock::widen ( name.get ( ), name.size ( ), wide );

	uint32_t direction = which == 0 ? WIN32_PIPE_ACCESS_OUTBOUND : WIN32_PIPE_ACCESS_INBOUND;
	void* server = CreateNamedPipeW ( wide.data ( ), direction | WIN32_FLAG_OVERLAPPED | WIN32_FLAG_FIRST_PIPE_INSTANCE, WIN32_PIPE_BYTES | WIN32_PIPE_REJECT_REMOTE, 1, SPAWN_BUFFER_SIZE, SPAWN_BUFFER_SIZE, 0, nullptr );

	if ( server == reinterpret_cast < void* > ( -1ll ) || !server )
		return false;

	win32_spawn_security security = { sizeof ( win32_spawn_security ), nullptr, 1 };
	void* client = CreateFileW ( wide.data ( ), which == 0 ? WIN32_GENERIC_READ : WIN32_GENERIC_WRITE, 0, &security, WIN32_OPEN_EXISTING, 0, nullptr );

	if ( client == reinterpret_cast < void* > ( -1ll ) || !client ) {

		CloseHandle ( server );

		return false;

	}

	if ( CreateIoCompletionPort ( server, hub->port, SPAWN_KEY_PIPE, 0 ) != hub->port ) {

		CloseHandle ( server );
		CloseHandle ( client );

		return false;

	}

	pipe.handle = server;
	child_end = client;

	return true;

}

bool os::spawn_read ( spawn_pipe& pipe ) {

	if ( !pipe.handle )
		return false;

	stock::bytes_zero ( &pipe.overlapped, sizeof ( pipe.overlapped ) );
	pipe.pending = true;

	if ( ReadFile ( pipe.handle, pipe.buffer, SPAWN_BUFFER_SIZE, nullptr, &pipe.overlapped ) || GetLastError ( ) == WIN32_ERROR_IO_PENDING )
		return true;

	pipe.pending = false;

	return false;

}

void os::spawn_pipe_close ( spawn_pipe& pipe ) {

	if ( !pipe.handle )
		return;

	if ( pipe.pending )
		CancelIoEx ( pipe.handle, nullptr );

	CloseHandle ( pipe.handle );
	pipe.handle = nullptr;

}

void os::spawn_settle ( spawn_run* run ) {

	if ( run->finished || !run->process )
		return;

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
		if ( run->pipes [ i ].handle || run->pipes [ i ].pending )
			return;

	if ( WaitForSingleObject ( run->process, 0 ) != WIN32_WAIT_TAKEN )
		return;

	uint32_t code = 0;

	GetExitCodeProcess ( run->process, &code );
	run->code = static_cast < int32_t > ( code );
	run->finished = true;

}

void os::spawn_drain ( spawn_run* run ) {

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
		spawn_pipe_close ( run->pipes [ i ] );

	for ( ;; ) {

		bool pending = false;

		for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
			pending = pending || run->pipes [ i ].pending;

		if ( !pending || !run->hub )
			break;

		run->hub->pump ( 100000000 );

	}

	if ( !run->finished && run->process ) {

		WaitForSingleObject ( run->process, WIN32_INFINITE );
		spawn_settle ( run );

	}

}

bool os::spawn_gone ( uint32_t id, int64_t nanoseconds ) {

	void* handle = OpenProcess ( WIN32_SYNCHRONIZE, 0, id );

	if ( !handle )
		return true;

	bool gone = WaitForSingleObject ( handle, thread_wait_span ( nanoseconds ) ) == WIN32_WAIT_TAKEN;

	CloseHandle ( handle );

	return gone;

}

#elif defined ( __linux__ )

__attribute__ ( ( naked ) ) int64_t linux_spawn_clone ( uint64_t flags, void* stack_top, void* given ) {

#if defined ( __aarch64__ )

	__asm__ (
		"and x1, x1, #-16\n"
		"sub x1, x1, #16\n"
		"str x2, [x1]\n"
		"mov x2, xzr\n"
		"mov x3, xzr\n"
		"mov x4, xzr\n"
		"mov x8, #220\n"
		"svc #0\n"
		"cbnz x0, 1f\n"
		"mov x29, xzr\n"
		"ldr x0, [sp]\n"
		"bl linux_spawn_child\n"
		"brk #1\n"
		"1:\n"
		"ret\n"
	);

#else

	__asm__ (
		"and $-16, %rsi\n"
		"sub $16, %rsi\n"
		"mov %rdx, (%rsi)\n"
		"xor %edx, %edx\n"
		"xor %r10d, %r10d\n"
		"xor %r8d, %r8d\n"
		"mov $56, %eax\n"
		"syscall\n"
		"test %rax, %rax\n"
		"jnz 1f\n"
		"xor %ebp, %ebp\n"
		"mov (%rsp), %rdi\n"
		"call linux_spawn_child\n"
		"ud2\n"
		"1:\n"
		"ret\n"
	);

#endif

}

void linux_spawn_child ( void* given ) {

	os::spawn_child* child = static_cast < os::spawn_child* > ( given );
	os::linux_signal_action standard;

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ ) {

		int64_t result = child->ends [ i ] == i ? os::linux_call ( LINUX_CALL_FCNTL, i, LINUX_F_SETFD, 0 ) : os::linux_call ( LINUX_CALL_DUP3, child->ends [ i ], i, 0 );

		if ( os::linux_failed ( result ) ) {

			child->failure = static_cast < int32_t > ( -result );

			for ( ;; )
				os::linux_call ( LINUX_CALL_EXIT, 127 );

		}

	}

	if ( child->folder ) {

		int64_t moved = os::linux_call ( LINUX_CALL_CHDIR, child->folder );

		if ( os::linux_failed ( moved ) ) {

			child->failure = static_cast < int32_t > ( -moved );

			for ( ;; )
				os::linux_call ( LINUX_CALL_EXIT, 127 );

		}

	}

	os::linux_call ( LINUX_CALL_PRCTL, LINUX_PR_SET_PDEATHSIG, LINUX_SIGKILL, 0, 0, 0 );

	if ( os::linux_call ( LINUX_CALL_GETPPID ) != child->parent )
		for ( ;; )
			os::linux_call ( LINUX_CALL_EXIT, 127 );

	os::linux_call ( LINUX_CALL_SIGNAL_ACTION, LINUX_SIGPIPE, &standard, nullptr, 8 );

	int64_t result = os::linux_call ( LINUX_CALL_EXECVE, child->program, child->arguments, child->environment );

	child->failure = static_cast < int32_t > ( result < 0 ? -result : LINUX_ENOEXEC );

	for ( ;; )
		os::linux_call ( LINUX_CALL_EXIT, 127 );

}

bool os::spawn_hub::open ( ) {

	if ( !port )
		port = this;

	return true;

}

void os::spawn_hub::close ( ) {

	while ( runs.count ( ) > 0 ) {

		spawn_run* run = runs.back ( );

		if ( !run->finished && run->process > 0 ) {

			linux_call ( LINUX_CALL_KILL, run->process, LINUX_SIGKILL );
			run->killed = true;

		}

		spawn_drain ( run );
		spawn_forget ( run );

	}

	port = nullptr;

}

bool os::spawn_hub::pump ( int64_t nanoseconds ) {

	stock::list < linux_poll > waits;
	stock::list < spawn_pipe* > pipes;
	bool waiting = false;
	bool exit_unseen = false;

	for ( spawn_run* run : runs ) {

		if ( run->finished )
			continue;

		bool open = false;

		waiting = true;

		for ( int32_t i = 0; i < SPAWN_PIPES; i++ ) {

			if ( run->pipes [ i ].file < 0 )
				continue;

			linux_poll made;

			made.file = run->pipes [ i ].file;
			made.wanted = i == 0 ? LINUX_POLL_OUT : LINUX_POLL_IN;
			waits.push ( made );
			pipes.push ( &run->pipes [ i ] );
			open = true;

		}

		if ( open )
			continue;

		if ( run->exit_watch < 0 ) {

			exit_unseen = true;

			continue;

		}

		linux_poll made;

		made.file = run->exit_watch;
		made.wanted = LINUX_POLL_IN;
		waits.push ( made );
		pipes.push ( nullptr );

	}

	if ( !port || !waiting )
		return false;

	int64_t span = nanoseconds;

	if ( exit_unseen && ( span < 0 || span > 10000000 ) )
		span = 10000000;

	linux_time limit = linux_span ( span < 0 ? 0 : span );
	int64_t ready = linux_call ( LINUX_CALL_PPOLL, waits.data ( ), waits.count ( ), span < 0 ? nullptr : &limit, nullptr, 8 );
	char buffer [ SPAWN_BUFFER_SIZE / 4 ];

	for ( int32_t i = 0; i < waits.count ( ) && ready > 0; i++ ) {

		spawn_pipe* pipe = pipes [ i ];

		if ( !pipe || waits [ i ].happened == 0 )
			continue;

		spawn_run* run = pipe->owner;

		if ( pipe->which == 0 ) {

			int64_t left = run->input.size ( ) - pipe->sent;
			int64_t wrote = left > 0 ? linux_call ( LINUX_CALL_WRITE, pipe->file, run->input.get ( ) + pipe->sent, left ) : 0;

			if ( wrote > 0 )
				pipe->sent += wrote;

			if ( pipe->sent >= run->input.size ( ) || ( linux_failed ( wrote ) && wrote != -LINUX_EAGAIN && wrote != -LINUX_EINTR ) )
				spawn_pipe_close ( *pipe );

			continue;

		}

		for ( ;; ) {

			int64_t got = linux_call ( LINUX_CALL_READ, pipe->file, buffer, static_cast < int64_t > ( sizeof ( buffer ) ) );

			if ( got == -LINUX_EINTR )
				continue;

			if ( got > 0 ) {

				( pipe->which == 1 ? run->output : run->error ).add ( buffer, static_cast < int32_t > ( got ) );

				continue;

			}

			if ( got == 0 || got != -LINUX_EAGAIN )
				spawn_pipe_close ( *pipe );

			break;

		}

	}

	bool changed = false;

	for ( spawn_run* run : runs ) {

		if ( run->finished )
			continue;

		spawn_settle ( run );
		changed = changed || run->finished;

	}

	return changed;

}

bool os::process::start ( const spawn_settings& settings, spawn_hub* hub ) {

	close ( );

	stock::text program;

	if ( settings.program.empty ( ) || !spawn_find_program ( settings.program, program ) )
		return false;

	if ( !settings.folder.empty ( ) && !file_is_folder ( settings.folder ) )
		return false;

	run = stock::construct < spawn_run > ( stock::allocate ( sizeof ( spawn_run ), stock::memory_tag::CODE ) );

	if ( !hub ) {

		run->own_hub = stock::construct < spawn_hub > ( stock::allocate ( sizeof ( spawn_hub ), stock::memory_tag::CODE ) );
		hub = run->own_hub;

	}

	run->hub = hub;
	run->input = settings.input;

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ ) {

		run->pipes [ i ].owner = run;
		run->pipes [ i ].which = i;

	}

	spawn_child child;
	bool fine = hub->open ( );

	for ( int32_t i = 0; i < SPAWN_PIPES && fine; i++ ) {

		int32_t pair [ 2 ] = { -1, -1 };

		if ( linux_failed ( linux_call ( LINUX_CALL_PIPE2, pair, LINUX_O_CLOEXEC ) ) ) {

			fine = false;

			break;

		}

		int32_t mine = i == 0 ? pair [ 1 ] : pair [ 0 ];
		int32_t theirs = i == 0 ? pair [ 0 ] : pair [ 1 ];

		if ( theirs < SPAWN_PIPES ) {

			int64_t moved = linux_call ( LINUX_CALL_FCNTL, theirs, LINUX_F_DUPFD_CLOEXEC, SPAWN_PIPES );

			linux_call ( LINUX_CALL_CLOSE, theirs );
			theirs = linux_failed ( moved ) ? -1 : static_cast < int32_t > ( moved );
			fine = theirs >= 0;

		}

		linux_call ( LINUX_CALL_FCNTL, mine, LINUX_F_SETFL, LINUX_O_NONBLOCK );
		run->pipes [ i ].file = mine;
		child.ends [ i ] = theirs;

	}

	stock::list < stock::text > words;
	stock::list < stock::text > environment;
	stock::list < char* > argument_list;
	stock::list < char* > environment_list;

	words.push ( program );

	for ( const stock::text& argument : settings.arguments )
		words.push ( argument );

	spawn_environment_list ( settings, environment );

	for ( stock::text& word : words )
		argument_list.push ( word.letters ? word.letters : const_cast < char* > ( "" ) );

	for ( stock::text& entry : environment )
		environment_list.push ( entry.letters ? entry.letters : const_cast < char* > ( "" ) );

	argument_list.push ( nullptr );
	environment_list.push ( nullptr );
	child.program = program.get ( );
	child.arguments = argument_list.data ( );
	child.environment = environment_list.data ( );
	child.folder = settings.folder.empty ( ) ? nullptr : settings.folder.get ( );
	child.parent = static_cast < int32_t > ( linux_call ( LINUX_CALL_GETPID ) );

	int64_t made = -1;
	uint8_t* stack = fine ? static_cast < uint8_t* > ( linux_map ( nullptr, SPAWN_CHILD_STACK, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS | LINUX_MAP_STACK, -1, 0 ) ) : nullptr;

	if ( stack ) {

		made = linux_spawn_clone ( LINUX_CLONE_VM | LINUX_CLONE_VFORK | LINUX_SIGCHLD, stack + SPAWN_CHILD_STACK, &child );
		linux_call ( LINUX_CALL_MUNMAP, stack, SPAWN_CHILD_STACK );

	}

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
		if ( child.ends [ i ] >= 0 )
			linux_call ( LINUX_CALL_CLOSE, child.ends [ i ] );

	if ( made > 0 && child.failure != 0 ) {

		int32_t status = 0;

		linux_call ( LINUX_CALL_WAIT4, made, &status, 0, nullptr );
		made = -1;

	}

	if ( made <= 0 ) {

		for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
			spawn_pipe_close ( run->pipes [ i ] );

		spawn_forget ( run );

		if ( run->own_hub ) {

			stock::destruct ( run->own_hub );
			stock::release ( run->own_hub );

		}

		stock::destruct ( run );
		stock::release ( run );
		run = nullptr;

		return false;

	}

	int64_t watch = linux_call ( LINUX_CALL_PIDFD_OPEN, made, 0 );

	run->process = static_cast < int32_t > ( made );
	run->id = static_cast < uint32_t > ( made );
	run->exit_watch = linux_failed ( watch ) ? -1 : static_cast < int32_t > ( watch );
	hub->runs.push ( run );

	if ( run->input.empty ( ) )
		spawn_pipe_close ( run->pipes [ 0 ] );

	return true;

}

void os::process::kill ( ) {

	if ( !run || run->finished || run->process <= 0 )
		return;

	linux_call ( LINUX_CALL_KILL, run->process, LINUX_SIGKILL );
	run->killed = true;

}

void os::process::close ( ) {

	if ( !run )
		return;

	kill ( );
	spawn_drain ( run );
	spawn_forget ( run );

	if ( run->own_hub ) {

		stock::destruct ( run->own_hub );
		stock::release ( run->own_hub );

	}

	stock::destruct ( run );
	stock::release ( run );
	run = nullptr;

}

void os::spawn_pipe_close ( spawn_pipe& pipe ) {

	if ( pipe.file < 0 )
		return;

	linux_call ( LINUX_CALL_CLOSE, pipe.file );
	pipe.file = -1;

}

void os::spawn_settle ( spawn_run* run ) {

	if ( run->finished || run->process <= 0 )
		return;

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
		if ( run->pipes [ i ].file >= 0 )
			return;

	int32_t status = 0;

	if ( linux_call ( LINUX_CALL_WAIT4, run->process, &status, LINUX_WAIT_NO_HANG, nullptr ) != run->process )
		return;

	run->code = spawn_code_of ( status, run->killed );
	run->finished = true;

	if ( run->exit_watch >= 0 )
		linux_call ( LINUX_CALL_CLOSE, run->exit_watch );

	run->exit_watch = -1;

}

void os::spawn_drain ( spawn_run* run ) {

	for ( int32_t i = 0; i < SPAWN_PIPES; i++ )
		spawn_pipe_close ( run->pipes [ i ] );

	if ( !run->finished && run->process > 0 ) {

		int32_t status = 0;
		int64_t reaped = linux_call ( LINUX_CALL_WAIT4, run->process, &status, 0, nullptr );

		while ( reaped == -LINUX_EINTR )
			reaped = linux_call ( LINUX_CALL_WAIT4, run->process, &status, 0, nullptr );

		run->code = spawn_code_of ( status, run->killed );
		run->finished = true;

	}

	if ( run->exit_watch >= 0 )
		linux_call ( LINUX_CALL_CLOSE, run->exit_watch );

	run->exit_watch = -1;

}

bool os::spawn_gone ( uint32_t id, int64_t nanoseconds ) {

	int64_t watch = linux_call ( LINUX_CALL_PIDFD_OPEN, id, 0 );

	if ( watch == -LINUX_ESRCH )
		return true;

	if ( linux_failed ( watch ) ) {

		int64_t deadline = nanoseconds < 0 ? -1 : clock_now ( ) + nanoseconds;

		while ( linux_call ( LINUX_CALL_KILL, id, 0 ) != -LINUX_ESRCH ) {

			if ( deadline >= 0 && clock_now ( ) >= deadline )
				return false;

			clock_rest ( 1000000 );

		}

		return true;

	}

	linux_poll one;
	linux_time limit = linux_span ( nanoseconds < 0 ? 0 : nanoseconds );

	one.file = static_cast < int32_t > ( watch );
	one.wanted = LINUX_POLL_IN;

	bool gone = linux_call ( LINUX_CALL_PPOLL, &one, 1, nanoseconds < 0 ? nullptr : &limit, nullptr, 8 ) > 0;

	linux_call ( LINUX_CALL_CLOSE, watch );

	return gone;

}

bool os::spawn_find_program ( const stock::text& program, stock::text& out ) {

	out = program;

	if ( program.find ( "/" ) >= 0 )
		return true;

	stock::text path;

	if ( !environment_get ( "PATH", path ) )
		path = stock::text ( "/usr/local/bin:/usr/bin:/bin" );

	for ( int32_t from = 0; from <= path.size ( ); ) {

		int32_t end = path.find ( ":", from );

		if ( end < 0 )
			end = path.size ( );

		stock::text folder = end > from ? path.part ( from, end - from ) : stock::text ( "." );
		stock::text full = stock::path_join ( folder, program );

		if ( linux_call ( LINUX_CALL_FACCESSAT, LINUX_AT_HERE, full.get ( ), LINUX_X_OK, 0 ) == 0 ) {

			out = full;

			return true;

		}

		from = end + 1;

	}

	return false;

}

void os::spawn_environment_list ( const spawn_settings& settings, stock::list < stock::text >& out ) {

	out.clear ( );

	if ( settings.environment_mode != spawn_environment::REPLACE )
		linux_environment_copy ( out );

	if ( settings.environment_mode == spawn_environment::INHERIT )
		return;

	for ( const stock::text& given : settings.environment ) {

		if ( given.empty ( ) )
			continue;

		int32_t equal = given.find ( "=", 1 );
		stock::text name = equal < 0 ? given : given.part ( 0, equal );

		for ( int32_t i = out.count ( ) - 1; i >= 0; i-- )
			if ( spawn_name_matches ( out [ i ], name ) )
				out.remove ( i );

		if ( equal >= 0 )
			out.push ( given );

	}

}

bool os::spawn_name_matches ( const stock::text& entry, const stock::text& name ) {

	return entry.size ( ) > name.size ( ) && entry.starts ( name.get ( ) ) && entry [ name.size ( ) ] == '=';

}

int32_t os::spawn_code_of ( int32_t status, bool killed ) {

	if ( ( status & 0x7F ) == 0 )
		return ( status >> 8 ) & 0xFF;

	return killed ? SPAWN_KILLED_CODE : 128 + ( status & 0x7F );

}

#endif