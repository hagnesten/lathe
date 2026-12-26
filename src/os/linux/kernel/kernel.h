#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/arm_calls/arm_calls.h"

#if defined ( __linux__ )

#if !defined ( __aarch64__ )

#define LINUX_CALL_READ 0
#define LINUX_CALL_WRITE 1
#define LINUX_CALL_CLOSE 3
#define LINUX_CALL_FSTAT 5
#define LINUX_CALL_POLL 7
#define LINUX_CALL_LSEEK 8
#define LINUX_CALL_MMAP 9
#define LINUX_CALL_MPROTECT 10
#define LINUX_CALL_MUNMAP 11
#define LINUX_CALL_SIGNAL_ACTION 13
#define LINUX_CALL_SIGNAL_MASK 14
#define LINUX_CALL_IOCTL 16
#define LINUX_CALL_PREAD 17
#define LINUX_CALL_PWRITE 18
#define LINUX_CALL_SCHED_YIELD 24
#define LINUX_CALL_MSYNC 26
#define LINUX_CALL_MADVISE 28
#define LINUX_CALL_SHMGET 29
#define LINUX_CALL_SHMAT 30
#define LINUX_CALL_SHMCTL 31
#define LINUX_CALL_DUP2 33
#define LINUX_CALL_NANOSLEEP 35
#define LINUX_CALL_GETPID 39
#define LINUX_CALL_SENDFILE 40
#define LINUX_CALL_SOCKET 41
#define LINUX_CALL_CONNECT 42
#define LINUX_CALL_SENDTO 44
#define LINUX_CALL_RECVFROM 45
#define LINUX_CALL_SENDMSG 46
#define LINUX_CALL_RECVMSG 47
#define LINUX_CALL_BIND 49
#define LINUX_CALL_LISTEN 50
#define LINUX_CALL_CLONE 56
#define LINUX_CALL_VFORK 58
#define LINUX_CALL_EXECVE 59
#define LINUX_CALL_EXIT 60
#define LINUX_CALL_WAIT4 61
#define LINUX_CALL_KILL 62
#define LINUX_CALL_UNAME 63
#define LINUX_CALL_SHMDT 67
#define LINUX_CALL_FCNTL 72
#define LINUX_CALL_FLOCK 73
#define LINUX_CALL_FSYNC 74
#define LINUX_CALL_FTRUNCATE 77
#define LINUX_CALL_GETCWD 79
#define LINUX_CALL_CHDIR 80
#define LINUX_CALL_READLINK 89
#define LINUX_CALL_FCHMOD 91
#define LINUX_CALL_UMASK 95
#define LINUX_CALL_GETRLIMIT 97
#define LINUX_CALL_SYSINFO 99
#define LINUX_CALL_GETUID 102
#define LINUX_CALL_GETPPID 110
#define LINUX_CALL_SETSID 112
#define LINUX_CALL_GETPRIORITY 140
#define LINUX_CALL_SETPRIORITY 141
#define LINUX_CALL_PRCTL 157
#define LINUX_CALL_ARCH_PRCTL 158
#define LINUX_CALL_GETTID 186
#define LINUX_CALL_TKILL 200
#define LINUX_CALL_FUTEX 202
#define LINUX_CALL_SCHED_SETAFFINITY 203
#define LINUX_CALL_SCHED_GETAFFINITY 204
#define LINUX_CALL_GETDENTS64 217
#define LINUX_CALL_SET_TID_ADDRESS 218
#define LINUX_CALL_CLOCK_GETTIME 228
#define LINUX_CALL_CLOCK_NANOSLEEP 230
#define LINUX_CALL_EXIT_GROUP 231
#define LINUX_CALL_WAITID 247
#define LINUX_CALL_INOTIFY_ADD_WATCH 254
#define LINUX_CALL_INOTIFY_RM_WATCH 255
#define LINUX_CALL_OPENAT 257
#define LINUX_CALL_MKDIRAT 258
#define LINUX_CALL_NEWFSTATAT 262
#define LINUX_CALL_UNLINKAT 263
#define LINUX_CALL_LINKAT 265
#define LINUX_CALL_READLINKAT 267
#define LINUX_CALL_FCHMODAT 268
#define LINUX_CALL_FACCESSAT 269
#define LINUX_CALL_PPOLL 271
#define LINUX_CALL_ACCEPT4 288
#define LINUX_CALL_EVENTFD2 290
#define LINUX_CALL_DUP3 292
#define LINUX_CALL_PIPE2 293
#define LINUX_CALL_INOTIFY_INIT1 294
#define LINUX_CALL_PRLIMIT64 302
#define LINUX_CALL_GETCPU 309
#define LINUX_CALL_RENAMEAT2 316
#define LINUX_CALL_GETRANDOM 318
#define LINUX_CALL_MEMFD_CREATE 319
#define LINUX_CALL_COPY_FILE_RANGE 326
#define LINUX_CALL_PIDFD_OPEN 434

