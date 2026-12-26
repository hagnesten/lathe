#include "os/process/machine/machine.h"
#include "os/process/control/control.h"
#include "os/memory/pages/pages.h"
#include "os/windows/machine/machine.h"
#include "os/linux/kernel/kernel.h"

const char* os::system_name ( system_kind kind ) {

	return kind == system_kind::LINUX ? "Linux" : "Windows";

}

os::processor_kind os::processor_now ( ) {

#if defined ( __aarch64__ )
	return processor_kind::ARM64;
#else
	return processor_kind::X64;
#endif

}

os::machine_facts os::machine_read ( ) {

	machine_facts facts;

	facts.system = system_now ( );
	facts.cores = processor_count ( );
	facts.page_size = page_size ( );
	facts.memory = machine_memory ( );

	return facts;

}

#if defined ( _WIN32 )

os::system_kind os::system_now ( ) {

	return system_kind::WINDOWS;

}

int64_t os::machine_memory ( ) {

	win32_memory_status status = { };

	status.length = sizeof ( status );

	return GlobalMemoryStatusEx ( &status ) ? static_cast < int64_t > ( status.total_physical ) : 0;

}

const char* os::program_suffix ( ) {

	return ".exe";

}

const char* os::library_suffix ( ) {

	return ".dll";

}

char os::path_list_separator ( ) {

	return ';';

}

#elif defined ( __linux__ )

os::system_kind os::system_now ( ) {

	return system_kind::LINUX;

}

int64_t os::machine_memory ( ) {

	linux_system_facts facts = { };

	if ( linux_failed ( linux_call ( LINUX_CALL_SYSINFO, &facts ) ) )
		return 0;

	return static_cast < int64_t > ( facts.total_memory * ( facts.memory_unit > 0 ? facts.memory_unit : 1u ) );

}

const char* os::program_suffix ( ) {

	return "";

}

const char* os::library_suffix ( ) {

	return ".so";

}

char os::path_list_separator ( ) {

	return ':';

}

#endif