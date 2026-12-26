#include "models/fbx/objects/objects.h"
#include "stock/math/scalar/scalar.h"

bool models::fbx_objects_read ( fbx_file& file, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t objects = fbx_child ( from, 0, "Objects" );

	file.objects.clear ( );
	file.links.clear ( );
	stock::lookup_clear ( file.ids );

	if ( objects < 0 ) {

		why = stock::text ( "the file has no Objects section" );

		return false;

	}

	for ( int32_t at = from.elements [ objects ].first_child; at >= 0; at = from.elements [ at ].next ) {

		const fbx_value* id = fbx_value_of ( from, at, 0 );

		if ( !id || id->kind != fbx_kind::WHOLE )
			continue;

		fbx_object one;

		one.id = id->whole;
		one.element = at;
		one.kind = fbx_class_of ( from, at );
		stock::lookup_set ( file.ids, static_cast < uint64_t > ( one.id ), file.objects.count ( ) );
		file.objects.push ( one );

	}

	fbx_templates ( file );
	fbx_settings ( file );

	return fbx_links_read ( file, why );

}

models::fbx_class models::fbx_class_of ( const fbx_document& from, int32_t element ) {

	const fbx_naming names [ ] = {
		{ "Model", nullptr, fbx_class::MODEL },
		{ "Geometry", "Mesh", fbx_class::GEOMETRY },
		{ "Geometry", "Shape", fbx_class::SHAPE },
		{ "Geometry", "NurbsSurface", fbx_class::SURFACE },
		{ "Geometry", "Nurb", fbx_class::SURFACE },
		{ "Geometry", "TrimNurbsSurface", fbx_class::TRIM },
		{ "Geometry", "Boundary", fbx_class::BOUNDARY },
		{ "Geometry", "NurbsCurve", fbx_class::EDGE },
		{ "NodeAttribute", "Light", fbx_class::LIGHT },
		{ "Geometry", "Patch", fbx_class::PATCH },
		{ "NodeAttribute", "Camera", fbx_class::CAMERA },
		{ "NodeAttribute", "LodGroup", fbx_class::LEVELS },
		{ "NodeAttribute", "LODGroup", fbx_class::LEVELS },
		{ "LayeredTexture", nullptr, fbx_class::LAYERED },
		{ "Material", nullptr, fbx_class::MATERIAL },
		{ "Texture", nullptr, fbx_class::TEXTURE },
		{ "Video", nullptr, fbx_class::VIDEO },
		{ "Deformer", "Skin", fbx_class::SKIN },
		{ "Deformer", "Cluster", fbx_class::CLUSTER },
		{ "Deformer", "BlendShape", fbx_class::BLEND },
		{ "Deformer", "BlendShapeChannel", fbx_class::CHANNEL },
		{ "AnimationStack", nullptr, fbx_class::STACK },
		{ "AnimationLayer", nullptr, fbx_class::LAYER },
		{ "AnimationCurveNode", nullptr, fbx_class::CURVE_NODE },
		{ "AnimationCurve", nullptr, fbx_class::CURVE }
	};
	const fbx_value* sort = fbx_value_of ( from, element, 2 );

	for ( const fbx_naming& one : names )
		if ( fbx_is ( from, element, one.element ) && ( !one.sort || fbx_value_is ( from, sort, one.sort ) ) )
			return one.kind;

	return fbx_class::OTHER;

}

void models::fbx_templates ( fbx_file& file ) {

	const fbx_document& from = file.document;
	int32_t definitions = fbx_child ( from, 0, "Definitions" );

	for ( int32_t at = fbx_child ( from, definitions, "ObjectType" ); at >= 0; at = fbx_sibling ( from, at, "ObjectType" ) ) {

		stock::text type = fbx_text_of ( from, at, 0 );
		int32_t properties = fbx_child ( from, fbx_child ( from, at, "PropertyTemplate" ), "Properties70" );

		if ( properties < 0 || type.empty ( ) )
			continue;

		for ( fbx_object& one : file.objects )
			if ( one.template_properties < 0 && fbx_is ( from, one.element, type.get ( ) ) )
				one.template_properties = properties;

	}

}

