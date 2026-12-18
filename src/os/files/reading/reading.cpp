#include "os/files/reading/reading.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/linux/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

os::file_reader::~file_reader ( ) {

	stop ( );

}

bool os::file_reader::running ( ) const {

	return state != nullptr;

}

os::file_error os::file_reader::queue ( int32_t file, int64_t offset, void* into, int64_t size, int32_t priority, uint64_t& ticket ) {

	ticket = 0;

	if ( !state )
		return file_error::CLOSED;

	if ( file < 0 || file >= state->files.count ( ) || !state->files [ file ] )
		return file_error::BAD_REQUEST;

	if ( offset < 0 || size < 0 || ( size > 0 && !into ) )
		return file_error::BAD_REQUEST;

	if ( state->uncached [ file ] && ( offset % 4096 != 0 || size % 4096 != 0 || reinterpret_cast < uintptr_t > ( into ) % 4096 != 0 ) )
		return file_error::BAD_REQUEST;

	int32_t at = 0;

	if ( !state->free_jobs.empty ( ) ) {

		at = state->free_jobs.back ( );
		state->free_jobs.pop ( );

	} else {

		at = state->jobs.count ( );
		state->jobs.push ( read_job ( ) );

	}

	read_job& job = state->jobs [ at ];
	uint32_t generation = job.generation;

	job = read_job ( );
	job.generation = generation;
	job.into = static_cast < uint8_t* > ( into );
	job.offset = offset;
	job.size = size;
	job.file = file;
	job.priority = priority;
	job.queued = ++state->queued;
	job.phase = read_phase::WAITING;
	ticket = ( static_cast < uint64_t > ( generation ) << 32 ) | static_cast < uint32_t > ( at );

	if ( size == 0 )
		finish ( at, file_error::NONE );
	else
		issue ( );

	return file_error::NONE;

}

os::read_job* os::file_reader::find ( uint64_t ticket ) {

	if ( !state )
		return nullptr;

	int64_t at = static_cast < int64_t > ( ticket & 0xFFFFFFFFu );
	uint32_t generation = static_cast < uint32_t > ( ticket >> 32 );

	if ( at >= state->jobs.count ( ) )
		return nullptr;

	read_job& job = state->jobs [ static_cast < int32_t > ( at ) ];

	return job.generation == generation && job.phase != read_phase::FREE ? &job : nullptr;

}

bool os::file_reader::poll ( uint64_t ticket, read_result& out ) {

	out = read_result ( );

	if ( !state ) {

		out.error = file_error::CLOSED;

		return true;

	}

	if ( !find ( ticket ) ) {

		out.error = file_error::BAD_REQUEST;

		return true;

	}

	pump ( 0 );

	read_job* job = find ( ticket );

	if ( job->phase != read_phase::FINISHED )
		return false;

	out = job->result;
	job->phase = read_phase::FREE;
	job->generation++;
	state->free_jobs.push ( static_cast < int32_t > ( ticket & 0xFFFFFFFFu ) );

	return true;

}

bool os::file_reader::wait ( uint64_t ticket, read_result& out, int64_t limit ) {

	int64_t began = clock_now ( );

	for ( ;; ) {

		if ( poll ( ticket, out ) )
			return true;

		int64_t left = limit < 0 ? READING_FOREVER : limit - ( clock_now ( ) - began );

		if ( limit >= 0 && left <= 0 )
			return false;

		pump ( left );

	}

}

int32_t os::file_reader::unfinished ( ) const {

	int32_t count = 0;

	if ( state )
		for ( const read_job& job : state->jobs )
			if ( job.phase == read_phase::WAITING || job.phase == read_phase::RUNNING )
				count++;

	return count;

}

void os::file_reader::issue ( ) {

	while ( state->busy < state->slots.count ( ) ) {

		int32_t best = -1;

		for ( int32_t i = 0; i < state->jobs.count ( ); i++ ) {

			const read_job& job = state->jobs [ i ];

			if ( job.phase != read_phase::WAITING )
				continue;

			if ( best < 0 || job.priority > state->jobs [ best ].priority || ( job.priority == state->jobs [ best ].priority && job.queued < state->jobs [ best ].queued ) )
				best = i;

		}

		if ( best < 0 )
			return;

		send ( best );

	}

}

void os::file_reader::finish ( int32_t job, file_error error ) {

	read_job& work = state->jobs [ job ];

	work.phase = read_phase::FINISHED;
	work.result.error = error;
	work.result.got = work.done;
	work.result.order = ++state->finished;

}

