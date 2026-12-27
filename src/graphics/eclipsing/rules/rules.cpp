#include "graphics/eclipsing/rules/rules.h"
#include "stock/strings/text/text.h"

constinit const graphics::cull_row graphics::cull_rows [ static_cast < int32_t > ( cull_rule::COUNT ) ] = {
	{ "card_culling", "Cull on the card", "Let the graphics card leave out what is out of view, too small or behind" },
	{ "shadow_culling", "Cull shadow casters", "Leave out of shadow pictures what throws no shadow into view" },
	{ "lamp_culling", "Cull lamps", "Leave out lamps that reach nothing in view" },
	{ "lamp_fading", "Fade far lamps", "Fade out lamps whose whole reach is a few pixels wide" },
	{ "depth_first", "Draw depth first", "Find what is seen before lighting it, where lamps make that pay" },
	{ "triangle_ledger", "Shade by triangle", "Note which triangle each pixel shows and light it once" },
	{ "shared_materials", "Share materials", "Draw things of many materials with one command" },
	{ "shadow_keeping", "Keep still shadows", "Keep what stands still in shadow pictures and draw only what moves" },
	{ "flakes", "Draw flakes", "Draw models split into flakes part by part, each as finely as it shows" },
	{ "own_rays", "Trace without hardware", "Let bounced light trace its rays in plain shaders on graphics cards that have nothing for it" },
	{ "own_rays_all", "Trace all without hardware", "Let mirrors, creases and traced shadows do so too, which takes longer" },
	{ "card_rays", "Use ray hardware", "Trace with what the graphics card has for it; off traces as if it had nothing, to compare" },
	{ "lamp_crowds", "Trace many lamps", "Let every traced lamp send rays, however many there are, with three rays from each pixel" },
	{ "far_pictures", "Draw far pictures", "Draw far models that ask for it as pictures of themselves, taken from 144 sides when they load" }
};

bool graphics::cull_rules::wants ( cull_rule which ) const {

	return !off [ static_cast < int32_t > ( which ) ];

}

bool graphics::rules_same ( const cull_rules& a, const cull_rules& b ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( cull_rule::COUNT ); i++ )
		if ( a.off [ i ] != b.off [ i ] )
			return false;

	return a.pictures == b.pictures && a.models == b.models;

}

int32_t graphics::rules_find ( const char* name ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( cull_rule::COUNT ); i++ )
		if ( stock::equal ( name, cull_rows [ i ].name ) )
			return i;

	return -1;

}