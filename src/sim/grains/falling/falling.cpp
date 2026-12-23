#include "sim/grains/falling/falling.h"
#include "jobs/loops/loops.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

sim::falling_rules sim::falling_compile ( const grain_kit& kit, float cells_a_meter, float gravity, float rate ) {

	falling_rules made;
	float cells_a_step = cells_a_meter / rate;

	made.pull = static_cast < uint32_t > ( stock::clamp ( gravity * cells_a_step / rate * 4096.0f, 0.0f, 65536.0f ) );

	for ( const grain_kind& from : kit.kinds ) {

		falling_kind one;
		float steps = from.life_most * rate;

		one.form = from.form;
		one.becomes = static_cast < uint8_t > ( stock::max ( kinds_find ( kit, from.becomes ), KINDS_AIR ) );
		one.rises = from.weight < KINDS_AIR_WEIGHT;
		one.weight = from.weight;
		one.flow = static_cast < uint32_t > ( stock::clamp ( from.flow * cells_a_step * 256.0f, 0.0f, FALLING_REACH_MOST * 256.0f ) );
		one.slip = static_cast < uint32_t > ( from.slip * 256.0f );

		if ( steps > 0.0f ) {

			float every = stock::ceil ( steps / 255.0f );
			uint32_t most = static_cast < uint32_t > ( stock::max ( stock::round ( steps / every ), 1.0f ) );

			one.life_every = static_cast < uint32_t > ( every );
			one.life_least = static_cast < uint32_t > ( stock::max ( stock::round ( from.life_least * rate / every ), 1.0f ) );
			one.life_spread = most - one.life_least + 1;

		}

		one.meeting_first = made.meetings.count ( );

		for ( const grain_meeting& meeting : kit.meetings ) {

			falling_meeting met;

			if ( meeting.one != from.name )
				continue;

			met.other = static_cast < uint8_t > ( kinds_find ( kit, meeting.other ) );
			met.becomes = static_cast < uint8_t > ( kinds_find ( kit, meeting.one_becomes ) );
			met.other_becomes = static_cast < uint8_t > ( kinds_find ( kit, meeting.other_becomes ) );
			met.chance = meeting.time * rate <= 1.0f ? 0xFFFFFFFFu : static_cast < uint32_t > ( 4294967295.0 / ( static_cast < double > ( meeting.time ) * rate ) );
			made.meetings.push ( met );

		}

		one.meeting_count = made.meetings.count ( ) - one.meeting_first;
		one.color_count = static_cast < uint32_t > ( stock::max ( from.colors.count ( ), 1 ) );

		for ( int32_t i = 0; i < from.colors.count ( ); i++ )
			one.colors [ i ] = 0xFF000000u | ( from.colors [ i ] & 0xFFu ) << 16 | ( from.colors [ i ] & 0xFF00u ) | from.colors [ i ] >> 16;

		made.kinds [ made.kind_count++ ] = one;

	}

	return made;

}

int64_t sim::falling_bytes ( int32_t width, int32_t height ) {

	int64_t chunks = static_cast < int64_t > ( ( width + FALLING_CHUNK - 1 ) / FALLING_CHUNK ) * ( ( height + FALLING_CHUNK - 1 ) / FALLING_CHUNK );

	return FALLING_HEAD + chunks * FALLING_RECT + static_cast < int64_t > ( width ) * height * 4;

}

void sim::falling_clear ( uint8_t* bytes, int32_t width, int32_t height ) {

	const int32_t head [ 4 ] = { width, height, 0, 0 };

	stock::bytes_zero ( bytes, falling_bytes ( width, height ) );
	stock::bytes_copy ( bytes, head, FALLING_HEAD );

}