#endif

#define LINUX_EPERM 1
#define LINUX_ENOENT 2
#define LINUX_ESRCH 3
#define LINUX_EINTR 4
#define LINUX_EIO 5
#define LINUX_ENXIO 6
#define LINUX_E2BIG 7
#define LINUX_ENOEXEC 8
#define LINUX_EBADF 9
#define LINUX_ECHILD 10
#define LINUX_EAGAIN 11
#define LINUX_ENOMEM 12
#define LINUX_EACCES 13
#define LINUX_EFAULT 14
#define LINUX_EBUSY 16
#define LINUX_EEXIST 17
#define LINUX_EXDEV 18
#define LINUX_ENODEV 19
#define LINUX_ENOTDIR 20
#define LINUX_EISDIR 21
#define LINUX_EINVAL 22
#define LINUX_ENFILE 23
#define LINUX_EMFILE 24
#define LINUX_ETXTBSY 26
#define LINUX_EFBIG 27
#define LINUX_ENOSPC 28
#define LINUX_ESPIPE 29
#define LINUX_EROFS 30
#define LINUX_EMLINK 31
#define LINUX_EPIPE 32
#define LINUX_ERANGE 34
#define LINUX_ENAMETOOLONG 36
#define LINUX_ENOLCK 37
#define LINUX_ENOSYS 38
#define LINUX_ENOTEMPTY 39
#define LINUX_ELOOP 40
#define LINUX_EOVERFLOW 75
#define LINUX_EADDRINUSE 98
#define LINUX_ETIMEDOUT 110
#define LINUX_EDQUOT 122
#define LINUX_ECANCELED 125

#define LINUX_STDIN 0
#define LINUX_STDOUT 1
#define LINUX_STDERR 2

#define LINUX_PROT_NONE 0x0
#define LINUX_PROT_READ 0x1
#define LINUX_PROT_WRITE 0x2
#define LINUX_PROT_EXEC 0x4
#define LINUX_MAP_SHARED 0x01
#define LINUX_MAP_PRIVATE 0x02
#define LINUX_MAP_FIXED 0x10
#define LINUX_MAP_ANONYMOUS 0x20
#define LINUX_MAP_NORESERVE 0x4000
#define LINUX_MAP_STACK 0x20000
#define LINUX_MS_SYNC 4
#define LINUX_MADV_DONTNEED 4
#define LINUX_IPC_PRIVATE 0
#define LINUX_IPC_CREAT 01000
#define LINUX_IPC_RMID 0
#define LINUX_SHM_OWNER_ONLY 0600

#define LINUX_CLOCK_REALTIME 0
#define LINUX_CLOCK_MONOTONIC 1
#define LINUX_TIMER_ABSTIME 1

#define LINUX_AT_HERE -100
#define LINUX_AT_SYMLINK_NOFOLLOW 0x100
#define LINUX_AT_REMOVEDIR 0x200
#define LINUX_AT_EMPTY_PATH 0x1000

