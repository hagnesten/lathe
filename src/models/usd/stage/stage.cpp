#include "models/usd/stage/stage.h"
#include "models/gathering/gathering.h"
#include "models/usd/crate/crate.h"
#include "models/usd/written/written.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::stage_work ( stage& made, int64_t amount, stock::text& why ) {

	made.work += amount;

	if ( made.work <= STAGE_WORK_MOST )
		return true;

	why = stock::text ( "the file repeats its parts more times than Lathe takes" );

	return false;

}

bool models::stage_place ( const stock::text& holder, const stock::text& asset, stock::text& out ) {

	if ( asset.empty ( ) || stock::path_is_absolute ( asset ) )
		return false;

	out = stock::path_normalize ( stock::path_join ( stock::path_parent ( holder ), asset ) );

	return !out.empty ( ) && !out.starts ( ".." );

}

bool models::stage_outside ( const stock::text& holder, const stock::text& asset, stock::text& why ) {

	why = stock::writer ( ).add ( holder ).add ( " is made of " ).add ( asset ).add ( ", which is outside the folder it is in: bring both in from one folder" ).take ( );

	return false;

}

bool models::stage_is_layer ( const stock::text& place ) {

	stock::text ending = stock::path_extension ( place );

	return stock::equal_folded ( ending.get ( ), "usd" ) || stock::equal_folded ( ending.get ( ), "usda" ) || stock::equal_folded ( ending.get ( ), "usdc" );

}

bool models::stage_layer_read ( stage& made, stock::list < uint8_t >& bytes, const stock::text& place, int32_t& out, stock::text& why ) {

	usd_layer layer;

	layer.place = place;
	layer.bytes = stock::move ( bytes );

	bool crate = crate_is ( layer.bytes.data ( ), layer.bytes.count ( ) );

	if ( made.layers.count ( ) >= STAGE_LAYERS_MOST ) {

		why = stock::text ( "the file is made of more files than Lathe takes" );

		return false;

	}

	if ( !( crate ? crate_read ( layer, why ) : written_read ( layer, why ) ) ) {

		if ( !made.layers.empty ( ) )
			why = stock::writer ( ).add ( place ).add ( ": " ).add ( why ).take ( );

		return false;

	}

	if ( !crate )
		layer.bytes.clear ( );

	out = made.layers.count ( );
	made.layer_of.set ( place, out );
	made.layers.push ( stock::move ( layer ) );

	return true;

}

bool models::stage_layer ( stage& made, const stock::text& place, const stock::text& holder, int32_t& out, stock::text& why ) {

	const int32_t* known = made.layer_of.find ( place );
	stock::list < uint8_t > bytes;

	if ( known ) {

		out = *known;

		return true;

	}

	if ( !made.boxed && made.files.find ( place ) < 0 )
		made.files.push ( place );

	if ( made.boxed ? package_file ( made.packed, place, bytes ) : gather_file ( stock::path_join ( made.folder, place ), bytes ) )
		return stage_layer_read ( made, bytes, place, out, why );

	why = stock::writer ( ).add ( "cannot read " ).add ( place ).add ( ", which " ).add ( holder ).add ( " is made of" ).take ( );

	return false;

}

double models::stage_rate ( const stage& made, int32_t layer ) {

	const usd_layer& held = made.layers [ layer ];
	const usd_spec* top = usd_spec_at ( held, stock::text ( "/" ) );
	const char* names [ 2 ] = { "timeCodesPerSecond", "framesPerSecond" };
	usd_value value;

	for ( const char* name : names ) {

		const usd_field* field = top ? usd_field_of ( held, *top, name ) : nullptr;

		if ( field && usd_value_of ( held, *field, value ) && value.numbers.count ( ) == 1 && value.numbers [ 0 ] > 0.0 && value.numbers [ 0 ] < STAGE_RATE_MOST )
			return value.numbers [ 0 ];

	}

	return STAGE_RATE;

}