bool sim::falling_open ( uint8_t* bytes, int64_t size, falling_field& out ) {

	int32_t head [ 4 ] = { };

	out = falling_field ( );

	if ( !bytes || size < FALLING_HEAD )
		return false;

	stock::bytes_copy ( head, bytes, FALLING_HEAD );

	if ( head [ 0 ] < 1 || head [ 1 ] < 1 || head [ 0 ] > FALLING_SIDE_MOST || head [ 1 ] > FALLING_SIDE_MOST || size != falling_bytes ( head [ 0 ], head [ 1 ] ) )
		return false;

	out.width = head [ 0 ];
	out.height = head [ 1 ];
	out.step = static_cast < uint32_t > ( head [ 2 ] );
	out.history = static_cast < uint32_t > ( head [ 3 ] );
	out.across = ( out.width + FALLING_CHUNK - 1 ) / FALLING_CHUNK;
	out.up = ( out.height + FALLING_CHUNK - 1 ) / FALLING_CHUNK;
	out.rects = bytes + FALLING_HEAD;
	out.cells = reinterpret_cast < uint32_t* > ( out.rects + out.across * out.up * FALLING_RECT );

	return true;

}

void sim::falling_note ( uint8_t* bytes, uint32_t step, uint32_t history ) {

	const uint32_t counts [ 2 ] = { step, history };

	stock::bytes_copy ( bytes + 8, counts, 8 );

}

uint32_t sim::falling_random ( uint32_t step, int32_t x, int32_t y ) {

	uint32_t mixed = static_cast < uint32_t > ( x ) * 0x9E3779B1u ^ static_cast < uint32_t > ( y ) * 0x85EBCA77u ^ step * 0xC2B2AE3Du;

	mixed ^= mixed >> 15;
	mixed *= 0x2C1B3C6Du;
	mixed ^= mixed >> 12;
	mixed *= 0x297A2D39u;

	return mixed ^ mixed >> 15;

}

uint32_t sim::falling_fresh ( const falling_rules& rules, uint32_t kind, uint32_t random ) {

	const falling_kind& one = rules.kinds [ static_cast < int32_t > ( kind ) ];
	uint32_t made = kind | ( random & 0xFFFFu ) % one.color_count << FALLING_TINT_SHIFT;

	if ( kind == KINDS_AIR )
		return KINDS_AIR;

	if ( random >> 31 )
		made |= FALLING_RIGHT;

	if ( one.life_every > 0 )
		made |= ( one.life_least + ( random >> 16 & 0x7FFFu ) % one.life_spread ) * FALLING_LIFE_ONE;

	return made;

}

void sim::falling_wake ( const falling_field& field, int32_t x, int32_t y ) {

	for ( int32_t cy = stock::max ( y - 1, 0 ); cy <= stock::min ( y + 1, field.height - 1 ); cy++ ) {

		for ( int32_t cx = stock::max ( x - 1, 0 ); cx <= stock::min ( x + 1, field.width - 1 ); cx++ ) {

			uint8_t* rect = field.rects + ( cy / FALLING_CHUNK * field.across + cx / FALLING_CHUNK ) * FALLING_RECT;
			uint8_t in_x = static_cast < uint8_t > ( cx % FALLING_CHUNK );
			uint8_t in_y = static_cast < uint8_t > ( cy % FALLING_CHUNK );
			bool empty = rect [ 2 ] == 0;

			rect [ 0 ] = empty ? in_x : stock::min ( rect [ 0 ], in_x );
			rect [ 1 ] = empty ? in_y : stock::min ( rect [ 1 ], in_y );
			rect [ 2 ] = stock::max ( rect [ 2 ], static_cast < uint8_t > ( in_x + 1 ) );
			rect [ 3 ] = stock::max ( rect [ 3 ], static_cast < uint8_t > ( in_y + 1 ) );

		}

	}

}