void models::fbx_settings ( fbx_file& file ) {

	const fbx_document& from = file.document;
	int32_t properties = fbx_child ( from, fbx_child ( from, 0, "GlobalSettings" ), "Properties70" );
	int64_t up = fbx_whole_of ( from, fbx_property_in ( from, properties, "UpAxis" ), 4, 1 );
	int64_t up_sign = fbx_whole_of ( from, fbx_property_in ( from, properties, "UpAxisSign" ), 4, 1 );
	int64_t front = fbx_whole_of ( from, fbx_property_in ( from, properties, "FrontAxis" ), 4, 2 );
	int64_t front_sign = fbx_whole_of ( from, fbx_property_in ( from, properties, "FrontAxisSign" ), 4, 1 );
	int64_t coord = fbx_whole_of ( from, fbx_property_in ( from, properties, "CoordAxis" ), 4, 0 );
	int64_t coord_sign = fbx_whole_of ( from, fbx_property_in ( from, properties, "CoordAxisSign" ), 4, 1 );
	double unit = fbx_real_of ( from, fbx_property_in ( from, properties, "UnitScaleFactor" ), 4, 1.0 );
	int64_t mode = fbx_whole_of ( from, fbx_property_in ( from, properties, "TimeMode" ), 4, 0 );
	double custom = fbx_real_of ( from, fbx_property_in ( from, properties, "CustomFrameRate" ), 4, 0.0 );

	if ( !( unit > 0.0 ) || !stock::is_finite ( unit ) || unit > 1.0e9 )
		unit = 1.0;

	file.unit = unit / 100.0;
	file.turn = fbx_axes ( up, up_sign, front, front_sign, coord, coord_sign, file.unit );

	if ( !stock::invert ( file.turn, file.turn_back ) )
		file.turn_back = stock::matrix4 ( );

	file.frames = fbx_frame_rate ( mode, custom );

}

stock::matrix4 models::fbx_axes ( int64_t up, int64_t up_sign, int64_t front, int64_t front_sign, int64_t coord, int64_t coord_sign, double unit ) {

	bool inside = up >= 0 && up <= 2 && front >= 0 && front <= 2 && coord >= 0 && coord <= 2;

	if ( !inside || up == front || up == coord || front == coord ) {

		up = 1;
		front = 2;
		coord = 0;
		up_sign = 1;
		front_sign = 1;
		coord_sign = 1;

	}

	stock::matrix4 made;
	float size = static_cast < float > ( unit );

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	made.columns [ coord ].x = coord_sign < 0 ? -size : size;
	made.columns [ up ].y = up_sign < 0 ? -size : size;
	made.columns [ front ].z = front_sign < 0 ? -size : size;

	return made;

}

double models::fbx_frame_rate ( int64_t mode, double custom ) {

	const double rates [ 19 ] = { 30.0, 120.0, 100.0, 60.0, 50.0, 48.0, 30.0, 30.0, 29.97002997, 29.97002997, 25.0, 24.0, 1000.0, 23.976, 0.0, 96.0, 72.0, 59.94, 119.88 };

	if ( mode == 14 )
		return custom > 0.0 && custom < 100000.0 ? custom : FBX_FRAMES_DEFAULT;

	return mode >= 0 && mode < 19 ? rates [ mode ] : FBX_FRAMES_DEFAULT;

}

bool models::fbx_links_read ( fbx_file& file, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t connections = fbx_child ( from, 0, "Connections" );

	for ( int32_t at = fbx_child ( from, connections, "C" ); at >= 0; at = fbx_sibling ( from, at, "C" ) ) {

		const fbx_value* kind = fbx_value_of ( from, at, 0 );
		bool plain = fbx_value_is ( from, kind, "OO" );
		bool named = fbx_value_is ( from, kind, "OP" );
		const fbx_value* child_id = fbx_value_of ( from, at, 1 );
		const fbx_value* parent_id = fbx_value_of ( from, at, 2 );

		if ( ( !plain && !named ) || !child_id || !parent_id || child_id->kind != fbx_kind::WHOLE || parent_id->kind != fbx_kind::WHOLE )
			continue;

		int32_t child = fbx_object_find ( file, child_id->whole );
		int32_t parent = parent_id->whole == 0 ? -1 : fbx_object_find ( file, parent_id->whole );

		if ( child < 0 || ( parent < 0 && parent_id->whole != 0 ) || child == parent )
			continue;

		fbx_link one;
		int32_t made = file.links.count ( );

		one.child = child;
		one.parent = parent;
		one.element = named ? at : -1;
		file.links.push ( one );

		fbx_object& below = file.objects [ child ];

		if ( below.last_up < 0 )
			below.first_up = made;
		else
			file.links [ below.last_up ].next_up = made;

		below.last_up = made;

		if ( parent < 0 )
			continue;

		fbx_object& above = file.objects [ parent ];

		if ( above.last_down < 0 )
			above.first_down = made;
		else
			file.links [ above.last_down ].next_down = made;

		above.last_down = made;

	}

	why = stock::text ( );

	return true;

}

