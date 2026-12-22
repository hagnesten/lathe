#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/network/tcp/tcp.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"
#include "net/web/chatter/chatter.h"
#include "net/web/exchange/exchange.h"
#include "net/web/places/places.h"
#include "net/web/secure/secure.h"

#define ERRANDS_AT_ONCE 16
#define ERRANDS_MOST 256
#define ERRANDS_ONWARD_MOST 5
#define ERRANDS_SENT_MOST 67108864ll
#define ERRANDS_HELD_MOST 1073741824ll
#define ERRANDS_HEARD_MOST 4096
#define ERRANDS_CONNECT_WAIT 3000000000ll
#define ERRANDS_TURN 5000000ll
#define ERRANDS_STEP 16384
#define ERRANDS_QUIET 30000000000ll
#define ERRANDS_GOODBYE 1000000000ll
#define ERRANDS_DROP_WAIT 250000000ll

namespace net {

	enum class errand_state : uint8_t {

		NONE,
		WAITING,
		OPEN,
		DONE,
		FAILED

	};

	struct errand_wish {

		stock::text address;
		exchange_wish asked;
		bool pinned = false;
		stock::list < certificate > roots;
		int64_t wait = 30000000000ll;
		int64_t most = 16777216;

	};

	struct errand {

		errand_wish wish;
		int32_t number = 0;
		bool refused = false;
		os::thread thread;
		stock::atomic < int32_t > holders;
		stock::atomic < bool > leaving;
		os::lock guard;
		errand_state state = errand_state::WAITING;
		int32_t status = 0;
		stock::text headers;
		stock::list < uint8_t > body;
		web_message last;
		stock::list < web_message > heard;
		int64_t heard_bytes = 0;
		stock::list < web_message > saying;
		int64_t saying_bytes = 0;
		stock::text problem;

	};

	struct errand_line {

		os::tcp_socket stream;
		bool secured = false;
		secure_client secure;
		stock::list < uint8_t > waiting;
		stock::list < uint8_t > sending;
		stock::list < uint8_t > got;
		bool ended = false;
		bool goodbye = false;
		stock::text problem;

	};

	struct errands {

		stock::list < errand* > all;
		stock::list < errand* > ending;
		int32_t next = 1;

		errands ( ) = default;

		errands ( const errands& ) = delete;

		errands& operator = ( const errands& ) = delete;

		~errands ( );

	};

	int32_t errands_ask ( errands& of, errand_wish& wish, const char* wrong );

	errand* errands_find ( errands& of, int32_t number );

	void errands_tick ( errands& of );

	bool errands_say ( errands& of, int32_t number, bool words, const uint8_t* bytes, int32_t size );

	const web_message* errands_hear ( errands& of, int32_t number );

	void errands_end ( errands& of, int32_t number );

	void errands_drop ( errands& of );

	void errand_release ( errand* of );

	void errand_run ( errand& of );

	void errand_entry ( void* given );

	void errand_answer ( errand& of, const exchange& got, errand_state state );

	void errand_finish ( errand& of, errand_state state, const char* problem );

	bool errand_go ( errand& of, const place& to, const exchange_wish& asked, const stock::text& key, errand_line& line, exchange& into, int64_t until );

	bool errand_connect ( errand& of, const place& to, errand_line& line, int64_t until );

	bool errand_onward ( const exchange& got, place& to, exchange_wish& asked, stock::text& problem );

	void errand_talk ( errand& of, errand_line& line, const exchange& got );

	void line_send ( errand_line& of, const uint8_t* bytes, int32_t size );

	void line_turn ( errand_line& of, int64_t wait );

	void line_wait ( const errand_line& of, bool to_send, int64_t wait );

	void line_lose ( errand_line& of, const char* why );

	void line_close ( errand_line& of );

}