bool sim::falling_fill ( uint8_t* bytes, int64_t size, const falling_rules& rules, const stock::list < uint8_t >& kinds ) {

	falling_field field;

	if ( !falling_open ( bytes, size, field ) || kinds.count ( ) != field.width * field.height )
		return false;

	for ( int32_t up = 0; up < field.up; up++ ) {

		for ( int32_t across = 0; across < field.across; across++ ) {

			uint8_t* rect = field.rects + ( up * field.across + across ) * FALLING_RECT;
			int32_t wide = stock::min ( field.width - across * FALLING_CHUNK, FALLING_CHUNK );
			int32_t high = stock::min ( field.height - up * FALLING_CHUNK, FALLING_CHUNK );
			bool holds = false;

			for ( int32_t y = up * FALLING_CHUNK; y < up * FALLING_CHUNK + high; y++ ) {

				for ( int32_t x = across * FALLING_CHUNK; x < across * FALLING_CHUNK + wide; x++ ) {

					uint32_t kind = kinds [ y * field.width + x ];

					if ( kind >= static_cast < uint32_t > ( rules.kind_count ) )
						kind = KINDS_AIR;

					field.cells [ y * field.width + x ] = falling_fresh ( rules, kind, falling_random ( 0, x, y ) );
					holds = holds || kind != KINDS_AIR;

				}

			}

			rect [ 0 ] = 0;
			rect [ 1 ] = 0;
			rect [ 2 ] = static_cast < uint8_t > ( holds ? wide : 0 );
			rect [ 3 ] = static_cast < uint8_t > ( holds ? high : 0 );

		}

	}

	falling_note ( bytes, 0, static_cast < uint32_t > ( stock::hash_bytes ( kinds.data ( ), kinds.count ( ) ) ) );

	return true;

}

int32_t sim::falling_paint ( uint8_t* bytes, int64_t size, const falling_rules& rules, float x, float y, float radius, uint32_t kind, bool over ) {

	falling_field field;
	int32_t painted = 0;

	if ( !falling_open ( bytes, size, field ) || kind >= static_cast < uint32_t > ( rules.kind_count ) )
		return 0;

	uint32_t history = field.history ^ kind;

	int32_t low_x = stock::max ( stock::floor_to_int32 ( stock::max ( x - radius, 0.0f ) ), 0 );
	int32_t low_y = stock::max ( stock::floor_to_int32 ( stock::max ( y - radius, 0.0f ) ), 0 );
	int32_t high_x = stock::floor_to_int32 ( stock::min ( x + radius, static_cast < float > ( field.width - 1 ) ) );
	int32_t high_y = stock::floor_to_int32 ( stock::min ( y + radius, static_cast < float > ( field.height - 1 ) ) );

	for ( int32_t cy = low_y; cy <= high_y; cy++ ) {

		for ( int32_t cx = low_x; cx <= high_x; cx++ ) {

			float dx = static_cast < float > ( cx ) + 0.5f - x;
			float dy = static_cast < float > ( cy ) + 0.5f - y;
			uint32_t& cell = field.cells [ cy * field.width + cx ];
			uint32_t old = cell & FALLING_KIND;

			if ( dx * dx + dy * dy > radius * radius || old == kind || ( !over && kind != KINDS_AIR && old != KINDS_AIR ) )
				continue;

			history = falling_random ( history, cx, cy );
			cell = falling_fresh ( rules, kind, history );
			falling_wake ( field, cx, cy );
			painted++;

		}

	}

	if ( painted > 0 )
		falling_note ( bytes, field.step, history );

	return painted;

}

