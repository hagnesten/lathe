#include "os/process/launch/launch.h"
#include "os/windows/desktop/desktop.h"
#include "os/linux/kernel/kernel.h"
#include "stock/containers/list/list.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

#if defined ( _WIN32 )

bool os::launch ( const stock::text& program, const stock::text& arguments, stock::text& why ) {

	stock::list < wchar_t > wide_program;
	stock::list < wchar_t > wide_arguments;

	stock::widen ( program.get ( ), program.size ( ), wide_program );
	stock::widen ( arguments.get ( ), arguments.size ( ), wide_arguments );
	wide_program.push ( 0 );
	wide_arguments.push ( 0 );

	void* done = ShellExecuteW ( nullptr, L"open", wide_program.data ( ), arguments.empty ( ) ? nullptr : wide_arguments.data ( ), nullptr, WIN32_SHOW_NORMAL );

	if ( reinterpret_cast < int64_t > ( done ) > WIN32_EXECUTE_FINE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot open " ).add ( program ).get ( ) );

	return false;

}

#elif defined ( __linux__ )

bool os::launch ( const stock::text& program, const stock::text& arguments, stock::text& why ) {

	stock::list < stock::text > words;
	stock::list < stock::text > environment;
	stock::list < char* > argument_list;
	stock::list < char* > environment_list;
	linux_file_facts facts = { };
	bool runnable = linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, program.get ( ), &facts, 0 ) == 0 && ( facts.mode & LINUX_S_IFMT ) == LINUX_S_IFREG && ( facts.mode & 0111u ) != 0;

	if ( runnable ) {

		words.push ( program );
		linux_words_split ( arguments, words );

	} else {

		words.push ( stock::text ( LINUX_OPENER ) );
		words.push ( program );

	}

	if ( linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, words [ 0 ].get ( ), &facts, 0 ) != 0 ) {

		why = stock::text ( stock::writer ( ).add ( "cannot open " ).add ( program ).add ( ": " ).add ( words [ 0 ] ).add ( " is missing" ).get ( ) );

		return false;

	}

	linux_environment_copy ( environment );

	for ( stock::text& word : words )
		argument_list.push ( word.letters ? word.letters : const_cast < char* > ( "" ) );

	for ( stock::text& entry : environment )
		environment_list.push ( entry.letters );

	argument_list.push ( nullptr );
	environment_list.push ( nullptr );

	int64_t child = linux_call ( LINUX_CALL_CLONE, LINUX_SIGCHLD, 0, 0, 0, 0 );

	if ( child == 0 ) {

		int64_t grandchild = linux_call ( LINUX_CALL_CLONE, LINUX_SIGCHLD, 0, 0, 0, 0 );

		if ( grandchild == 0 ) {

			linux_call ( LINUX_CALL_SETSID );
			linux_call ( LINUX_CALL_EXECVE, argument_list [ 0 ], argument_list.data ( ), environment_list.data ( ) );
			linux_call ( LINUX_CALL_EXIT, 127 );

		}

		linux_call ( LINUX_CALL_EXIT, grandchild < 0 ? 1 : 0 );

	}

	int32_t status = 0;

	if ( child < 0 || linux_call ( LINUX_CALL_WAIT4, child, &status, 0, nullptr ) < 0 || status != 0 ) {

		why = stock::text ( stock::writer ( ).add ( "cannot open " ).add ( program ).get ( ) );

		return false;

	}

	return true;

}

#endif