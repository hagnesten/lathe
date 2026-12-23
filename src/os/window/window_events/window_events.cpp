#include "os/window/window_events/window_events.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

constinit os::event_state os::events_now;

os::event_moment::event_moment ( int64_t time ) {

	events_now.heard = time;

}

os::event_moment::~event_moment ( ) {

	events_now.heard = 0;

}

int64_t os::event_time ( event_clock& of, uint32_t milliseconds, int64_t now ) {

	int64_t told = static_cast < int64_t > ( milliseconds ) * 1000000ll;
	int64_t apart = now - told;

	if ( !of.known || apart < of.least || apart > of.least + EVENT_CLOCK_SLACK )
		of.least = apart;

	of.known = true;

	return told + of.least;

}

void os::events_begin ( ) {

	if ( events_now.queue )
		return;

	events_now.queue = stock::construct < event_queue > ( stock::allocate ( sizeof ( event_queue ), stock::memory_tag::WINDOW ) );

}

void os::events_end ( ) {

	if ( !events_now.queue )
		return;

	stock::destruct ( events_now.queue );
	stock::release ( events_now.queue );
	events_now.queue = nullptr;

}

void os::events_settle ( ) {

	event_queue* queue = events_now.queue;

	if ( !queue || queue->read_at < queue->events.count ( ) )
		return;

	queue->events.clear ( );
	queue->texts.clear ( );
	queue->read_at = 0;

}

void os::events_forget ( const window* from ) {

	event_queue* queue = events_now.queue;

	if ( !queue )
		return;

	int32_t kept = queue->read_at;

	for ( int32_t at = queue->read_at; at < queue->events.count ( ); at++ )
		if ( queue->events [ at ].from != from )
			queue->events [ kept++ ] = queue->events [ at ];

	queue->events.cut ( kept );

}

int32_t os::events_waiting ( ) {

	event_queue* queue = events_now.queue;

	return queue ? queue->events.count ( ) - queue->read_at : 0;

}

os::event os::event_make ( window* from, event_kind kind ) {

	event made;

	made.kind = kind;
	made.from = from;
	made.time = events_now.heard > 0 ? events_now.heard : clock_now ( );

	return made;

}

void os::event_push ( const event& made ) {

	if ( events_now.queue )
		events_now.queue->events.push ( made );

}

os::event* os::event_last ( ) {

	event_queue* queue = events_now.queue;

	if ( !queue || queue->events.count ( ) <= queue->read_at )
		return nullptr;

	return &queue->events.back ( );

}

void os::event_keep ( event& into, const char* letters, int32_t amount ) {

	event_queue* queue = events_now.queue;

	if ( !queue )
		return;

	if ( into.count == 0 )
		into.text_from = queue->texts.count ( );

	queue->texts.add ( letters, amount );
	queue->texts.push ( 0 );
	into.text_size += amount + 1;
	into.count++;

}

bool os::event_next ( event& out ) {

	event_queue* queue = events_now.queue;

	if ( !queue || queue->read_at >= queue->events.count ( ) )
		return false;

	out = queue->events [ queue->read_at++ ];

	return true;

}

const char* os::event_text ( const event& of ) {

	event_queue* queue = events_now.queue;

	if ( !queue || of.count <= 0 || of.text_from < 0 || of.text_from + of.text_size > queue->texts.count ( ) )
		return "";

	return queue->texts.data ( ) + of.text_from;

}

void os::event_texts ( const event& of, stock::list < stock::text >& out ) {

	const char* letters = event_text ( of );
	int32_t at = 0;

	out.clear ( );

	for ( int32_t i = 0; i < of.count && at < of.text_size; i++ ) {

		int32_t size = stock::length ( letters + at );

		out.push ( stock::text ( letters + at, size ) );
		at += size + 1;

	}

}

const char* os::event_kind_name ( event_kind kind ) {

	const char* names [ static_cast < int32_t > ( event_kind::COUNT ) ] = { "none", "close requested", "resized", "moved", "focus gained", "focus lost", "minimized", "maximized", "restored", "dpi changed", "monitors changed", "monitor changed","key down", "key up", "text", "composition started", "composition updated", "composition committed", "composition ended", "mouse moved", "mouse motion", "mouse down", "mouse up", "mouse wheel", "mouse entered", "mouse left", "files dropped", "appearance changed", "clipboard changed", "contact down", "contact moved", "contact up", "contact canceled" };

	if ( kind < event_kind::NONE || kind >= event_kind::COUNT )
		return "none";

	return names [ static_cast < int32_t > ( kind ) ];

}