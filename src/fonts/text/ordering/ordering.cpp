#include "fonts/text/ordering/ordering.h"
#include "fonts/file/face/face.h"

constinit const fonts::order_rules fonts::ordering_known [ ORDERING_KNOWN ] = {

	{ .script = tag ( "deva" ), .newer = tag ( "dev2" ), .halant = 0x094Du, .ra = 0x0930u, .repha = letter_place::BEFORE_POST, .right = letter_place::AFTER_BELOW },
	{ .script = tag ( "beng" ), .newer = tag ( "bng2" ), .halant = 0x09CDu, .ra = 0x09B0u, .repha = letter_place::AFTER_BELOW },
	{ .script = tag ( "guru" ), .newer = tag ( "gur2" ), .halant = 0x0A4Du, .ra = 0x0A30u, .repha = letter_place::BEFORE_BELOW, .top = letter_place::AFTER_POST, .bottom = letter_place::AFTER_POST },
	{ .script = tag ( "gujr" ), .newer = tag ( "gjr2" ), .halant = 0x0ACDu, .ra = 0x0AB0u, .repha = letter_place::BEFORE_POST, .bottom = letter_place::AFTER_POST },
	{ .script = tag ( "orya" ), .newer = tag ( "ory2" ), .halant = 0x0B4Du, .ra = 0x0B30u, .repha = letter_place::AFTER_MAIN, .top = letter_place::AFTER_MAIN },
	{ .script = tag ( "taml" ), .newer = tag ( "tml2" ), .halant = 0x0BCDu, .ra = 0x0BB0u, .bottom = letter_place::AFTER_POST, .signs_near = true },
	{ .script = tag ( "telu" ), .newer = tag ( "tel2" ), .halant = 0x0C4Du, .ra = 0x0C30u, .top = letter_place::BEFORE_BELOW, .bottom = letter_place::BEFORE_BELOW, .right = letter_place::BEFORE_BELOW, .late_first = 0x0C43u, .late_last = 0x0C44u, .below_first = false, .repha_joined = true },
	{ .script = tag ( "knda" ), .newer = tag ( "knd2" ), .halant = 0x0CCDu, .ra = 0x0CB0u, .top = letter_place::BEFORE_BELOW, .bottom = letter_place::BEFORE_BELOW, .right = letter_place::BEFORE_BELOW, .late_first = 0x0CC3u, .late_last = 0x0CD6u, .below_first = false },
	{ .script = tag ( "mlym" ), .newer = tag ( "mlm2" ), .halant = 0x0D4Du, .ra = 0x0D30u, .repha = letter_place::AFTER_MAIN, .bottom = letter_place::AFTER_POST, .signs_near = true }

};

const fonts::order_rules* fonts::ordering_rules ( uint32_t script ) {

	for ( const order_rules& one : ordering_known )
		if ( one.script == script )
			return &one;

	return nullptr;

}

uint32_t fonts::ordering_newer ( uint32_t script ) {

	const order_rules* rules = ordering_rules ( script );

	if ( rules )
		return rules->newer;

	return script == tag ( "mymr" ) ? tag ( "mym2" ) : script;

}

fonts::order_way fonts::ordering_way ( uint32_t script ) {

	const uint32_t stacked [ ] = {

		tag ( "khmr" ), tag ( "mymr" ), tag ( "sinh" ), tag ( "tibt" ), tag ( "java" ), tag ( "bali" ), tag ( "sund" ), tag ( "bugi" ),
		tag ( "cham" ), tag ( "lana" ), tag ( "cakm" ), tag ( "mtei" ), tag ( "newa" ), tag ( "tirh" ), tag ( "gran" ), tag ( "sidd" )

	};

	if ( ordering_rules ( script ) )
		return order_way::INDIAN;

	for ( uint32_t one : stacked )
		if ( one == script )
			return order_way::STACKED;

	return script == tag ( "thai" ) || script == tag ( "lao " ) ? order_way::THAI : order_way::NONE;

}