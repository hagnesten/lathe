#include "models/fbx/older/older.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/morphs/morphs.h"
#include "stock/numbers/parsing/parsing.h"

bool models::fbx_renew ( fbx_document& into, stock::text& why ) {

	fbx_older_run run;
	fbx_element old = into.elements [ 0 ];

	run.in = &into;
	run.root = into.elements.count ( );
	into.elements.push ( old );
	into.elements [ 0 ].first_child = -1;
	into.elements [ 0 ].last_child = -1;

	int32_t header = fbx_child ( into, run.root, "FBXHeaderExtension" );
	int32_t objects = fbx_child ( into, run.root, "Objects" );
	int32_t takes = fbx_child ( into, run.root, "Takes" );

	if ( header >= 0 )
		fbx_older_copy ( run, header, 0 );

	fbx_older_settings ( run );

	if ( objects < 0 ) {

		why = stock::text ( "the file has no Objects section" );

		return false;

	}

	run.objects = fbx_older_add ( run, 0, "Objects" );
	run.links = fbx_older_add ( run, 0, "Connections" );

	for ( int32_t at = into.elements [ objects ].first_child; at >= 0 && !run.full; at = into.elements [ at ].next )
		fbx_older_object_read ( run, at );

	fbx_older_links ( run );

	for ( int32_t i = 0, count = run.found.count ( ); i < count && !run.full; i++ )
		if ( run.found [ i ].kind == fbx_class::MODEL )
			fbx_older_looks ( run, i );

	for ( int32_t at = fbx_child ( into, takes, "Take" ); at >= 0 && !run.full; at = fbx_sibling ( into, at, "Take" ) )
		fbx_older_take ( run, at );

	if ( run.full )
		why = stock::text ( "the file has more elements than Lathe takes" );

	return !run.full;

}

int32_t models::fbx_older_add ( fbx_older_run& run, int32_t parent, const char* name ) {

	int32_t made = 0;

	if ( run.full || !fbx_element_add ( *run.in, parent, name, stock::length ( name ), made ) )
		run.full = true;

	return run.full ? 0 : made;

}

void models::fbx_older_put ( fbx_older_run& run, int32_t element, int64_t value ) {

	fbx_value one;

	one.kind = fbx_kind::WHOLE;
	one.whole = value;
	one.real = static_cast < double > ( value );

	if ( !run.full )
		fbx_value_add ( *run.in, element, one );

}

void models::fbx_older_put ( fbx_older_run& run, int32_t element, double value ) {

	fbx_value one;

	one.kind = fbx_kind::REAL;
	one.real = value;

	if ( !run.full )
		fbx_value_add ( *run.in, element, one );

}

void models::fbx_older_put ( fbx_older_run& run, int32_t element, const stock::text& value ) {

	fbx_value one;

	one.kind = fbx_kind::TEXT;
	one.count = value.size ( );

	if ( run.full || !fbx_letters_add ( *run.in, value.get ( ), value.size ( ), one.from ) )
		run.full = true;
	else
		fbx_value_add ( *run.in, element, one );

}

void models::fbx_older_list ( fbx_older_run& run, int32_t parent, const char* name, const stock::list < int64_t >& values ) {

	int32_t element = fbx_older_add ( run, parent, name );
	fbx_value one;

	one.kind = fbx_kind::WHOLES;
	one.from = run.in->wholes.count ( );
	one.count = values.count ( );

	if ( run.full || static_cast < int64_t > ( one.from ) + one.count > FBX_POOL_MOST ) {

		run.full = true;

		return;

	}

	run.in->wholes.add ( values.data ( ), values.count ( ) );
	fbx_value_add ( *run.in, element, one );

}

void models::fbx_older_list ( fbx_older_run& run, int32_t parent, const char* name, const stock::list < double >& values ) {

	int32_t element = fbx_older_add ( run, parent, name );
	fbx_value one;

	one.kind = fbx_kind::REALS;
	one.from = run.in->reals.count ( );
	one.count = values.count ( );

	if ( run.full || static_cast < int64_t > ( one.from ) + one.count > FBX_POOL_MOST ) {

		run.full = true;

		return;

	}

	run.in->reals.add ( values.data ( ), values.count ( ) );
	fbx_value_add ( *run.in, element, one );

}

void models::fbx_older_property ( fbx_older_run& run, int32_t properties, const char* name, double value ) {

	int32_t made = fbx_older_add ( run, properties, "P" );

	fbx_older_put ( run, made, stock::text ( name ) );
	fbx_older_put ( run, made, stock::text ( "Number" ) );
	fbx_older_put ( run, made, stock::text ( ) );
	fbx_older_put ( run, made, stock::text ( "A" ) );
	fbx_older_put ( run, made, value );

}