bool sim::falling_step ( uint8_t* bytes, int64_t size, const falling_rules& rules, jobs::pool* on ) {

	falling_work work;
	stock::list < uint8_t > marks;
	stock::list < int32_t > waiting;

	if ( !falling_open ( bytes, size, work.field ) )
		return false;

	marks.fill ( work.field.across * work.field.up * FALLING_BESIDE * FALLING_RECT, 0 );
	work.rules = &rules;
	work.marks = marks.data ( );
	work.stamp = work.field.step & 1u ? FALLING_STAMP : 0u;

	for ( uint32_t turn = 0; turn < 4; turn++ ) {

		int32_t phase = static_cast < int32_t > ( turn ^ ( work.field.step >> 1 & 3u ) );

		waiting.clear ( );

		for ( int32_t up = phase >> 1; up < work.field.up; up += 2 )
			for ( int32_t across = phase & 1; across < work.field.across; across += 2 )
				if ( work.field.rects [ ( up * work.field.across + across ) * FALLING_RECT + 2 ] > 0 )
					waiting.push ( up * work.field.across + across );

		auto run = [ & ] ( const jobs::piece& part ) {

			for ( int64_t i = part.begin; i < part.end; i++ )
				falling_chunk_run ( work, waiting [ static_cast < int32_t > ( i ) ] % work.field.across, waiting [ static_cast < int32_t > ( i ) ] / work.field.across );

		};

		if ( on )
			jobs::parallel_for ( *on, waiting.count ( ), 1, run );
		else
			run ( jobs::piece { 0, 0, waiting.count ( ) } );

	}

	bool awake = falling_settle ( work );

	falling_note ( bytes, work.field.step + 1, awake ? falling_random ( work.field.history, 0, 0 ) : work.field.history );

	return awake;

}

bool sim::falling_settle ( const falling_work& work ) {

	int32_t chunks = work.field.across * work.field.up;
	bool awake = false;

	for ( int32_t i = 0; i < chunks; i++ ) {

		uint8_t kept [ FALLING_RECT ] = { FALLING_CHUNK, FALLING_CHUNK, 0, 0 };

		for ( int32_t from = 0; from < FALLING_BESIDE; from++ ) {

			const uint8_t* rect = work.marks + ( i * FALLING_BESIDE + from ) * FALLING_RECT;

			if ( rect [ 2 ] == 0 )
				continue;

			kept [ 0 ] = stock::min ( kept [ 0 ], rect [ 0 ] );
			kept [ 1 ] = stock::min ( kept [ 1 ], rect [ 1 ] );
			kept [ 2 ] = stock::max ( kept [ 2 ], rect [ 2 ] );
			kept [ 3 ] = stock::max ( kept [ 3 ], rect [ 3 ] );

		}

		if ( kept [ 2 ] == 0 )
			stock::bytes_zero ( kept, FALLING_RECT );
		else
			awake = true;

		stock::bytes_copy ( work.field.rects + i * FALLING_RECT, kept, FALLING_RECT );

	}

	return awake;

}

void sim::falling_chunk_run ( const falling_work& work, int32_t across, int32_t up ) {

	const falling_field& field = work.field;
	const uint8_t* rect = field.rects + ( up * field.across + across ) * FALLING_RECT;
	falling_chunk chunk;

	chunk.work = &work;
	chunk.x = across * FALLING_CHUNK;
	chunk.y = up * FALLING_CHUNK;

	for ( int32_t y = chunk.y + rect [ 1 ]; y < chunk.y + rect [ 3 ]; y++ ) {

		bool backward = ( ( static_cast < uint32_t > ( y ) ^ field.step ) & 1u ) != 0;

		for ( int32_t i = rect [ 0 ]; i < rect [ 2 ]; i++ ) {

			falling_place at;

			at.x = chunk.x + ( backward ? rect [ 0 ] + rect [ 2 ] - 1 - i : i );
			at.y = y;
			at.cell = field.cells [ at.y * field.width + at.x ];

			if ( ( at.cell & FALLING_KIND ) == KINDS_AIR )
				continue;

			const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];

			if ( kind.form == kind_form::SOLID && kind.life_every == 0 && kind.meeting_count == 0 )
				continue;

			if ( ( at.cell & FALLING_STAMP ) == work.stamp ) {

				falling_mark ( chunk, at.x, at.y );

				continue;

			}

			at.cell ^= FALLING_STAMP;
			at.random = falling_random ( field.step, at.x, at.y );
			field.cells [ at.y * field.width + at.x ] = at.cell;

			if ( falling_lives ( chunk, at ) || falling_meets ( chunk, at ) )
				continue;

			if ( kind.form == kind_form::GAS )
				falling_drifts ( chunk, at );
			else if ( kind.form != kind_form::SOLID && !falling_drops ( chunk, at ) && !falling_slides ( chunk, at ) && kind.form == kind_form::LIQUID )
				falling_flows ( chunk, at );

		}

	}

	if ( chunk.high_x > 0 ) {

		uint8_t* mine = work.marks + ( ( up * field.across + across ) * FALLING_BESIDE + FALLING_BESIDE / 2 ) * FALLING_RECT;

		mine [ 0 ] = static_cast < uint8_t > ( chunk.low_x );
		mine [ 1 ] = static_cast < uint8_t > ( chunk.low_y );
		mine [ 2 ] = static_cast < uint8_t > ( chunk.high_x );
		mine [ 3 ] = static_cast < uint8_t > ( chunk.high_y );

	}

}