#define LINUX_O_RDONLY 0x0
#define LINUX_O_WRONLY 0x1
#define LINUX_O_RDWR 0x2
#define LINUX_O_CREAT 0x40
#define LINUX_O_EXCL 0x80
#define LINUX_O_NOCTTY 0x100
#define LINUX_O_TRUNC 0x200
#define LINUX_O_APPEND 0x400
#define LINUX_O_NONBLOCK 0x800
#define LINUX_O_CLOEXEC 0x80000

#if !defined ( __aarch64__ )

#define LINUX_O_DIRECT 0x4000
#define LINUX_O_DIRECTORY 0x10000
#define LINUX_O_NOFOLLOW 0x20000

#endif

#define LINUX_F_GETFD 1
#define LINUX_F_SETFD 2
#define LINUX_F_GETFL 3
#define LINUX_F_SETFL 4
#define LINUX_FD_CLOEXEC 1

#define LINUX_LOCK_SH 1
#define LINUX_LOCK_EX 2
#define LINUX_LOCK_NB 4
#define LINUX_LOCK_UN 8

#define LINUX_S_IFMT 0170000u
#define LINUX_S_IFDIR 0040000u
#define LINUX_S_IFREG 0100000u
#define LINUX_S_IFLNK 0120000u

#define LINUX_DT_UNKNOWN 0
#define LINUX_DT_DIR 4
#define LINUX_DT_REG 8
#define LINUX_DT_LNK 10

#define LINUX_RENAME_NOREPLACE 1

#define LINUX_AT_NULL 0
#define LINUX_AT_PHDR 3
#define LINUX_AT_PHENT 4
#define LINUX_AT_PHNUM 5
#define LINUX_AT_PAGESZ 6
#define LINUX_AT_BASE 7
#define LINUX_AT_RANDOM 25
#define LINUX_AT_EXECFN 31
#define LINUX_AT_SYSINFO_EHDR 33

#define LINUX_SIGINT 2
#define LINUX_SIGKILL 9
#define LINUX_SIGPIPE 13
#define LINUX_SIGTERM 15
#define LINUX_SIGCHLD 17
#define LINUX_SIG_DEFAULT 0
#define LINUX_SIG_IGNORE 1
#define LINUX_SIGNAL_RESTART 0x10000000
#define LINUX_SIGNAL_RESTORER 0x04000000
#define LINUX_SIG_SETMASK 2

#define LINUX_PR_SET_PDEATHSIG 1
#define LINUX_PR_SET_NAME 15
#define LINUX_PR_GET_NAME 16
#define LINUX_ARCH_SET_FS 0x1002
#define LINUX_RLIMIT_STACK 3
#define LINUX_RLIMIT_NOFILE 7
#define LINUX_PRIO_PROCESS 0

#define LINUX_AF_UNIX 1
#define LINUX_SOCK_STREAM 1
#define LINUX_SOCK_DGRAM 2
#define LINUX_SOCK_NONBLOCK 0x800
#define LINUX_SOCK_CLOEXEC 0x80000
#define LINUX_LOCAL_PATH_ROOM 108
#define LINUX_SOL_SOCKET 1
#define LINUX_SCM_RIGHTS 1
#define LINUX_MSG_DONTWAIT 0x40
#define LINUX_MSG_NOSIGNAL 0x4000
#define LINUX_MSG_CMSG_CLOEXEC 0x40000000
#define LINUX_MFD_CLOEXEC 1u
#define LINUX_EVENT_CLOEXEC 0x80000
#define LINUX_EVENT_NONBLOCK 0x800
#define LINUX_POLL_IN 0x001
#define LINUX_POLL_OUT 0x004
#define LINUX_POLL_ERROR 0x008
#define LINUX_POLL_HANG_UP 0x010

#if defined ( __aarch64__ )

#define LINUX_VDSO_CLOCK "__kernel_clock_gettime"

#else

#define LINUX_VDSO_CLOCK "__vdso_clock_gettime"

#endif