bool models::fbx_older_packs ( const fbx_older_run& run, int32_t element ) {

	const char* const lists [ 6 ] = { "Materials", "Indexes", "Weights", "UVIndex", "NormalsIndex", "PolygonVertexIndex" };
	const fbx_element& one = run.in->elements [ element ];
	bool listed = one.value_count > 1;

	for ( const char* name : lists )
		listed = listed || ( one.value_count == 1 && fbx_is ( *run.in, element, name ) );

	for ( int32_t i = 0; listed && i < one.value_count; i++ ) {

		fbx_kind kind = run.in->values [ one.first_value + i ].kind;

		listed = kind == fbx_kind::WHOLE || kind == fbx_kind::REAL;

	}

	return listed;

}

void models::fbx_older_pack ( fbx_older_run& run, int32_t from, int32_t into ) {

	fbx_document& in = *run.in;
	fbx_element old = in.elements [ from ];
	fbx_value one;
	bool whole = true;

	for ( int32_t i = 0; i < old.value_count; i++ )
		whole = whole && in.values [ old.first_value + i ].kind == fbx_kind::WHOLE;

	one.kind = whole ? fbx_kind::WHOLES : fbx_kind::REALS;
	one.from = whole ? in.wholes.count ( ) : in.reals.count ( );
	one.count = old.value_count;

	if ( static_cast < int64_t > ( one.from ) + one.count > FBX_POOL_MOST ) {

		run.full = true;

		return;

	}

	for ( int32_t i = 0; i < old.value_count; i++ ) {

		if ( whole )
			in.wholes.push ( in.values [ old.first_value + i ].whole );
		else
			in.reals.push ( fbx_real_of ( in, from, i, 0.0 ) );

	}

	fbx_value_add ( in, into, one );

}

int32_t models::fbx_older_copy ( fbx_older_run& run, int32_t from, int32_t parent ) {

	fbx_document& in = *run.in;
	fbx_element old = in.elements [ from ];
	bool property = fbx_is ( in, from, "Property" );
	stock::text name ( reinterpret_cast < const char* > ( in.letters.data ( ) + old.name_from ), old.name_size );
	int32_t made = fbx_older_add ( run, parent, property ? "P" : name == "Properties60" ? "Properties70" : name.get ( ) );

	if ( !property && !run.full && fbx_older_packs ( run, from ) ) {

		fbx_older_pack ( run, from, made );

	} else {

		for ( int32_t i = 0; i < old.value_count && !run.full; i++ ) {

			fbx_value one = in.values [ old.first_value + i ];

			if ( property && i == 2 )
				fbx_older_put ( run, made, stock::text ( ) );

			fbx_value_add ( in, made, one );

		}

	}

	for ( int32_t at = old.first_child; at >= 0 && !run.full; at = in.elements [ at ].next )
		fbx_older_copy ( run, at, made );

	return made;

}

void models::fbx_older_settings ( fbx_older_run& run ) {

	fbx_document& in = *run.in;
	int32_t settings = fbx_child ( in, run.root, "GlobalSettings" );
	int32_t rate = fbx_child ( in, fbx_child ( in, fbx_child ( in, run.root, "Version5" ), "Settings" ), "FrameRate" );

	if ( settings < 0 )
		settings = fbx_child ( in, fbx_child ( in, run.root, "Objects" ), "GlobalSettings" );

	int32_t made = settings >= 0 ? fbx_older_copy ( run, settings, 0 ) : fbx_older_add ( run, 0, "GlobalSettings" );
	int32_t properties = fbx_child ( in, made, "Properties70" );
	stock::text named = fbx_text_of ( in, rate, 0 );
	double frames = fbx_real_of ( in, rate, 0, 0.0 );

	if ( !named.empty ( ) )
		stock::scan_real ( named.get ( ), named.size ( ), frames );

	if ( !( frames > 0.0 ) || fbx_property_in ( in, properties, "TimeMode" ) >= 0 )
		return;

	if ( properties < 0 )
		properties = fbx_older_add ( run, made, "Properties70" );

	fbx_older_property ( run, properties, "TimeMode", FBX_OLDER_CUSTOM_RATE );
	fbx_older_property ( run, properties, "CustomFrameRate", frames );

}