void sim::falling_mark ( falling_chunk& chunk, int32_t x, int32_t y ) {

	int32_t in_x = x - chunk.x;
	int32_t in_y = y - chunk.y;

	if ( in_x >= 0 && in_y >= 0 && in_x < FALLING_CHUNK && in_y < FALLING_CHUNK ) {

		chunk.low_x = stock::min ( chunk.low_x, stock::max ( in_x - 1, 0 ) );
		chunk.low_y = stock::min ( chunk.low_y, stock::max ( in_y - 1, 0 ) );
		chunk.high_x = stock::max ( chunk.high_x, stock::min ( stock::min ( in_x + 2, FALLING_CHUNK ), chunk.work->field.width - chunk.x ) );
		chunk.high_y = stock::max ( chunk.high_y, stock::min ( stock::min ( in_y + 2, FALLING_CHUNK ), chunk.work->field.height - chunk.y ) );

		if ( in_x > 0 && in_y > 0 && in_x < FALLING_CHUNK - 1 && in_y < FALLING_CHUNK - 1 )
			return;

	}

	for ( int32_t dy = -1; dy <= 1; dy++ )
		for ( int32_t dx = -1; dx <= 1; dx++ )
			falling_mark_beside ( chunk, x + dx, y + dy );

}

void sim::falling_mark_beside ( const falling_chunk& chunk, int32_t x, int32_t y ) {

	const falling_field& field = chunk.work->field;

	if ( x < 0 || y < 0 || x >= field.width || y >= field.height )
		return;

	int32_t across = x / FALLING_CHUNK;
	int32_t up = y / FALLING_CHUNK;
	int32_t from_x = chunk.x / FALLING_CHUNK - across + 1;
	int32_t from_y = chunk.y / FALLING_CHUNK - up + 1;

	if ( from_x == 1 && from_y == 1 )
		return;

	uint8_t* rect = chunk.work->marks + ( ( up * field.across + across ) * FALLING_BESIDE + from_y * 3 + from_x ) * FALLING_RECT;
	uint8_t in_x = static_cast < uint8_t > ( x % FALLING_CHUNK );
	uint8_t in_y = static_cast < uint8_t > ( y % FALLING_CHUNK );
	bool empty = rect [ 2 ] == 0;

	rect [ 0 ] = empty ? in_x : stock::min ( rect [ 0 ], in_x );
	rect [ 1 ] = empty ? in_y : stock::min ( rect [ 1 ], in_y );
	rect [ 2 ] = stock::max ( rect [ 2 ], static_cast < uint8_t > ( in_x + 1 ) );
	rect [ 3 ] = stock::max ( rect [ 3 ], static_cast < uint8_t > ( in_y + 1 ) );

}