#define LINUX_OPENER "/usr/bin/xdg-open"
#define LINUX_PRELOADED "LATHE_PRELOADED"
#define LINUX_PRELOAD "LD_PRELOAD"
#define LINUX_R_OK 4
#define LINUX_PATH_ROOM 4096

#define LINUX_ERROR_MOST 4095

namespace os {

	struct linux_time {

		int64_t seconds = 0;
		int64_t nanoseconds = 0;

	};

	struct linux_file_facts {

#if defined ( __aarch64__ )
		uint64_t device;
		uint64_t node;
		uint32_t mode;
		uint32_t links;
		uint32_t user;
		uint32_t group;
		uint64_t special;
		uint64_t padding;
		int64_t size;
		int32_t block_size;
		int32_t padding_more;
		int64_t blocks;
		linux_time accessed;
		linux_time modified;
		linux_time changed;
		uint32_t unused [ 2 ];
#else
		uint64_t device;
		uint64_t node;
		uint64_t links;
		uint32_t mode;
		uint32_t user;
		uint32_t group;
		int32_t padding;
		uint64_t special;
		int64_t size;
		int64_t block_size;
		int64_t blocks;
		linux_time accessed;
		linux_time modified;
		linux_time changed;
		int64_t unused [ 3 ];
#endif

	};

	struct linux_folder_record {

		uint64_t node;
		int64_t offset;
		uint16_t length;
		uint8_t kind;
		char name [ 1 ];

	};

	struct linux_limit {

		uint64_t now = 0;
		uint64_t most = 0;

	};

	struct linux_signal_action {

		uint64_t handler = 0;
		uint64_t flags = 0;
		uint64_t restorer = 0;
		uint64_t mask = 0;

	};

	struct linux_system_facts {

		int64_t uptime;
		uint64_t loads [ 3 ];
		uint64_t total_memory;
		uint64_t free_memory;
		uint64_t shared_memory;
		uint64_t buffer_memory;
		uint64_t total_swap;
		uint64_t free_swap;
		uint16_t processes;
		uint16_t padding;
		uint32_t padding_more;
		uint64_t total_high;
		uint64_t free_high;
		uint32_t memory_unit;
		uint8_t reserved [ 4 ];

	};

	struct linux_local_address {

		uint16_t family = LINUX_AF_UNIX;
		char path [ LINUX_LOCAL_PATH_ROOM ] = { };

	};

	struct linux_poll {

		int32_t file = -1;
		int16_t wanted = 0;
		int16_t happened = 0;

	};

	struct linux_io_piece {

		void* base = nullptr;
		uint64_t size = 0;

	};

	struct linux_message {

		void* name = nullptr;
		uint32_t name_size = 0;
		uint32_t padding = 0;
		linux_io_piece* pieces = nullptr;
		uint64_t piece_count = 0;
		void* control = nullptr;
		uint64_t control_size = 0;
		int32_t flags = 0;
		int32_t padding_more = 0;

	};

	struct linux_process {

		int64_t argument_count = 0;
		char** arguments = nullptr;
		char** environment = nullptr;
		uint64_t* auxiliary = nullptr;
		int64_t page_size = 4096;
		const uint8_t* program_headers = nullptr;
		int64_t program_header_count = 0;
		int64_t program_header_size = 0;
		const uint8_t* vdso = nullptr;
		uint8_t* stack_top = nullptr;
		int64_t stack_size = 0;
		const uint64_t* dynamic = nullptr;
		bool hosted = false;
		int32_t ( *clock_read ) ( int32_t clock, linux_time* into ) = nullptr;
		int32_t ( *core_read ) ( uint32_t* core, uint32_t* node, void* cache ) = nullptr;

	};

	struct linux_environment {

		stock::spin lock;
		char* block = nullptr;
		int64_t used = 0;
		int64_t room = 0;

	};

	extern linux_process linux_process_now;

	extern linux_environment linux_environment_now;