int32_t models::fbx_older_make ( fbx_older_run& run, const char* type, const stock::text& name, const char* kind, int64_t& id ) {

	int32_t made = fbx_older_add ( run, run.objects, type );

	id = run.next++;
	fbx_older_put ( run, made, id );
	fbx_older_put ( run, made, name );
	fbx_older_put ( run, made, stock::text ( kind ) );

	return made;

}

bool models::fbx_older_stage ( const fbx_older_run& run, const stock::text& name ) {

	const char* const views [ 8 ] = { "Producer Perspective", "Producer Top", "Producer Bottom", "Producer Front", "Producer Back", "Producer Right", "Producer Left", "Camera Switcher" };
	int32_t from = run.in->binary ? 0 : name.find ( "::" ) + 2;

	for ( const char* one : views )
		if ( name.part ( from, stock::length ( one ) ) == one )
			return true;

	return false;

}

void models::fbx_older_object_read ( fbx_older_run& run, int32_t element ) {

	const char* const types [ FBX_OLDER_TYPES ] = { "Model", "Material", "Texture", "Video", "Deformer", "Geometry" };
	const fbx_class kinds [ FBX_OLDER_TYPES ] = { fbx_class::MODEL, fbx_class::MATERIAL, fbx_class::TEXTURE, fbx_class::VIDEO, fbx_class::SKIN, fbx_class::GEOMETRY };
	fbx_older_object made;
	stock::text kind = fbx_text_of ( *run.in, element, 1 );
	int32_t type = 0;

	while ( type < FBX_OLDER_TYPES && !fbx_is ( *run.in, element, types [ type ] ) )
		type++;

	made.name = fbx_text_of ( *run.in, element, 0 );

	if ( type == FBX_OLDER_TYPES || made.name.empty ( ) || run.places.has ( made.name ) || ( type == 0 && fbx_older_stage ( run, made.name ) ) )
		return;

	made.kind = kinds [ type ];
	made.element = element;

	int32_t into = fbx_older_make ( run, types [ type ], made.name, kind.get ( ), made.id );

	if ( type == 0 )
		fbx_older_model ( run, element, kind, into, made );

	for ( int32_t at = type > 0 ? run.in->elements [ element ].first_child : -1; at >= 0 && !run.full; at = run.in->elements [ at ].next )
		fbx_older_copy ( run, at, into );

	run.places.set ( made.name, run.found.count ( ) );
	run.found.push ( stock::move ( made ) );

}

void models::fbx_older_model ( fbx_older_run& run, int32_t element, const stock::text& kind, int32_t made, fbx_older_object& into ) {

	fbx_document& in = *run.in;
	int32_t properties = fbx_child ( in, element, "Properties60" );
	bool surface = fbx_child ( in, element, "KnotVectorU" ) >= 0;
	int64_t blend = 0;

	if ( properties >= 0 )
		fbx_older_copy ( run, properties, made );

	if ( ( kind == "Light" || kind == "Camera" ) && properties >= 0 ) {

		int64_t id = 0;
		int32_t attribute = fbx_older_make ( run, "NodeAttribute", into.name, kind.get ( ), id );

		fbx_older_copy ( run, properties, attribute );
		fbx_older_link ( run, id, into.id, nullptr );

	}

	if ( kind == "TrimNurbsSurface" ) {

		fbx_older_make ( run, "Geometry", into.name, kind.get ( ), into.trim );
		fbx_older_link ( run, into.trim, into.id, nullptr );

	}

	if ( !surface && fbx_child ( in, element, "Vertices" ) < 0 )
		return;

	int32_t mesh = fbx_older_make ( run, "Geometry", into.name, surface ? "NurbsSurface" : "Mesh", into.mesh );

	for ( int32_t at = in.elements [ element ].first_child; at >= 0 && !run.full; at = in.elements [ at ].next )
		if ( at != properties && !fbx_is ( in, at, "Shape" ) )
			fbx_older_copy ( run, at, mesh );

	fbx_older_link ( run, into.mesh, into.trim > 0 ? into.trim : into.id, nullptr );

	for ( int32_t at = fbx_child ( in, element, "Shape" ); at >= 0 && !run.full && into.shapes.count ( ) <= MODEL_MORPHS_MOST; at = fbx_sibling ( in, at, "Shape" ) )
		fbx_older_shape ( run, at, properties, blend, into );

}