bool models::stage_stack_fill ( stage& made, int32_t layer, const stage_level& shift, int32_t depth, stage_stack& out, stock::text& why ) {

	stock::text holder = made.layers [ layer ].place;
	usd_value names;
	usd_value shifts;
	stage_level self = shift;

	for ( const stage_level& one : out.levels )
		if ( one.layer == layer )
			return true;

	self.layer = layer;
	out.levels.push ( self );

	const usd_spec* top = usd_spec_at ( made.layers [ layer ], stock::text ( "/" ) );
	const usd_field* field = top ? usd_field_of ( made.layers [ layer ], *top, "subLayers" ) : nullptr;
	const usd_field* moved = top ? usd_field_of ( made.layers [ layer ], *top, "subLayerOffsets" ) : nullptr;

	if ( !field || depth > STAGE_ARCS_MOST || !usd_value_of ( made.layers [ layer ], *field, names ) )
		return true;

	if ( moved )
		usd_value_of ( made.layers [ layer ], *moved, shifts );

	for ( int32_t i = 0; i < names.words.count ( ); i++ ) {

		stock::text place;
		int32_t found = -1;
		stage_level inner = self;

		if ( !stage_place ( holder, names.words [ i ], place ) )
			return stage_outside ( holder, names.words [ i ], why );

		if ( !stage_is_layer ( place ) )
			continue;

		if ( !stage_layer ( made, place, holder, found, why ) )
			return false;

		if ( i * 2 + 1 < shifts.numbers.count ( ) ) {

			inner.offset += self.scale * shifts.numbers [ i * 2 ];
			inner.scale *= shifts.numbers [ i * 2 + 1 ];

		}

		inner.scale *= stage_rate ( made, layer ) / stage_rate ( made, found );

		if ( !stage_stack_fill ( made, found, inner, depth + 1, out, why ) )
			return false;

	}

	return true;

}

bool models::stage_stack_of ( stage& made, int32_t layer, int32_t& out, stock::text& why ) {

	const int32_t* known = made.stack_of.find ( made.layers [ layer ].place );
	stage_stack filled;

	if ( known ) {

		out = *known;

		return true;

	}

	if ( !stage_stack_fill ( made, layer, stage_level ( ), 0, filled, why ) )
		return false;

	out = made.stacks.count ( );
	made.stack_of.set ( made.layers [ layer ].place, out );
	made.stacks.push ( stock::move ( filled ) );

	return true;

}

bool models::stage_holds ( const stage& made, const stage_site& site ) {

	for ( const stage_level& level : made.stacks [ site.stack ].levels )
		if ( usd_spec_at ( made.layers [ level.layer ], site.path ) )
			return true;

	return false;

}

stock::text models::stage_property ( const stage_site& site, const stock::text& name ) {

	return name.empty ( ) ? site.path : stock::writer ( ).add ( site.path ).add ( "." ).add ( name ).take ( );

}

stock::text models::stage_mapped ( const stage_site& site, const stock::text& path ) {

	int32_t head = site.from == "/" ? 0 : site.from.size ( );

	if ( !path.starts ( site.from.get ( ) ) || ( head > 0 && path.size ( ) > head && path [ head ] != '/' && path [ head ] != '.' ) )
		return stock::text ( );

	if ( path.size ( ) == head )
		return site.to;

	stock::text rest = path.part ( head, path.size ( ) - head );

	return site.to == "/" ? rest : stock::writer ( ).add ( site.to ).add ( rest ).take ( );

}

void models::stage_arcs ( const stage& made, const stage_site& site, const char* field, stock::list < stage_arc >& out ) {

	const stage_stack& stack = made.stacks [ site.stack ];
	stock::list < usd_item > items;
	stock::list < stage_arc > named;

	out.clear ( );

	for ( int32_t i = stack.levels.count ( ) - 1; i >= 0; i-- ) {

		const usd_layer& layer = made.layers [ stack.levels [ i ].layer ];
		const usd_spec* spec = usd_spec_at ( layer, site.path );
		const usd_field* held = spec ? usd_field_of ( layer, *spec, field ) : nullptr;
		usd_listing change;

		if ( !held || !usd_listing_of ( layer, *held, change ) )
			continue;

		for ( stock::list < usd_item >& part : change.items ) {

			for ( usd_item& one : part ) {

				stage_arc arc;
				stock::text place;

				if ( stage_place ( layer.place, one.asset, place ) )
					one.asset = place;

				arc.level = stack.levels [ i ];
				arc.item = one;
				named.push ( arc );

			}

		}

		usd_listing_apply ( change, items );

	}

	for ( const usd_item& one : items ) {

		int32_t at = named.count ( ) - 1;

		while ( at >= 0 && !usd_same ( named [ at ].item, one ) )
			at--;

		if ( at >= 0 )
			out.push ( named [ at ] );

	}

}