void os::file_reader::settle ( int32_t slot, file_error error, int64_t got ) {

	reading_slot& place = state->slots [ slot ];
	int32_t job = place.job;
	read_job& work = state->jobs [ job ];
	uint32_t asked = place.asked;

	place.job = -1;
	work.slot = -1;
	work.done += got;
	state->busy--;

	if ( work.phase == read_phase::FINISHED )
		return;

	if ( work.canceling )
		finish ( job, file_error::CANCELED );
	else if ( error != file_error::NONE )
		finish ( job, error );
	else if ( got < asked || work.done >= work.size )
		finish ( job, file_error::NONE );
	else
		send ( job );

}

#if defined ( _WIN32 )

os::file_error os::file_reader::start ( int32_t in_flight ) {

	stop ( );

	void* port = CreateIoCompletionPort ( WIN32_HANDLE_NONE, nullptr, 0, 1 );

	if ( !port )
		return win32_error ( GetLastError ( ) );

	state = stock::construct < reading_state > ( stock::allocate ( sizeof ( reading_state ), stock::memory_tag::FILES ) );
	state->port = port;
	state->slots.resize ( stock::clamp ( in_flight, 1, READING_IN_FLIGHT_MOST ) );

	return file_error::NONE;

}

void os::file_reader::stop ( ) {

	if ( !state )
		return;

	for ( read_job& job : state->jobs ) {

		if ( job.phase == read_phase::WAITING ) {

			job.phase = read_phase::FINISHED;
			job.result.error = file_error::CANCELED;

		}

		job.canceling = true;

	}

	for ( reading_slot& slot : state->slots )
		if ( slot.job >= 0 )
			CancelIoEx ( state->files [ state->jobs [ slot.job ].file ], &slot.overlapped );

	while ( state->busy > 0 )
		pump ( READING_FOREVER );

	for ( void* file : state->files )
		if ( file )
			CloseHandle ( file );

	CloseHandle ( state->port );
	stock::destruct ( state );
	stock::release ( state );
	state = nullptr;

}

os::file_error os::file_reader::open ( const stock::text& path, int32_t& file, bool uncached ) {

	stock::list < wchar_t > wide;

	file = -1;

	if ( !state )
		return file_error::CLOSED;

	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	uint32_t flags = WIN32_FLAG_OVERLAPPED | ( uncached ? WIN32_FLAG_NO_BUFFERING : 0u );
	void* opened = CreateFileW ( wide.data ( ), WIN32_GENERIC_READ, WIN32_SHARE_READ | WIN32_SHARE_WRITE | WIN32_SHARE_DELETE, nullptr, WIN32_OPEN_EXISTING, flags, nullptr );

	if ( opened == WIN32_HANDLE_NONE )
		return win32_failure ( wide.data ( ), GetLastError ( ) );

	int32_t at = state->files.find ( nullptr );

	if ( at < 0 ) {

		at = state->files.count ( );
		state->files.push ( nullptr );
		state->uncached.push ( false );

	}

	if ( !CreateIoCompletionPort ( opened, state->port, static_cast < uintptr_t > ( at ), 0 ) ) {

		bad = win32_error ( GetLastError ( ) );
		CloseHandle ( opened );

		return bad;

	}

	state->files [ at ] = opened;
	state->uncached [ at ] = uncached;
	file = at;

	return file_error::NONE;

}

os::file_error os::file_reader::close ( int32_t file ) {

	if ( !state )
		return file_error::CLOSED;

	if ( file < 0 || file >= state->files.count ( ) || !state->files [ file ] )
		return file_error::BAD_REQUEST;

	for ( const read_job& job : state->jobs )
		if ( job.file == file && ( job.phase == read_phase::WAITING || job.phase == read_phase::RUNNING ) )
			return file_error::BUSY;

	CloseHandle ( state->files [ file ] );
	state->files [ file ] = nullptr;

	return file_error::NONE;

}

os::file_error os::file_reader::file_size ( int32_t file, int64_t& out ) const {

	out = 0;

	if ( !state )
		return file_error::CLOSED;

	if ( file < 0 || file >= state->files.count ( ) || !state->files [ file ] )
		return file_error::BAD_REQUEST;

	if ( !GetFileSizeEx ( state->files [ file ], &out ) )
		return win32_error ( GetLastError ( ) );

	return file_error::NONE;

}