bool sim::falling_lives ( falling_chunk& chunk, falling_place& at ) {

	const falling_work& work = *chunk.work;
	const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];

	if ( kind.life_every == 0 )
		return false;

	uint32_t random = falling_random ( ~at.random, at.x, at.y );

	falling_mark ( chunk, at.x, at.y );

	if ( random % kind.life_every == 0 )
		at.cell -= FALLING_LIFE_ONE;

	bool over = ( at.cell & FALLING_LIFE ) == 0;

	if ( over )
		at.cell = falling_fresh ( *work.rules, kind.becomes, random ) | work.stamp;

	work.field.cells [ at.y * work.field.width + at.x ] = at.cell;

	return over;

}

bool sim::falling_meets ( falling_chunk& chunk, const falling_place& at ) {

	const falling_work& work = *chunk.work;
	const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];
	const int32_t beside [ 4 ] [ 2 ] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
	bool waits = false;

	for ( uint32_t i = 0; i < 4 && kind.meeting_count > 0; i++ ) {

		uint32_t side = ( i + at.random ) & 3u;
		int32_t x = at.x + beside [ side ] [ 0 ];
		int32_t y = at.y + beside [ side ] [ 1 ];

		if ( x < 0 || y < 0 || x >= work.field.width || y >= work.field.height )
			continue;

		uint32_t& other = work.field.cells [ y * work.field.width + x ];

		for ( int32_t m = kind.meeting_first; m < kind.meeting_first + kind.meeting_count; m++ ) {

			const falling_meeting& meeting = work.rules->meetings [ m ];
			uint32_t random = falling_random ( at.random + static_cast < uint32_t > ( m ), x, y );

			if ( meeting.other != ( other & FALLING_KIND ) )
				continue;

			waits = true;

			if ( random > meeting.chance )
				continue;

			if ( meeting.becomes != ( at.cell & FALLING_KIND ) )
				work.field.cells [ at.y * work.field.width + at.x ] = falling_fresh ( *work.rules, meeting.becomes, random ) | work.stamp;

			if ( meeting.other_becomes != meeting.other )
				other = falling_fresh ( *work.rules, meeting.other_becomes, falling_random ( random, x, y ) ) | work.stamp;

			falling_mark ( chunk, at.x, at.y );
			falling_mark ( chunk, x, y );

			return true;

		}

	}

	if ( waits )
		falling_mark ( chunk, at.x, at.y );

	return waits && kind.form == kind_form::GAS;

}

bool sim::falling_passes ( const falling_work& work, const falling_kind& kind, int32_t x, int32_t y ) {

	if ( x < 0 || y < 0 || x >= work.field.width || y >= work.field.height )
		return false;

	uint32_t there = work.field.cells [ y * work.field.width + x ] & FALLING_KIND;
	const falling_kind& other = work.rules->kinds [ static_cast < int32_t > ( there ) ];

	return there == KINDS_AIR || ( !kind.rises && ( other.form == kind_form::LIQUID || other.form == kind_form::GAS ) && other.weight < kind.weight );

}

void sim::falling_swap ( falling_chunk& chunk, const falling_place& at, int32_t x, int32_t y, uint32_t cell ) {

	const falling_field& field = chunk.work->field;

	field.cells [ at.y * field.width + at.x ] = field.cells [ y * field.width + x ];
	field.cells [ y * field.width + x ] = cell;
	falling_mark ( chunk, at.x, at.y );
	falling_mark ( chunk, x, y );

}