int32_t models::fbx_object_find ( const fbx_file& file, int64_t id ) {

	return stock::lookup_find ( file.ids, static_cast < uint64_t > ( id ) );

}

stock::text models::fbx_object_name ( const fbx_file& file, int32_t object ) {

	return object >= 0 && object < file.objects.count ( ) ? fbx_object_named ( file.document, file.objects [ object ].element ) : stock::text ( );

}

bool models::fbx_object_subclass ( const fbx_file& file, int32_t object, const char* wanted ) {

	return object >= 0 && object < file.objects.count ( ) && fbx_value_is ( file.document, fbx_value_of ( file.document, file.objects [ object ].element, 2 ), wanted );

}

int32_t models::fbx_object_property ( const fbx_file& file, int32_t object, const char* name, bool own ) {

	if ( object < 0 || object >= file.objects.count ( ) )
		return -1;

	const fbx_object& one = file.objects [ object ];
	int32_t found = fbx_property_in ( file.document, fbx_child ( file.document, one.element, "Properties70" ), name );

	if ( found >= 0 || own )
		return found;

	return fbx_property_in ( file.document, one.template_properties, name );

}

double models::fbx_object_real ( const fbx_file& file, int32_t object, const char* name, double fallback ) {

	double value = fbx_real_of ( file.document, fbx_object_property ( file, object, name, false ), 4, fallback );

	return stock::is_finite ( value ) ? value : fallback;

}

int64_t models::fbx_object_whole ( const fbx_file& file, int32_t object, const char* name, int64_t fallback ) {

	return fbx_whole_of ( file.document, fbx_object_property ( file, object, name, false ), 4, fallback );

}

bool models::fbx_object_vector ( const fbx_file& file, int32_t object, const char* name, double* out, bool own ) {

	int32_t found = fbx_object_property ( file, object, name, own );

	if ( found < 0 )
		return false;

	for ( int32_t k = 0; k < 3; k++ ) {

		double value = fbx_real_of ( file.document, found, 4 + k, out [ k ] );

		out [ k ] = stock::is_finite ( value ) ? value : out [ k ];

	}

	return true;

}

bool models::fbx_link_named ( const fbx_file& file, int32_t link, const char* name ) {

	return link >= 0 && link < file.links.count ( ) && fbx_value_is ( file.document, fbx_value_of ( file.document, file.links [ link ].element, 3 ), name );

}

int32_t models::fbx_up ( const fbx_file& file, int32_t object, fbx_class kind ) {

	if ( object < 0 || object >= file.objects.count ( ) )
		return -1;

	for ( int32_t at = file.objects [ object ].first_up; at >= 0; at = file.links [ at ].next_up ) {

		int32_t parent = file.links [ at ].parent;

		if ( parent >= 0 && file.objects [ parent ].kind == kind )
			return parent;

	}

	return -1;

}

int32_t models::fbx_down ( const fbx_file& file, int32_t object, fbx_class kind ) {

	if ( object < 0 || object >= file.objects.count ( ) )
		return -1;

	for ( int32_t at = file.objects [ object ].first_down; at >= 0; at = file.links [ at ].next_down )
		if ( file.objects [ file.links [ at ].child ].kind == kind )
			return file.links [ at ].child;

	return -1;

}

int32_t models::fbx_down_named ( const fbx_file& file, int32_t object, fbx_class kind, const char* property ) {

	if ( object < 0 || object >= file.objects.count ( ) )
		return -1;

	for ( int32_t at = file.objects [ object ].first_down; at >= 0; at = file.links [ at ].next_down )
		if ( file.objects [ file.links [ at ].child ].kind == kind && fbx_link_named ( file, at, property ) )
			return file.links [ at ].child;

	return -1;

}