stock::text models::stage_selection ( const stage& made, const stage_prim& prim, const stock::text& set ) {

	usd_value value;

	for ( const stage_site& site : prim.sites ) {

		for ( const stage_level& level : made.stacks [ site.stack ].levels ) {

			const usd_layer& layer = made.layers [ level.layer ];
			const usd_spec* spec = usd_spec_at ( layer, site.path );
			const usd_field* field = spec ? usd_field_of ( layer, *spec, "variantSelection" ) : nullptr;

			if ( !field || !usd_value_of ( layer, *field, value ) )
				continue;

			for ( int32_t i = 0; i + 1 < value.words.count ( ); i += 2 )
				if ( value.words [ i ] == set )
					return value.words [ i + 1 ];

		}

	}

	return stock::text ( );

}

bool models::stage_arc_add ( stage& made, stage_prim& prim, const stage_site& site, const stage_arc& arc, int32_t depth, stock::list < stage_site >& late, stock::text& why ) {

	stage_site next = site;
	int32_t layer = arc.level.layer;
	stock::text holder = made.layers [ layer ].place;

	next.path = arc.item.path;

	if ( !arc.item.asset.empty ( ) ) {

		if ( !stage_is_layer ( arc.item.asset ) )
			return true;

		if ( stock::path_is_absolute ( arc.item.asset ) || arc.item.asset.starts ( ".." ) )
			return stage_outside ( holder, arc.item.asset, why );

		if ( !stage_layer ( made, arc.item.asset, holder, layer, why ) || !stage_stack_of ( made, layer, next.stack, why ) )
			return false;

	}

	next.offset = site.offset + site.scale * ( arc.level.offset + arc.level.scale * arc.item.offset );
	next.scale = site.scale * arc.level.scale * arc.item.scale * stage_rate ( made, arc.level.layer ) / stage_rate ( made, layer );

	if ( next.path.empty ( ) ) {

		const usd_spec* top = usd_spec_at ( made.layers [ layer ], stock::text ( "/" ) );
		stock::text name = top ? usd_word ( made.layers [ layer ], *top, "defaultPrim" ) : stock::text ( );

		if ( name.empty ( ) )
			return true;

		next.path = name.starts ( "/" ) ? name : usd_child ( stock::text ( "/" ), name );

	}

	next.from = next.path;
	next.to = prim.path;

	return stage_site_add ( made, prim, next, depth + 1, late, why );

}

bool models::stage_site_add ( stage& made, stage_prim& prim, const stage_site& site, int32_t depth, stock::list < stage_site >& late, stock::text& why ) {

	const char* fields [ 2 ] = { "references", "payload" };
	stock::list < stage_arc > arcs;
	stage_site next = site;

	if ( depth > STAGE_ARCS_MOST || prim.sites.count ( ) >= STAGE_SITES_MOST ) {

		why = stock::writer ( ).add ( prim.path ).add ( " is made of more parts than Lathe takes" ).take ( );

		return false;

	}

	for ( const stage_site& one : prim.sites )
		if ( one.stack == site.stack && one.path == site.path )
			return true;

	if ( !stage_work ( made, made.stacks [ site.stack ].levels.count ( ) * 16ll, why ) )
		return false;

	if ( !stage_holds ( made, site ) )
		return true;

	prim.sites.push ( site );
	stage_arcs ( made, site, "inheritPaths", arcs );

	for ( const stage_arc& one : arcs ) {

		next.path = one.item.path;
		next.from = next.path;
		next.to = prim.path;

		if ( !stage_site_add ( made, prim, next, depth + 1, late, why ) )
			return false;

	}

	stage_arcs ( made, site, "variantSetNames", arcs );

	for ( const stage_arc& one : arcs ) {

		stock::text picked = stage_selection ( made, prim, one.item.path );

		if ( picked.empty ( ) )
			continue;

		next = site;
		next.path = stock::writer ( ).add ( site.path ).add ( "{" ).add ( one.item.path ).add ( "=" ).add ( picked ).add ( "}" ).take ( );

		if ( !stage_site_add ( made, prim, next, depth + 1, late, why ) )
			return false;

	}

	for ( const char* field : fields ) {

		stage_arcs ( made, site, field, arcs );

		for ( const stage_arc& one : arcs )
			if ( !stage_arc_add ( made, prim, site, one, depth, late, why ) )
				return false;

	}

	stage_arcs ( made, site, "specializes", arcs );

	for ( const stage_arc& one : arcs ) {

		next = site;
		next.path = one.item.path;
		next.from = next.path;
		next.to = prim.path;
		late.push ( next );

	}

	return true;

}

