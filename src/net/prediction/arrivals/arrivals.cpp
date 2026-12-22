#include "net/prediction/arrivals/arrivals.h"
#include "stock/math/exponential/exponential.h"

void net::arrivals_take ( arrivals& of, int32_t gap, double step ) {

	double left = stock::exp2 ( -gap * step / ARRIVALS_HALF );

	for ( double& share : of.shares )
		share *= left;

	of.shares [ gap < ARRIVALS_GAPS ? gap : ARRIVALS_GAPS - 1 ] += 1.0;
	of.total = of.total * left + 1.0;

}

int32_t net::arrivals_cover ( const arrivals& of ) {

	double longer = 0.0;
	int32_t gap = ARRIVALS_GAPS - 1;

	while ( gap > 0 && longer + of.shares [ gap ] <= of.total * ARRIVALS_MISSED ) {

		longer += of.shares [ gap ];
		gap--;

	}

	return gap;

}