bool sim::falling_drops ( falling_chunk& chunk, const falling_place& at ) {

	const falling_work& work = *chunk.work;
	const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];

	if ( at.y == 0 || work.rules->pull == 0 )
		return false;

	uint32_t speed = stock::min ( ( at.cell >> FALLING_SPEED_SHIFT ) + ( ( work.rules->pull + ( at.random & 0xFFu ) ) >> 8 ), 255u );
	int32_t steps = static_cast < int32_t > ( stock::max ( ( speed + ( at.random >> 8 & 15u ) ) >> 4, 1u ) );
	uint32_t kept = at.cell & ( FALLING_RIGHT - 1u | FALLING_RIGHT | FALLING_LIFE );
	int32_t y = at.y;

	while ( steps > 0 && y > 0 && ( work.field.cells [ ( y - 1 ) * work.field.width + at.x ] & FALLING_KIND ) == KINDS_AIR ) {

		y--;
		steps--;

	}

	if ( y == at.y && !falling_passes ( work, kind, at.x, y - 1 ) )
		return false;

	if ( y == at.y )
		falling_swap ( chunk, at, at.x, y - 1, kept | stock::min ( speed, 16u ) << FALLING_SPEED_SHIFT );
	else
		falling_swap ( chunk, at, at.x, y, kept | speed << FALLING_SPEED_SHIFT );

	return true;

}

bool sim::falling_slides ( falling_chunk& chunk, const falling_place& at ) {

	const falling_work& work = *chunk.work;
	const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];
	int32_t side = at.random >> 12 & 1u ? 1 : -1;

	if ( work.rules->pull == 0 )
		return false;

	for ( int32_t turn = 0; turn < 2; turn++, side = -side ) {

		if ( !falling_passes ( work, kind, at.x + side, at.y ) || !falling_passes ( work, kind, at.x + side, at.y - 1 ) )
			continue;

		if ( ( at.random >> 16 & 0xFFu ) >= kind.slip ) {

			falling_mark ( chunk, at.x, at.y );

			return true;

		}

		uint32_t kept = at.cell & ( FALLING_RIGHT - 1u | FALLING_LIFE );

		falling_swap ( chunk, at, at.x + side, at.y - 1, kept | ( side > 0 ? FALLING_RIGHT : 0u ) | 16u << FALLING_SPEED_SHIFT );

		return true;

	}

	work.field.cells [ at.y * work.field.width + at.x ] = at.cell & ( FALLING_LIFE_ONE - 1u | FALLING_LIFE );

	return false;

}

void sim::falling_flows ( falling_chunk& chunk, const falling_place& at ) {

	const falling_work& work = *chunk.work;
	const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];
	int32_t reach = static_cast < int32_t > ( stock::clamp ( ( kind.flow + ( at.random >> 16 & 0xFFu ) ) >> 8, 1u, static_cast < uint32_t > ( FALLING_REACH_MOST ) ) );
	int32_t side = at.cell & FALLING_RIGHT ? 1 : -1;
	int32_t clear [ 2 ] = { };
	int32_t drop [ 2 ] = { FALLING_LOOK + 1, FALLING_LOOK + 1 };
	uint32_t kept = at.cell & ( FALLING_RIGHT - 1u | FALLING_LIFE );
	uint32_t calm = at.cell & FALLING_CALM;

	if ( kind.flow == 0 )
		return;

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		int32_t toward = turn == 0 ? side : -side;

		while ( clear [ turn ] < FALLING_LOOK && drop [ turn ] > FALLING_LOOK ) {

			int32_t x = at.x + toward * ( clear [ turn ] + 1 );

			if ( x < 0 || x >= work.field.width || ( work.field.cells [ at.y * work.field.width + x ] & FALLING_KIND ) != KINDS_AIR )
				break;

			clear [ turn ]++;

			if ( falling_passes ( work, kind, x, at.y - 1 ) )
				drop [ turn ] = clear [ turn ];

		}

	}

	bool drops = drop [ 0 ] <= FALLING_LOOK || drop [ 1 ] <= FALLING_LOOK;
	int32_t turn = drops ? ( drop [ 1 ] < drop [ 0 ] ? 1 : 0 ) : ( clear [ 0 ] > 0 ? 0 : 1 );
	int32_t toward = turn == 0 ? side : -side;

	if ( clear [ turn ] == 0 || ( !drops && calm == FALLING_CALM ) )
		return;

	if ( drops )
		calm = 0;
	else if ( ( at.random >> 24 & 63u ) == 0 )
		calm += FALLING_CALM_ONE;

	falling_swap ( chunk, at, at.x + toward * stock::min ( reach, clear [ turn ] ), at.y, kept | calm | ( toward > 0 ? FALLING_RIGHT : 0u ) );

}