void models::stage_children ( const stage& made, const stage_prim& prim, stock::list < stock::text >& out ) {

	stock::group < stock::text > seen;

	out.clear ( );

	for ( int32_t i = prim.sites.count ( ) - 1; i >= 0; i-- ) {

		const stage_stack& stack = made.stacks [ prim.sites [ i ].stack ];

		for ( int32_t k = stack.levels.count ( ) - 1; k >= 0; k-- ) {

			const usd_spec* spec = usd_spec_at ( made.layers [ stack.levels [ k ].layer ], prim.sites [ i ].path );

			for ( int32_t n = 0; spec && n < spec->children.count ( ); n++ )
				if ( seen.add ( spec->children [ n ] ) )
					out.push ( spec->children [ n ] );

		}

	}

}

void models::stage_settle ( const stage& made, stage_prim& prim ) {

	usd_value value;

	for ( const stage_site& site : prim.sites ) {

		for ( const stage_level& level : made.stacks [ site.stack ].levels ) {

			const usd_layer& layer = made.layers [ level.layer ];
			const usd_spec* spec = usd_spec_at ( layer, site.path );
			const usd_field* field = spec ? usd_field_of ( layer, *spec, "specifier" ) : nullptr;

			if ( spec && prim.type.empty ( ) )
				prim.type = usd_word ( layer, *spec, "typeName" );

			if ( prim.defined || !field || !usd_value_of ( layer, *field, value ) || value.numbers.count ( ) != 1 || value.numbers [ 0 ] == 1.0 )
				continue;

			prim.defined = true;
			prim.pattern = value.numbers [ 0 ] == 2.0;

		}

	}

}

bool models::stage_compose ( stage& made, int32_t parent, const stock::text& name, int32_t depth, stock::text& why ) {

	stage_prim prim;
	stock::list < stage_site > late;
	stock::list < stock::text > names;
	usd_value value;
	int32_t place = made.prims.count ( );

	if ( depth > STAGE_DEEP_MOST || place >= STAGE_PRIMS_MOST ) {

		why = stock::text ( depth > STAGE_DEEP_MOST ? "the prims nest too deep or loop" : "the file has more prims than Lathe takes" );

		return false;

	}

	prim.name = name;
	prim.parent = parent;
	prim.path = parent < 0 ? stock::text ( "/" ) : usd_child ( made.prims [ parent ].path, name );

	if ( parent < 0 ) {

		stage_site top;

		top.stack = 0;
		top.path = prim.path;
		top.from = prim.path;
		top.to = prim.path;
		prim.sites.push ( top );

	}

	for ( int32_t i = 0; parent >= 0 && i < made.prims [ parent ].sites.count ( ); i++ ) {

		stage_site next = made.prims [ parent ].sites [ i ];

		next.path = usd_child ( next.path, name );

		if ( !stage_site_add ( made, prim, next, 0, late, why ) )
			return false;

	}

	for ( int32_t i = 0; i < late.count ( ) && i < STAGE_SITES_MOST; i++ ) {

		stage_site next = late [ i ];

		if ( !stage_site_add ( made, prim, next, 1, late, why ) )
			return false;

	}

	if ( stage_meta ( made, prim, stock::text ( ), "active", value ) && value.numbers.count ( ) == 1 && value.numbers [ 0 ] == 0.0 )
		return true;

	stage_settle ( made, prim );
	stage_children ( made, prim, names );
	prim.defined = prim.defined || parent < 0;
	prim.pattern = prim.pattern || ( parent >= 0 && made.prims [ parent ].pattern );
	made.places.set ( prim.path, place );
	made.prims.push ( stock::move ( prim ) );

	if ( parent >= 0 )
		made.prims [ parent ].children.push ( place );

	for ( const stock::text& one : names )
		if ( !stage_compose ( made, place, one, depth + 1, why ) )
			return false;

	return true;

}