bool os::file_reader::cancel ( uint64_t ticket ) {

	read_job* job = find ( ticket );

	if ( !job || job->phase == read_phase::FINISHED )
		return false;

	if ( job->phase == read_phase::WAITING ) {

		finish ( static_cast < int32_t > ( ticket & 0xFFFFFFFFu ), file_error::CANCELED );

		return true;

	}

	job->canceling = true;
	CancelIoEx ( state->files [ job->file ], &state->slots [ job->slot ].overlapped );

	return true;

}

int32_t os::file_reader::pump ( int64_t limit ) {

	if ( !state || state->busy == 0 )
		return 0;

	win32_overlapped_entry entries [ READING_BATCH ];
	uint32_t taken = 0;
	uint32_t milliseconds = limit < 0 ? WIN32_INFINITE : static_cast < uint32_t > ( stock::min < int64_t > ( ( limit + 999999 ) / 1000000, 0x7FFFFFFF ) );

	if ( !GetQueuedCompletionStatusEx ( state->port, entries, READING_BATCH, &taken, milliseconds, 0 ) )
		return 0;

	for ( uint32_t i = 0; i < taken; i++ ) {

		reading_slot* slot = reinterpret_cast < reading_slot* > ( entries [ i ].overlapped );
		int32_t at = static_cast < int32_t > ( slot - state->slots.data ( ) );

		if ( at < 0 || at >= state->slots.count ( ) || slot->job < 0 )
			continue;

		uint32_t got = 0;
		file_error error = file_error::NONE;

		if ( !GetOverlappedResult ( state->files [ state->jobs [ slot->job ].file ], &slot->overlapped, &got, 0 ) ) {

			uint32_t code = GetLastError ( );

			error = code == WIN32_ERROR_HANDLE_EOF ? file_error::NONE : win32_error ( code );

		}

		settle ( at, error, got );

	}

	issue ( );

	return static_cast < int32_t > ( taken );

}

bool os::file_reader::send ( int32_t job ) {

	int32_t free = 0;

	while ( free < state->slots.count ( ) && state->slots [ free ].job >= 0 )
		free++;

	read_job& work = state->jobs [ job ];
	reading_slot& slot = state->slots [ free ];
	int64_t from = work.offset + work.done;
	uint32_t piece = static_cast < uint32_t > ( stock::min < int64_t > ( work.size - work.done, READING_PIECE ) );

	slot.overlapped = win32_overlapped { };
	slot.overlapped.offset = static_cast < uint32_t > ( from );
	slot.overlapped.offset_high = static_cast < uint32_t > ( from >> 32 );
	slot.job = job;
	slot.asked = piece;
	work.slot = free;
	work.phase = read_phase::RUNNING;
	state->busy++;

	if ( ReadFile ( state->files [ work.file ], work.into + work.done, piece, nullptr, &slot.overlapped ) )
		return true;

	uint32_t code = GetLastError ( );

	if ( code == WIN32_ERROR_IO_PENDING )
		return true;

	slot.job = -1;
	work.slot = -1;
	state->busy--;
	finish ( job, code == WIN32_ERROR_HANDLE_EOF ? file_error::NONE : win32_error ( code ) );

	return false;

}

#elif defined ( __linux__ )

os::file_error os::file_reader::start ( int32_t in_flight ) {

	stop ( );

	state = stock::construct < reading_state > ( stock::allocate ( sizeof ( reading_state ), stock::memory_tag::FILES ) );
	state->slots.resize ( stock::clamp ( in_flight, 1, READING_IN_FLIGHT_MOST ) );

	return file_error::NONE;

}

void os::file_reader::stop ( ) {

	if ( !state )
		return;

	for ( read_job& job : state->jobs ) {

		if ( job.phase == read_phase::WAITING ) {

			job.phase = read_phase::FINISHED;
			job.result.error = file_error::CANCELED;

		}

		job.canceling = true;

	}

	while ( state->busy > 0 )
		pump ( READING_FOREVER );

	for ( void* file : state->files )
		if ( file )
			linux_call ( LINUX_CALL_CLOSE, linux_file_of ( file ) );

	stock::destruct ( state );
	stock::release ( state );
	state = nullptr;

}