void sim::falling_drifts ( falling_chunk& chunk, const falling_place& at ) {

	const falling_work& work = *chunk.work;
	const falling_kind& kind = work.rules->kinds [ static_cast < int32_t > ( at.cell & FALLING_KIND ) ];
	int32_t reach = static_cast < int32_t > ( ( kind.flow + ( at.random & 0xFFu ) ) >> 8 );
	int32_t side = at.random >> 12 & 1u ? 1 : -1;
	int32_t up = kind.rises ? 1 : -1;
	uint32_t kept = at.cell & ( FALLING_RIGHT - 1u | FALLING_RIGHT | FALLING_LIFE );
	uint32_t calm = at.cell & FALLING_CALM;
	bool wanders = ( at.random >> 13 & 3u ) == 0;
	int32_t x = at.x;
	int32_t y = at.y;

	while ( !wanders && y - at.y < reach && at.y - y < reach && falling_passes ( work, kind, at.x, y + up ) )
		y += up;

	for ( int32_t turn = 0; turn < 2 && !wanders && y == at.y && reach > 0; turn++, side = -side ) {

		if ( x != at.x || !falling_passes ( work, kind, at.x + side, at.y ) || !falling_passes ( work, kind, at.x + side, at.y + up ) )
			continue;

		x = at.x + side;
		y = at.y + up;

	}

	if ( x != at.x || y != at.y ) {

		falling_swap ( chunk, at, x, y, kept );

		return;

	}

	if ( calm == FALLING_CALM )
		return;

	while ( x - at.x < reach && at.x - x < reach && falling_passes ( work, kind, x + side, at.y ) )
		x += side;

	if ( ( at.random >> 16 & 7u ) == 0 )
		calm += FALLING_CALM_ONE;

	falling_swap ( chunk, at, x, at.y, kept | calm );

}

int32_t sim::falling_kinds_count ( const falling_field& field, uint32_t kind ) {

	int32_t count = 0;

	for ( int32_t i = 0; i < field.width * field.height; i++ )
		count += ( field.cells [ i ] & FALLING_KIND ) == kind ? 1 : 0;

	return count;

}

int32_t sim::falling_awake ( const falling_field& field ) {

	int32_t count = 0;

	for ( int32_t i = 0; i < field.across * field.up; i++ ) {

		const uint8_t* rect = field.rects + i * FALLING_RECT;

		count += ( rect [ 2 ] - rect [ 0 ] ) * ( rect [ 3 ] - rect [ 1 ] );

	}

	return count;

}

void sim::falling_colors ( const falling_field& field, const falling_rules& rules, stock::list < uint8_t >& rgba ) {

	uint32_t table [ 1 + FALLING_KIND ] [ 1 + FALLING_TINT_MASK ] = { };

	for ( int32_t k = 0; k < rules.kind_count; k++ )
		stock::bytes_copy ( table [ k ], rules.kinds [ k ].colors, sizeof ( table [ k ] ) );

	rgba.resize ( field.width * field.height * 4 );

	for ( int32_t y = 0; y < field.height; y++ ) {

		const uint32_t* from = field.cells + static_cast < int64_t > ( field.height - 1 - y ) * field.width;
		uint32_t* row = reinterpret_cast < uint32_t* > ( rgba.data ( ) ) + static_cast < int64_t > ( y ) * field.width;

		for ( int32_t x = 0; x < field.width; x++ )
			row [ x ] = table [ from [ x ] & FALLING_KIND ] [ from [ x ] >> FALLING_TINT_SHIFT & FALLING_TINT_MASK ];

	}

}