bool models::stage_open ( stage& made, stock::list < uint8_t >& bytes, const stock::text& folder, const stock::text& name, stock::text& why ) {

	int32_t layer = -1;
	int32_t stack = -1;
	stock::text place = name;

	made = stage ( );
	made.folder = folder;

	if ( package_is ( bytes.data ( ), bytes.count ( ) ) ) {

		made.boxed = true;
		made.packed.bytes = stock::move ( bytes );

		if ( !package_open ( made.packed, why ) )
			return false;

		place = made.packed.first;

		if ( !stage_is_layer ( place ) || !package_file ( made.packed, place, bytes ) ) {

			why = stock::text ( "the package does not start with a USD file" );

			return false;

		}

	}

	return stage_layer_read ( made, bytes, place, layer, why ) && stage_stack_of ( made, layer, stack, why ) && stage_compose ( made, -1, stock::text ( ), 0, why );

}

bool models::stage_meta ( const stage& made, const stage_prim& prim, const stock::text& name, const char* field, usd_value& out ) {

	for ( const stage_site& site : prim.sites ) {

		stock::text path = stage_property ( site, name );

		for ( const stage_level& level : made.stacks [ site.stack ].levels ) {

			const usd_layer& layer = made.layers [ level.layer ];
			const usd_spec* spec = usd_spec_at ( layer, path );
			const usd_field* held = spec ? usd_field_of ( layer, *spec, field ) : nullptr;

			if ( held && usd_value_of ( layer, *held, out ) )
				return true;

		}

	}

	return false;

}

bool models::stage_find ( const stage& made, const stage_prim& prim, const stock::text& name, stage_found& out ) {

	for ( const stage_site& site : prim.sites ) {

		stock::text path = stage_property ( site, name );

		for ( const stage_level& level : made.stacks [ site.stack ].levels ) {

			const usd_layer& layer = made.layers [ level.layer ];
			const usd_spec* spec = usd_spec_at ( layer, path );

			out.value = spec ? usd_field_of ( layer, *spec, "default" ) : nullptr;
			out.times = spec ? usd_field_of ( layer, *spec, "timeSamples" ) : nullptr;

			if ( !out.value && !out.times )
				continue;

			out.layer = level.layer;
			out.offset = site.offset + site.scale * level.offset;
			out.scale = site.scale * level.scale;

			return true;

		}

	}

	return false;

}

void models::stage_blend ( usd_value& from, usd_value& to, double part ) {

	bool turning = from.type == usd_type::QUATERNION_DOUBLE || from.type == usd_type::QUATERNION_FLOAT || from.type == usd_type::QUATERNION_HALF;

	for ( int32_t i = 0; turning && i + 3 < from.numbers.count ( ); i += 4 ) {

		double along = 0.0;

		for ( int32_t k = 0; k < 4; k++ )
			along += from.numbers [ i + k ] * to.numbers [ i + k ];

		for ( int32_t k = 0; k < 4 && along < 0.0; k++ )
			to.numbers [ i + k ] = -to.numbers [ i + k ];

	}

	for ( int32_t i = 0; i < from.numbers.count ( ); i++ )
		from.numbers [ i ] += ( to.numbers [ i ] - from.numbers [ i ] ) * part;

}

bool models::stage_value ( const stage& made, const stage_prim& prim, const stock::text& name, double time, usd_value& out ) {

	stage_found found;
	stock::list < double > times;
	stock::list < usd_field > samples;
	usd_value next;

	out = usd_value ( );

	if ( !stage_find ( made, prim, name, found ) )
		return false;

	const usd_layer& layer = made.layers [ found.layer ];

	if ( !found.times || !usd_times_of ( layer, *found.times, times, samples ) || times.empty ( ) )
		return found.value && usd_value_of ( layer, *found.value, out ) && !out.blocked;

	double inside = found.scale != 0.0 ? ( time - found.offset ) / found.scale : time;
	int32_t low = 0;
	int32_t high = times.count ( ) - 1;

	while ( high - low > 1 ) {

		int32_t half = ( low + high ) / 2;

		( times [ half ] <= inside ? low : high ) = half;

	}

	if ( inside >= times [ high ] )
		low = high;

	if ( !usd_value_of ( layer, samples [ low ], out ) || out.blocked )
		return false;

	usd_type base = usd_shape_of ( out.type ).base;
	bool real = base == usd_type::DOUBLE || base == usd_type::FLOAT || base == usd_type::HALF;

	if ( real && low < high && inside > times [ low ] && times [ high ] > times [ low ] && usd_value_of ( layer, samples [ high ], next ) && next.numbers.count ( ) == out.numbers.count ( ) )
		stage_blend ( out, next, ( inside - times [ low ] ) / ( times [ high ] - times [ low ] ) );

	return true;

}