void models::fbx_older_shape ( fbx_older_run& run, int32_t element, int32_t properties, int64_t& blend, fbx_older_object& into ) {

	fbx_document& in = *run.in;
	stock::text name = fbx_text_of ( in, element, 0 );
	double percent = 0.0;
	int64_t channel = 0;
	int64_t shape = 0;

	for ( int32_t at = fbx_child ( in, properties, "Property" ); at >= 0; at = fbx_sibling ( in, at, "Property" ) )
		if ( fbx_text_of ( in, at, 0 ) == name )
			percent = fbx_real_of ( in, at, 3, 0.0 );

	if ( blend == 0 ) {

		fbx_older_make ( run, "Deformer", into.name, "BlendShape", blend );
		fbx_older_link ( run, blend, into.mesh, nullptr );

	}

	int32_t held = fbx_older_make ( run, "Deformer", name, "BlendShapeChannel", channel );

	fbx_older_property ( run, fbx_older_add ( run, held, "Properties70" ), "DeformPercent", percent );
	fbx_older_link ( run, channel, blend, nullptr );

	int32_t made = fbx_older_make ( run, "Geometry", name, "Shape", shape );

	for ( int32_t at = in.elements [ element ].first_child; at >= 0 && !run.full; at = in.elements [ at ].next )
		fbx_older_copy ( run, at, made );

	fbx_older_link ( run, shape, channel, nullptr );
	into.shapes.push ( name );
	into.channels.push ( channel );

}

void models::fbx_older_link ( fbx_older_run& run, int64_t child, int64_t parent, const char* property ) {

	int32_t made = fbx_older_add ( run, run.links, "C" );

	fbx_older_put ( run, made, stock::text ( property ? "OP" : "OO" ) );
	fbx_older_put ( run, made, child );
	fbx_older_put ( run, made, parent );

	if ( property )
		fbx_older_put ( run, made, stock::text ( property ) );

}

void models::fbx_older_links ( fbx_older_run& run ) {

	fbx_document& in = *run.in;
	int32_t connections = fbx_child ( in, run.root, "Connections" );

	for ( int32_t at = fbx_child ( in, connections, "Connect" ); at >= 0 && !run.full; at = fbx_sibling ( in, at, "Connect" ) ) {

		const int32_t* child = run.places.find ( fbx_text_of ( in, at, 1 ) );
		stock::text above = fbx_text_of ( in, at, 2 );
		const int32_t* parent = run.places.find ( above );
		stock::text property = fbx_text_of ( in, at, 3 );
		bool named = fbx_value_is ( in, fbx_value_of ( in, at, 0 ), "OP" );

		if ( !child || ( !parent && !( above == "Model::Scene" ) && !above.starts ( "Scene" ) ) )
			continue;

		const fbx_older_object& below = run.found [ *child ];
		bool modeled = parent && run.found [ *parent ].kind == fbx_class::MODEL;

		if ( modeled && below.kind == fbx_class::MATERIAL )
			run.found [ *parent ].looks.push ( *child );
		else if ( modeled && below.kind == fbx_class::TEXTURE )
			run.found [ *parent ].pictures.push ( *child );
		else if ( modeled && below.kind == fbx_class::SKIN )
			fbx_older_link ( run, below.id, run.found [ *parent ].trim > 0 ? run.found [ *parent ].trim : run.found [ *parent ].mesh, nullptr );
		else if ( modeled && below.kind == fbx_class::GEOMETRY && run.found [ *parent ].trim > 0 )
			fbx_older_link ( run, below.id, run.found [ *parent ].trim, nullptr );
		else
			fbx_older_link ( run, below.id, parent ? run.found [ *parent ].id : 0, named ? property.get ( ) : nullptr );

	}

}

void models::fbx_older_looks ( fbx_older_run& run, int32_t model ) {

	stock::list < int32_t > pictures = run.found [ model ].pictures;

	if ( run.found [ model ].looks.empty ( ) && !pictures.empty ( ) )
		run.found [ model ].looks.push ( fbx_older_look ( run, -1 ) );

	for ( int32_t i = 0; i < run.found [ model ].looks.count ( ) && !run.full; i++ ) {

		int32_t look = run.found [ model ].looks [ i ];
		int32_t picture = pictures.empty ( ) ? -1 : pictures.count ( ) == run.found [ model ].looks.count ( ) ? pictures [ i ] : pictures [ 0 ];

		if ( picture >= 0 && run.found [ look ].picture >= 0 && run.found [ look ].picture != picture )
			look = fbx_older_look ( run, look );

		if ( picture >= 0 && run.found [ look ].picture < 0 ) {

			run.found [ look ].picture = picture;
			fbx_older_link ( run, run.found [ picture ].id, run.found [ look ].id, "DiffuseColor" );

		}

		fbx_older_link ( run, run.found [ look ].id, run.found [ model ].id, nullptr );

	}

}