	inline int64_t linux_raw_call ( int64_t number, int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, int64_t f ) {

		int64_t result = 0;

#if defined ( __aarch64__ )
		__asm__ volatile (
			"mov x8, %1\n"
			"mov x0, %2\n"
			"mov x1, %3\n"
			"mov x2, %4\n"
			"mov x3, %5\n"
			"mov x4, %6\n"
			"mov x5, %7\n"
			"svc #0\n"
			"mov %0, x0\n"
			: "=r" ( result )
			: "r" ( number ), "r" ( a ), "r" ( b ), "r" ( c ), "r" ( d ), "r" ( e ), "r" ( f )
			: "x0", "x1", "x2", "x3", "x4", "x5", "x8", "memory" );
#else
		__asm__ volatile (
			"mov %5, %%r10\n"
			"mov %6, %%r8\n"
			"mov %7, %%r9\n"
			"syscall\n"
			: "=a" ( result )
			: "a" ( number ), "D" ( a ), "S" ( b ), "d" ( c ), "r" ( d ), "r" ( e ), "r" ( f )
			: "rcx", "r8", "r9", "r10", "r11", "memory" );
#endif

		return result;

	}

	inline int64_t linux_word ( decltype ( nullptr ) ) {

		return 0;

	}

	template < typename kind >
	inline int64_t linux_word ( kind* value ) {

		return reinterpret_cast < int64_t > ( value );

	}

	template < typename kind >
	inline int64_t linux_word ( kind value ) {

		return static_cast < int64_t > ( value );

	}

	template < typename... kinds >
	inline int64_t linux_call ( int64_t number, kinds... given ) {

		static_assert ( sizeof... ( kinds ) <= 6, "a system call takes at most six arguments" );

		int64_t words [ 7 ] = { linux_word ( given )..., 0 };

		return linux_raw_call ( number, words [ 0 ], words [ 1 ], words [ 2 ], words [ 3 ], words [ 4 ], words [ 5 ] );

	}

	inline bool linux_failed ( int64_t result ) {

		return result < 0 && result >= -LINUX_ERROR_MOST;

	}

	inline int32_t linux_error ( int64_t result ) {

		return linux_failed ( result ) ? static_cast < int32_t > ( -result ) : 0;

	}

	inline void* linux_map ( void* at, int64_t size, int32_t protection, int32_t flags, int32_t file, int64_t offset ) {

		int64_t made = linux_call ( LINUX_CALL_MMAP, at, size, protection, flags, file, offset );

		return linux_failed ( made ) ? nullptr : reinterpret_cast < void* > ( made );

	}

	inline linux_time linux_span ( int64_t nanoseconds ) {

		linux_time made;

		made.seconds = nanoseconds / 1000000000ll;
		made.nanoseconds = nanoseconds % 1000000000ll;

		return made;

	}

	inline int64_t linux_nanoseconds ( const linux_time& time ) {

		return time.seconds * 1000000000ll + time.nanoseconds;

	}

	inline void* linux_handle ( int32_t file ) {

		return reinterpret_cast < void* > ( static_cast < intptr_t > ( file ) + 1 );

	}

	inline int32_t linux_file_of ( const void* handle ) {

		return static_cast < int32_t > ( reinterpret_cast < intptr_t > ( handle ) - 1 );

	}

	uint64_t linux_auxiliary ( uint64_t kind );

	int64_t linux_write_all ( int32_t file, const void* data, int64_t size );

	int64_t linux_text_length ( const char* text );

	void linux_words_split ( const stock::text& line, stock::list < stock::text >& out );

	int64_t linux_clock_read ( int32_t clock );

	bool linux_environment_match ( const char* entry, const char* name, int64_t length );

	bool linux_environment_own ( int64_t more );

	void linux_environment_copy ( stock::list < stock::text >& out );

	void linux_signals_begin ( );

	void linux_vdso_begin ( );

	void linux_preload ( );

	bool linux_library_exists ( const char* name );

}

extern "C" {

	void _start ( );

	void linux_start ( uint64_t* stack );

}

#endif