bool models::stage_rest ( const stage& made, const stage_prim& prim, const stock::text& name, usd_value& out ) {

	stage_found found;

	if ( !stage_find ( made, prim, name, found ) )
		return false;

	if ( found.value )
		return usd_value_of ( made.layers [ found.layer ], *found.value, out ) && !out.blocked;

	return stage_value ( made, prim, name, found.scale < 0.0 ? STAGE_EARLY : -STAGE_EARLY, out );

}

void models::stage_times ( const stage& made, const stage_prim& prim, const stock::text& name, stock::list < double >& out ) {

	stage_found found;
	stock::list < double > times;
	stock::list < usd_field > samples;

	if ( !stage_find ( made, prim, name, found ) || !found.times || !usd_times_of ( made.layers [ found.layer ], *found.times, times, samples ) )
		return;

	for ( double one : times )
		if ( stock::is_finite ( one * found.scale + found.offset ) )
			out.push ( one * found.scale + found.offset );

}

stock::text models::stage_meta_word ( const stage& made, const stage_prim& prim, const stock::text& name, const char* field ) {

	usd_value value;

	return stage_meta ( made, prim, name, field, value ) && value.words.count ( ) == 1 ? value.words [ 0 ] : stock::text ( );

}

void models::stage_targets ( const stage& made, const stage_prim& prim, const stock::text& name, bool connected, stock::list < stock::text >& out ) {

	stock::list < usd_item > items;

	out.clear ( );

	for ( int32_t i = prim.sites.count ( ) - 1; i >= 0; i-- ) {

		const stage_site& site = prim.sites [ i ];
		const stage_stack& stack = made.stacks [ site.stack ];
		stock::text path = stage_property ( site, name );

		for ( int32_t k = stack.levels.count ( ) - 1; k >= 0; k-- ) {

			const usd_layer& layer = made.layers [ stack.levels [ k ].layer ];
			const usd_spec* spec = usd_spec_at ( layer, path );
			const usd_field* held = spec ? usd_field_of ( layer, *spec, connected ? "connectionPaths" : "targetPaths" ) : nullptr;
			usd_listing change;

			if ( !held || !usd_listing_of ( layer, *held, change ) )
				continue;

			for ( stock::list < usd_item >& part : change.items )
				for ( usd_item& one : part )
					one.path = stage_mapped ( site, one.path );

			usd_listing_apply ( change, items );

		}

	}

	for ( const usd_item& one : items )
		if ( !one.path.empty ( ) )
			out.push ( one.path );

}

void models::stage_properties ( const stage& made, const stage_prim& prim, stock::list < stock::text >& out ) {

	stock::group < stock::text > seen;

	out.clear ( );

	for ( const stage_site& site : prim.sites ) {

		for ( const stage_level& level : made.stacks [ site.stack ].levels ) {

			const usd_spec* spec = usd_spec_at ( made.layers [ level.layer ], site.path );

			for ( int32_t i = 0; spec && i < spec->properties.count ( ); i++ )
				if ( seen.add ( spec->properties [ i ] ) )
					out.push ( spec->properties [ i ] );

		}

	}

}

int32_t models::stage_prim_at ( const stage& made, const stock::text& path ) {

	const int32_t* found = made.places.find ( path );

	return found ? *found : -1;

}

double models::stage_number ( const stage& made, const stage_prim& prim, const stock::text& name, double fallback ) {

	usd_value value;

	return stage_rest ( made, prim, name, value ) && value.numbers.count ( ) == 1 && stock::is_finite ( value.numbers [ 0 ] ) ? value.numbers [ 0 ] : fallback;

}

stock::text models::stage_word ( const stage& made, const stage_prim& prim, const stock::text& name ) {

	usd_value value;

	return stage_rest ( made, prim, name, value ) && value.words.count ( ) == 1 ? value.words [ 0 ] : stock::text ( );

}

stock::text models::stage_file ( const stage& made, const stage_prim& prim, const stock::text& name ) {

	stage_found found;
	stock::text word = stage_word ( made, prim, name );
	stock::text place;

	if ( word.empty ( ) || !stage_find ( made, prim, name, found ) || !stage_place ( made.layers [ found.layer ].place, word, place ) )
		return stock::text ( );

	return place;

}