int32_t models::fbx_older_look ( fbx_older_run& run, int32_t like ) {

	fbx_older_object made;

	made.kind = fbx_class::MATERIAL;

	if ( like >= 0 ) {

		made.name = run.found [ like ].name;
		made.element = run.found [ like ].element;

	}

	int32_t into = fbx_older_make ( run, "Material", made.name, "", made.id );

	for ( int32_t at = like >= 0 ? run.in->elements [ made.element ].first_child : -1; at >= 0 && !run.full; at = run.in->elements [ at ].next )
		fbx_older_copy ( run, at, into );

	run.found.push ( stock::move ( made ) );

	return run.found.count ( ) - 1;

}

void models::fbx_older_take ( fbx_older_run& run, int32_t take ) {

	const char* const kinds [ 3 ] = { "T", "R", "S" };
	const char* const properties [ 3 ] = { "Lcl Translation", "Lcl Rotation", "Lcl Scaling" };
	const char* const axes [ 3 ] = { "X", "Y", "Z" };
	const char* const parts [ 3 ] = { "d|X", "d|Y", "d|Z" };
	const char* const weight [ 1 ] = { FBX_WEIGHT_CURVE };
	fbx_document& in = *run.in;
	stock::text name = fbx_text_of ( in, take, 0 );
	int32_t span = fbx_child ( in, take, "LocalTime" );
	int64_t layer = 0;
	int64_t stack = 0;
	bool keyed = false;

	if ( span < 0 )
		span = fbx_child ( in, take, "ReferenceTime" );

	fbx_older_make ( run, "AnimationLayer", name, "", layer );

	for ( int32_t at = fbx_child ( in, take, "Model" ); at >= 0 && !run.full; at = fbx_sibling ( in, at, "Model" ) ) {

		const int32_t* place = run.places.find ( fbx_text_of ( in, at, 0 ) );

		if ( !place )
			continue;

		int64_t target = run.found [ *place ].id;
		int32_t moves = fbx_older_channel ( run, at, "Transform" );

		for ( int32_t k = 0; k < 3; k++ )
			keyed = fbx_older_track ( run, fbx_older_channel ( run, moves, kinds [ k ] ), axes, parts, 3, target, properties [ k ], layer ) || keyed;

		for ( int32_t i = 0; i < run.found [ *place ].shapes.count ( ); i++ )
			keyed = fbx_older_track ( run, fbx_older_channel ( run, at, run.found [ *place ].shapes [ i ].get ( ) ), nullptr, weight, 1, run.found [ *place ].channels [ i ], "DeformPercent", layer ) || keyed;

	}

	if ( !keyed )
		return;

	int32_t made = fbx_older_add ( run, fbx_older_make ( run, "AnimationStack", name, "", stack ), "Properties70" );
	const char* const ends [ 2 ] = { "LocalStart", "LocalStop" };

	for ( int32_t k = 0; k < 2 && span >= 0; k++ ) {

		int32_t one = fbx_older_add ( run, made, "P" );

		fbx_older_put ( run, one, stock::text ( ends [ k ] ) );
		fbx_older_put ( run, one, stock::text ( "KTime" ) );
		fbx_older_put ( run, one, stock::text ( "Time" ) );
		fbx_older_put ( run, one, stock::text ( ) );
		fbx_older_put ( run, one, fbx_whole_of ( in, span, k, 0 ) );

	}

	fbx_older_link ( run, layer, stack, nullptr );

}

int32_t models::fbx_older_channel ( const fbx_older_run& run, int32_t holder, const char* name ) {

	for ( int32_t at = fbx_child ( *run.in, holder, "Channel" ); at >= 0; at = fbx_sibling ( *run.in, at, "Channel" ) )
		if ( fbx_value_is ( *run.in, fbx_value_of ( *run.in, at, 0 ), name ) )
			return at;

	return -1;

}

