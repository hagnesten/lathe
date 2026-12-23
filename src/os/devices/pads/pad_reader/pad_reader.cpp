#include "os/devices/pads/pad_reader/pad_reader.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"

bool os::pads_reading_start ( pad_reader& of ) {

	if ( of.runner.started ( ) )
		return true;

	if ( !pads_start ( of.hub ) )
		return false;

	thread_settings how;

	how.name = "pads";
	how.priority = thread_priority::HIGHEST;
	of.ending.reset ( );

	return of.runner.start ( pads_reading_run, &of, how );

}

void os::pads_reading_stop ( pad_reader& of ) {

	of.ending.set ( );

	if ( of.runner.started ( ) )
		of.runner.join ( );

	pads_stop ( of.hub );

}

void os::pads_reading_run ( void* given ) {

	pad_reader& of = *static_cast < pad_reader* > ( given );

	while ( !of.ending.is_set ( ) ) {

		pads_reading_poll ( of, clock_now ( ) );

		if ( pads_connected ( of.hub ) > 0 )
			clock_rest ( PAD_READER_PAUSE );
		else
			of.ending.wait ( PAD_READER_IDLE );

	}

}

void os::pads_reading_poll ( pad_reader& of, int64_t now ) {

	pads_poll ( of.hub, now );
	pads_reading_grant ( of, now );

	if ( of.hub.reports.empty ( ) )
		return;

	lock_hold held ( of.guard );

	for ( const pad_report& one : of.hub.reports ) {

		of.waiting.latest [ one.seat ] = one;
		of.waiting.reports.push ( one );

	}

	int32_t over = of.waiting.reports.count ( ) - PAD_READER_MOST;

	if ( over <= 0 )
		return;

	for ( int32_t i = 0; i < PAD_READER_MOST; i++ )
		of.waiting.reports [ i ] = of.waiting.reports [ i + over ];

	of.waiting.reports.cut ( PAD_READER_MOST );

}

void os::pads_reading_take ( pad_reader& of, pad_readings& out ) {

	lock_hold held ( of.guard );

	out.reports.clear ( );
	stock::swap ( out.reports, of.waiting.reports );

	for ( int32_t i = 0; i < PAD_HUB_SEATS; i++ )
		out.latest [ i ] = of.waiting.latest [ i ];

}

void os::pads_reading_shake ( pad_reader& of, int32_t seat, float low, float high, int64_t lasting ) {

	lock_hold held ( of.guard );

	pad_wish& wish = of.wishes [ seat ];

	wish.low = low;
	wish.high = high;
	wish.lasting = lasting;
	wish.asked = true;

}

void os::pads_reading_dress ( pad_reader& of, int32_t seat, const pad_dress& dress ) {

	lock_hold held ( of.guard );

	of.wishes [ seat ].dress = dress;
	of.wishes [ seat ].dressed = true;

}

void os::pads_reading_grant ( pad_reader& of, int64_t now ) {

	pad_wish wishes [ PAD_HUB_SEATS ];

	{

		lock_hold held ( of.guard );

		for ( int32_t i = 0; i < PAD_HUB_SEATS; i++ ) {

			if ( of.wishes [ i ].dressed )
				of.wishes [ i ].dressed_at = now;

			wishes [ i ] = of.wishes [ i ];
			of.wishes [ i ].asked = false;
			of.wishes [ i ].dressed = false;

		}

	}

	for ( int32_t i = 0; i < PAD_HUB_SEATS; i++ ) {

		if ( wishes [ i ].asked )
			pads_rumble ( of.hub, i, wishes [ i ].low, wishes [ i ].high, wishes [ i ].lasting, now );

		if ( wishes [ i ].dressed )
			pads_dress ( of.hub, i, wishes [ i ].dress );
		else if ( now - wishes [ i ].dressed_at >= PAD_READER_KEPT )
			pads_let_go ( of.hub, i );

	}

}