os::file_error os::file_reader::open ( const stock::text& path, int32_t& file, bool uncached ) {

	file = -1;

	if ( !state )
		return file_error::CLOSED;

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	int32_t flags = LINUX_O_RDONLY | LINUX_O_CLOEXEC | LINUX_O_NOCTTY;
	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), flags | ( uncached ? LINUX_O_DIRECT : 0 ), 0 );

	if ( opened == -LINUX_EINVAL && uncached )
		opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), flags, 0 );

	if ( linux_failed ( opened ) )
		return linux_file_error ( opened );

	linux_file_facts facts = { };

	if ( linux_failed ( linux_call ( LINUX_CALL_FSTAT, opened, &facts ) ) || ( facts.mode & LINUX_S_IFMT ) == LINUX_S_IFDIR ) {

		linux_call ( LINUX_CALL_CLOSE, opened );

		return file_error::NOT_FILE;

	}

	if ( linux_share_take ( static_cast < int32_t > ( opened ), LINUX_SHARE_READ, LINUX_SHARE_ALL ) != file_error::NONE ) {

		linux_call ( LINUX_CALL_CLOSE, opened );

		return file_error::BUSY;

	}

	int32_t at = state->files.find ( nullptr );

	if ( at < 0 ) {

		at = state->files.count ( );
		state->files.push ( nullptr );
		state->uncached.push ( false );

	}

	state->files [ at ] = linux_handle ( static_cast < int32_t > ( opened ) );
	state->uncached [ at ] = uncached;
	file = at;

	return file_error::NONE;

}

os::file_error os::file_reader::close ( int32_t file ) {

	if ( !state )
		return file_error::CLOSED;

	if ( file < 0 || file >= state->files.count ( ) || !state->files [ file ] )
		return file_error::BAD_REQUEST;

	for ( const read_job& job : state->jobs )
		if ( job.file == file && ( job.phase == read_phase::WAITING || job.phase == read_phase::RUNNING ) )
			return file_error::BUSY;

	linux_call ( LINUX_CALL_CLOSE, linux_file_of ( state->files [ file ] ) );
	state->files [ file ] = nullptr;

	return file_error::NONE;

}

os::file_error os::file_reader::file_size ( int32_t file, int64_t& out ) const {

	linux_file_facts facts = { };

	out = 0;

	if ( !state )
		return file_error::CLOSED;

	if ( file < 0 || file >= state->files.count ( ) || !state->files [ file ] )
		return file_error::BAD_REQUEST;

	int64_t result = linux_call ( LINUX_CALL_FSTAT, linux_file_of ( state->files [ file ] ), &facts );

	if ( linux_failed ( result ) )
		return linux_file_error ( result );

	out = facts.size;

	return file_error::NONE;

}

bool os::file_reader::cancel ( uint64_t ticket ) {

	read_job* job = find ( ticket );

	if ( !job || job->phase == read_phase::FINISHED )
		return false;

	if ( job->phase == read_phase::WAITING ) {

		finish ( static_cast < int32_t > ( ticket & 0xFFFFFFFFu ), file_error::CANCELED );

		return true;

	}

	job->canceling = true;

	return true;

}

int32_t os::file_reader::pump ( int64_t limit ) {

	if ( !state || state->busy == 0 )
		return 0;

	int32_t done = 0;

	for ( int32_t at = 0; at < state->slots.count ( ); at++ ) {

		reading_slot& slot = state->slots [ at ];

		if ( slot.job < 0 )
			continue;

		read_job& work = state->jobs [ slot.job ];
		file_error error = file_error::NONE;
		int64_t got = 0;

		if ( !work.canceling ) {

			int32_t file = linux_file_of ( state->files [ work.file ] );

			while ( got < slot.asked ) {

				int64_t read = linux_call ( LINUX_CALL_PREAD, file, work.into + work.done + got, slot.asked - got, work.offset + work.done + got );

				if ( read == -LINUX_EINTR )
					continue;

				if ( linux_failed ( read ) ) {

					error = linux_file_error ( read );

					break;

				}

				if ( read == 0 )
					break;

				got += read;

			}

		}

		settle ( at, error, got );
		done++;

	}

	issue ( );

	return done;

}

bool os::file_reader::send ( int32_t job ) {

	int32_t free = 0;

	while ( free < state->slots.count ( ) && state->slots [ free ].job >= 0 )
		free++;

	read_job& work = state->jobs [ job ];
	reading_slot& slot = state->slots [ free ];

	slot.job = job;
	slot.asked = static_cast < uint32_t > ( stock::min < int64_t > ( work.size - work.done, READING_PIECE ) );
	work.slot = free;
	work.phase = read_phase::RUNNING;
	state->busy++;

	return true;

}

#endif