bool models::fbx_older_track ( fbx_older_run& run, int32_t channel, const char* const* axes, const char* const* parts, int32_t count, int64_t target, const char* property, int64_t layer ) {

	fbx_document& in = *run.in;
	int64_t holder = 0;
	bool keyed = false;

	if ( channel < 0 )
		return false;

	int32_t properties = fbx_older_add ( run, fbx_older_make ( run, "AnimationCurveNode", stock::text ( property ), "", holder ), "Properties70" );

	fbx_older_link ( run, holder, target, property );
	fbx_older_link ( run, holder, layer, nullptr );

	for ( int32_t k = 0; k < count && !run.full; k++ ) {

		int32_t from = axes ? fbx_older_channel ( run, channel, axes [ k ] ) : channel;
		int32_t rest = fbx_child ( in, from, "Default" );
		int64_t id = 0;
		fbx_older_keys keys;

		if ( fbx_value_of ( in, rest, 0 ) )
			fbx_older_property ( run, properties, parts [ k ], fbx_real_of ( in, rest, 0, 0.0 ) );

		fbx_older_keys_read ( run, fbx_child ( in, from, "Key" ), keys );

		if ( keys.times.empty ( ) )
			continue;

		int32_t curve = fbx_older_make ( run, "AnimationCurve", stock::text ( ), "", id );

		fbx_older_list ( run, curve, "KeyTime", keys.times );
		fbx_older_list ( run, curve, "KeyValueFloat", keys.values );
		fbx_older_list ( run, curve, "KeyAttrFlags", keys.flags );
		fbx_older_list ( run, curve, "KeyAttrDataFloat", keys.slopes );
		fbx_older_list ( run, curve, "KeyAttrRefCount", keys.uses );
		fbx_older_link ( run, id, holder, parts [ k ] );
		keyed = true;

	}

	return keyed;

}

char models::fbx_older_letter ( const fbx_older_run& run, int32_t element, int32_t index ) {

	const fbx_value* one = fbx_value_of ( *run.in, element, index );

	return one && one->kind == fbx_kind::TEXT && one->count == 1 ? static_cast < char > ( run.in->letters [ one->from ] ) : '\0';

}

bool models::fbx_older_key_at ( const fbx_older_run& run, int32_t element, int32_t index ) {

	char way = fbx_older_letter ( run, element, index + 2 );

	for ( int32_t k = 0; k < 2; k++ ) {

		const fbx_value* one = fbx_value_of ( *run.in, element, index + k );

		if ( !one || ( one->kind != fbx_kind::WHOLE && one->kind != fbx_kind::REAL ) )
			return false;

	}

	return way == 'C' || way == 'L' || way == 'U';

}

void models::fbx_older_keys_read ( const fbx_older_run& run, int32_t element, fbx_older_keys& out ) {

	int32_t count = element >= 0 ? run.in->elements [ element ].value_count : 0;

	for ( int32_t at = 0; at + 2 < count; at++ ) {

		if ( !fbx_older_key_at ( run, element, at ) )
			continue;

		char way = fbx_older_letter ( run, element, at + 2 );
		char how = fbx_older_letter ( run, element, at + 3 );
		bool sloped = way == 'U' && ( how == 's' || how == 'b' );

		out.times.push ( fbx_whole_of ( *run.in, element, at, 0 ) );
		out.values.push ( fbx_real_of ( *run.in, element, at + 1, 0.0 ) );
		out.flags.push ( way == 'C' ? ( how == 'n' ? FBX_KEY_CONSTANT | FBX_KEY_NEXT : FBX_KEY_CONSTANT ) : way == 'L' ? FBX_KEY_LINEAR : FBX_KEY_CUBIC );
		out.uses.push ( 1 );
		out.smooth.push ( way == 'U' && !sloped );
		out.slopes.push ( sloped ? fbx_real_of ( *run.in, element, at + 4, 0.0 ) : 0.0 );
		out.slopes.push ( sloped ? fbx_real_of ( *run.in, element, at + 5, 0.0 ) : 0.0 );
		out.slopes.push ( 0.0 );
		out.slopes.push ( 0.0 );
		at += 2;

	}

	fbx_older_smooth ( out );

}

void models::fbx_older_smooth ( fbx_older_keys& keys ) {

	for ( int32_t k = 0; k < keys.times.count ( ); k++ ) {

		bool inner = k > 0 && k + 1 < keys.times.count ( ) && keys.times [ k + 1 ] > keys.times [ k - 1 ];

		if ( !keys.smooth [ k ] || !inner )
			continue;

		double slope = ( keys.values [ k + 1 ] - keys.values [ k - 1 ] ) * static_cast < double > ( FBX_TICKS_PER_SECOND ) / ( static_cast < double > ( keys.times [ k + 1 ] ) - static_cast < double > ( keys.times [ k - 1 ] ) );

		keys.slopes [ k * 4 ] = slope;
		keys.slopes [ k * 4 - 3 ] = slope;

	}

}