#include "play/asking/asking.h"
#include "play/session/session.h"
#include "stock/math/scalar/scalar.h"

bool play::asking_hear ( void* given, lathe::web_act act, int32_t& number, const lathe::web_request* request, lathe::web_answer* out ) {

	play_state& state = *static_cast < play_state* > ( given );
	asking_state& of = state.asking;
	os::lock_hold hold ( of.guard );

	if ( act == lathe::web_act::LOOK )
		return out && asking_look ( of, number, *out );

	if ( state.hearing.hushed || of.closed || state.watch.on )
		return false;

	if ( act == lathe::web_act::HEAR )
		return out && asking_next ( of, number, *out );

	if ( act == lathe::web_act::SAY )
		return request && request->size >= 0 && request->size <= ERRANDS_SENT_MOST && net::errands_say ( of.errands, number, request->words, static_cast < const uint8_t* > ( request->body ), static_cast < int32_t > ( request->size ) );

	if ( act == lathe::web_act::END ) {

		net::errands_end ( of.errands, number );

		return true;

	}

	number = request ? asking_begin ( of, *request ) : 0;

	return number != 0;

}

int32_t play::asking_begin ( asking_state& of, const lathe::web_request& request ) {

	net::errand_wish wish;
	const char* wrong = nullptr;

	wish.address = stock::text ( request.address ? request.address : "" );
	wish.asked.method = stock::text ( request.method ? request.method : "GET" );
	wish.pinned = request.trusted != nullptr;
	wish.wait = static_cast < int64_t > ( stock::clamp ( static_cast < double > ( request.seconds ), 0.1, 3600.0 ) * 1e9 );
	wish.most = stock::clamp ( request.most, static_cast < int64_t > ( 0 ), ERRANDS_HELD_MOST );
	wrong = net::exchange_fields ( request.headers, wish.asked.fields );

	if ( !net::exchange_word ( wish.asked.method ) )
		wrong = "the method is no word a server would read";
	else if ( request.size < 0 || request.size > ERRANDS_SENT_MOST || ( request.size > 0 && !request.body ) )
		wrong = "the body is larger than 64 MB";
	else if ( request.trusted && net::certificate_roots ( request.trusted, stock::length ( request.trusted ), wish.roots ) == 0 )
		wrong = "the trusted certificate cannot be read";
	else
		wish.asked.body.add ( static_cast < const uint8_t* > ( request.body ), static_cast < int32_t > ( request.size ) );

	return net::errands_ask ( of.errands, wish, wrong );

}

bool play::asking_look ( asking_state& of, int32_t number, lathe::web_answer& out ) {

	net::errands_tick ( of.errands );

	net::errand* one = net::errands_find ( of.errands, number );

	if ( !one )
		return false;

	os::lock_hold hold ( one->guard );

	out.state = static_cast < lathe::web_state > ( one->state );
	out.status = one->status;
	out.headers = one->headers.get ( );
	out.problem = one->problem.get ( );

	if ( one->body.empty ( ) )
		return true;

	out.body = reinterpret_cast < const char* > ( one->body.data ( ) );
	out.size = one->body.count ( ) - 1;

	return true;

}

bool play::asking_next ( asking_state& of, int32_t number, lathe::web_answer& out ) {

	const net::web_message* heard = net::errands_hear ( of.errands, number );

	if ( !heard )
		return false;

	out.state = lathe::web_state::OPEN;
	out.words = heard->words;
	out.body = reinterpret_cast < const char* > ( heard->bytes.data ( ) );
	out.size = heard->bytes.count ( ) - 1;

	return true;

}