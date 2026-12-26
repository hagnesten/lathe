#include "content/guests/unsealing/unsealing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char content::unsealing_words [ UNSEALING_WORDS ] = "AABB\0AnimationClip\0AnimationCurve\0AnimationState\0Array\0Base\0BitField\0bitset\0bool\0char\0ColorRGBA\0Component\0data\0deque\0double\0dynamic_array\0FastPropertyName\0first\0float\0Font\0GameObject\0Generic Mono\0GradientNEW\0GUID\0GUIStyle\0int\0list\0long long\0map\0Matrix4x4f\0MdFour\0MonoBehaviour\0MonoScript\0m_ByteSize\0m_Curve\0m_EditorClassIdentifier\0m_EditorHideFlags\0m_Enabled\0m_ExtensionPtr\0m_GameObject\0m_Index\0m_IsArray\0m_IsStatic\0m_MetaFlag\0m_Name\0m_ObjectHideFlags\0m_PrefabInternal\0m_PrefabParentObject\0m_Script\0m_StaticEditorFlags\0m_Type\0m_Version\0Object\0pair\0PPtr<Component>\0PPtr<GameObject>\0PPtr<Material>\0PPtr<MonoBehaviour>\0PPtr<MonoScript>\0PPtr<Object>\0PPtr<Prefab>\0PPtr<Sprite>\0PPtr<TextAsset>\0PPtr<Texture>\0PPtr<Texture2D>\0PPtr<Transform>\0Prefab\0Quaternionf\0Rectf\0RectInt\0RectOffset\0second\0set\0short\0size\0SInt16\0SInt32\0SInt64\0SInt8\0staticvector\0string\0TextAsset\0TextMesh\0Texture\0Texture2D\0Transform\0TypelessData\0UInt16\0UInt32\0UInt64\0UInt8\0unsigned int\0unsigned long long\0unsigned short\0vector\0Vector2f\0Vector3f\0Vector4f\0m_ScriptingClassIdentifier\0Gradient\0Type*\0int2_storage\0int3_storage\0BoundsInt\0m_CorrespondingSourceObject\0m_PrefabInstance\0m_PrefabAsset\0FileSize\0Hash128\0RenderingLayerMask";

bool content::unsealing_is ( const uint8_t* bytes, int64_t size ) {

	if ( size < UNSEALING_HEAD_LONG )
		return false;

	uint32_t version = stock::read_be32 ( bytes + 8 );

	return bytes [ 0 ] == 0 && version > 0 && version <= UNSEALING_NEWEST && bytes [ 16 ] <= 1 && bytes [ 17 ] == 0 && bytes [ 18 ] == 0 && bytes [ 19 ] == 0;

}

bool content::unsealing_read ( const uint8_t* bytes, int64_t size, sheet& out, stock::text& why ) {

	seal_reader reader = { .bytes = bytes, .size = size, .out = out };

	out.letters.clear ( );
	out.nodes.clear ( );
	out.pages.clear ( );
	out.letters.add ( "fileIDguid", 10 );

	bool fine = unsealing_head ( reader ) && unsealing_objects ( reader ) && unsealing_beside ( reader );

	for ( int32_t i = 0; fine && i < reader.objects.count ( ); i++ )
		fine = unsealing_object ( reader, reader.objects [ i ] );

	if ( !fine )
		why = stock::text ( reader.wrong ? reader.wrong : "it is damaged" );

	return fine;

}

bool content::unsealing_head ( seal_reader& reader ) {

	int64_t held = stock::read_be32 ( reader.bytes + 4 );
	int64_t start = stock::read_be32 ( reader.bytes + 12 );

	reader.version = static_cast < int32_t > ( stock::read_be32 ( reader.bytes + 8 ) );
	reader.turned = reader.bytes [ 16 ] != 0;
	reader.at = UNSEALING_HEAD;

	if ( reader.version < UNSEALING_OLDEST )
		return unsealing_fail ( reader, "it was saved by a Unity older than 5" );

	if ( reader.version >= UNSEALING_LONG ) {

		held = static_cast < int64_t > ( stock::read_be64 ( reader.bytes + 24 ) );
		start = static_cast < int64_t > ( stock::read_be64 ( reader.bytes + 32 ) );
		reader.at = UNSEALING_HEAD_LONG;

	}

	if ( held > reader.size || start < reader.at || start > reader.size )
		return unsealing_fail ( reader, "it is cut short" );

	reader.start = start;

	while ( unsealing_has ( reader, 1 ) && reader.bytes [ reader.at ] )
		reader.at++;

	reader.at++;
	unsealing_take ( reader, 4 );

	bool told = unsealing_take ( reader, 1 ) != 0;
	int64_t count = unsealing_whole ( reader, 4 );

	if ( reader.wrong )
		return false;

	if ( !told )
		return unsealing_fail ( reader, "it comes out of a built game, whose files do not say what is in them" );

	if ( count < 0 || count > reader.size )
		return unsealing_fail ( reader, "it is damaged" );

	for ( int64_t i = 0; i < count; i++ )
		if ( !unsealing_type ( reader ) )
			return false;

	return true;

}

bool content::unsealing_type ( seal_reader& reader ) {

	seal_type made;

	made.kind = static_cast < int32_t > ( unsealing_whole ( reader, 4 ) );

	if ( reader.version >= 16 )
		made.stripped = unsealing_take ( reader, 1 ) != 0;

	if ( reader.version >= 17 )
		unsealing_take ( reader, 2 );

	int64_t hashes = made.kind < 0 || ( reader.version >= 16 && made.kind == UNSEALING_SCRIPT ) ? 32 : 16;

	if ( !unsealing_has ( reader, hashes ) )
		return false;

	reader.at += hashes;

	if ( !unsealing_fields ( reader, made ) )
		return false;

	if ( reader.version >= 21 ) {

		int64_t rests = unsealing_whole ( reader, 4 );

		if ( rests < 0 || !unsealing_has ( reader, rests * 4 ) )
			return unsealing_fail ( reader, "it is damaged" );

		reader.at += rests * 4;

	}

	reader.types.push ( made );

	return !reader.wrong;

}

bool content::unsealing_fields ( seal_reader& reader, seal_type& into ) {

	int64_t count = unsealing_whole ( reader, 4 );
	int64_t size = unsealing_whole ( reader, 4 );
	int64_t each = reader.version >= 19 ? 32 : 24;

	if ( reader.wrong || count <= 0 || size < 0 || count > UNSEALING_FIELDS_MOST - reader.fields.count ( ) || !unsealing_has ( reader, count * each + size ) )
		return unsealing_fail ( reader, "it is damaged" );

	int64_t words = reader.at + count * each;

	into.first = reader.fields.count ( );
	into.count = static_cast < int32_t > ( count );

	for ( int64_t i = 0; i < count; i++ ) {

		seal_field made;
		int64_t next = reader.at + each;

		unsealing_take ( reader, 2 );
		made.level = static_cast < uint8_t > ( unsealing_take ( reader, 1 ) );
		made.many = ( unsealing_take ( reader, 1 ) & 1 ) != 0;

		uint32_t type = static_cast < uint32_t > ( unsealing_take ( reader, 4 ) );
		uint32_t name = static_cast < uint32_t > ( unsealing_take ( reader, 4 ) );

		made.size = static_cast < int32_t > ( unsealing_whole ( reader, 4 ) );
		unsealing_take ( reader, 4 );
		made.flags = static_cast < uint32_t > ( unsealing_take ( reader, 4 ) );
		reader.at = next;

		if ( ( i == 0 ) != ( made.level == 0 ) || made.level >= SHEETS_DEEPEST || ( i > 0 && made.level > reader.fields.back ( ).level + 1 ) || !unsealing_word ( reader, type, words, size, made.type, made.type_size ) || !unsealing_word ( reader, name, words, size, made.name, made.name_size ) )
			return unsealing_fail ( reader, "it is damaged" );

		made.many = made.many || unsealing_called ( reader, made.type, made.type_size, "TypelessData" );
		reader.fields.push ( made );

	}

	int32_t open [ SHEETS_DEEPEST ];
	int32_t last = reader.fields.count ( );

	for ( int32_t& one : open )
		one = last;

	for ( int32_t i = last - 1; i >= into.first; i-- ) {

		int32_t level = reader.fields [ i ].level;

		reader.fields [ i ].end = open [ level ];

		for ( int32_t k = level; k < SHEETS_DEEPEST; k++ )
			open [ k ] = i;

	}

	for ( int32_t i = into.first; i < last; i++ )
		reader.fields [ i ].kind = unsealing_kind ( reader, reader.fields [ i ] );

	reader.at = words + size;

	return true;

}

bool content::unsealing_word ( seal_reader& reader, uint32_t place, int64_t words, int64_t size, int32_t& at, int32_t& length ) {

	bool shared = ( place & UNSEALING_SHARED ) != 0;
	int64_t from = place & ~UNSEALING_SHARED;
	int64_t most = shared ? UNSEALING_WORDS : size;
	const char* letters = shared ? unsealing_words : reinterpret_cast < const char* > ( reader.bytes ) + words;
	int64_t end = from;

	while ( end < most && letters [ end ] )
		end++;

	if ( end >= most )
		return false;

	at = reader.out.letters.count ( );
	length = static_cast < int32_t > ( end - from );
	reader.out.letters.add ( letters + from, length );

	return true;

}

content::seal_kind content::unsealing_kind ( const seal_reader& reader, const seal_field& field ) {

	const char* naturals [ 6 ] = { "bool", "char", "FileSize", "unsigned int", "unsigned short", "unsigned long long" };
	const char* letters = reader.out.letters.data ( ) + field.type;

	if ( unsealing_called ( reader, field.type, field.type_size, "string" ) )
		return seal_kind::WORDS;

	if ( field.type_size > 5 && stock::bytes_equal ( letters, "PPtr<", 5 ) )
		return seal_kind::LINK;

	if ( unsealing_called ( reader, field.type, field.type_size, "ManagedReferencesRegistry" ) )
		return seal_kind::OTHERS;

	if ( field.end > static_cast < int32_t > ( &field - reader.fields.data ( ) ) + 1 )
		return seal_kind::GROUP;

	if ( unsealing_called ( reader, field.type, field.type_size, "float" ) || unsealing_called ( reader, field.type, field.type_size, "double" ) )
		return seal_kind::REAL;

	for ( const char* one : naturals )
		if ( unsealing_called ( reader, field.type, field.type_size, one ) )
			return seal_kind::NATURAL;

	return field.type_size > 4 && stock::bytes_equal ( letters, "UInt", 4 ) ? seal_kind::NATURAL : seal_kind::WHOLE;

}

bool content::unsealing_objects ( seal_reader& reader ) {

	int64_t count = unsealing_whole ( reader, 4 );

	if ( count < 0 || count > reader.size )
		return unsealing_fail ( reader, "it is damaged" );

	for ( int64_t i = 0; i < count && !reader.wrong; i++ ) {

		seal_object made;

		unsealing_even ( reader );
		made.id = unsealing_whole ( reader, 8 );
		made.from = reader.version >= UNSEALING_LONG ? unsealing_whole ( reader, 8 ) : static_cast < int64_t > ( unsealing_take ( reader, 4 ) );
		made.size = static_cast < int64_t > ( unsealing_take ( reader, 4 ) );
		made.type = static_cast < int32_t > ( unsealing_whole ( reader, 4 ) );

		if ( reader.version < 16 ) {

			int32_t wanted = made.type;

			made.type = SHEETS_NONE;
			unsealing_take ( reader, 2 );

			for ( int32_t k = 0; k < reader.types.count ( ); k++ )
				if ( reader.types [ k ].kind == wanted )
					made.type = k;

		}

		if ( reader.version < 17 )
			unsealing_take ( reader, 2 );

		if ( reader.version == 15 || reader.version == 16 )
			made.stripped = unsealing_take ( reader, 1 ) != 0;

		if ( reader.wrong )
			return false;

		if ( made.type < 0 || made.type >= reader.types.count ( ) || made.from < 0 || made.from > reader.size - reader.start || made.size > reader.size - reader.start - made.from )
			return unsealing_fail ( reader, "it is damaged" );

		made.from += reader.start;
		made.stripped = made.stripped || reader.types [ made.type ].stripped;
		reader.objects.push ( made );

	}

	return !reader.wrong;

}

bool content::unsealing_beside ( seal_reader& reader ) {

	int64_t scripts = unsealing_whole ( reader, 4 );

	if ( scripts < 0 || scripts > reader.size )
		return unsealing_fail ( reader, "it is damaged" );

	for ( int64_t i = 0; i < scripts && !reader.wrong; i++ ) {

		unsealing_take ( reader, 4 );
		unsealing_even ( reader );
		unsealing_take ( reader, 8 );

	}

	int64_t count = unsealing_whole ( reader, 4 );

	if ( count < 0 || count > reader.size )
		return unsealing_fail ( reader, "it is damaged" );

	for ( int64_t i = 0; i < count && !reader.wrong; i++ ) {

		stock::writer made;

		for ( int32_t k = 0; k < 2; k++ ) {

			while ( unsealing_has ( reader, 1 ) && reader.bytes [ reader.at ] )
				reader.at++;

			reader.at++;

			if ( k == 1 )
				break;

			if ( !unsealing_has ( reader, 20 ) )
				return false;

			for ( int32_t b = 0; b < 16; b++ )
				made.hex ( static_cast < uint64_t > ( reader.bytes [ reader.at + b ] & 15 ), 1 ).hex ( static_cast < uint64_t > ( reader.bytes [ reader.at + b ] >> 4 ), 1 );

			reader.at += 20;

		}

		reader.beside.push ( made.take ( ) );

	}

	return !reader.wrong;

}

bool content::unsealing_object ( seal_reader& reader, const seal_object& from ) {

	const seal_type& type = reader.types [ from.type ];
	int64_t whole = reader.size;
	sheet_page made;

	made.id = from.id;
	made.type = type.kind < 0 ? UNSEALING_SCRIPT : type.kind;
	made.stripped = from.stripped;
	made.root = sheets_add ( reader.out, SHEETS_NONE );
	reader.out.nodes [ made.root ].kind = sheet_kind::MAP;

	int32_t body = sheets_add ( reader.out, made.root );

	reader.out.nodes [ body ].key = reader.fields [ type.first ].type;
	reader.out.nodes [ body ].key_size = reader.fields [ type.first ].type_size;
	reader.at = from.from;
	reader.size = from.from + from.size;
	reader.ended = false;
	reader.out.pages.push ( made );

	bool fine = unsealing_group ( reader, type.first, body );

	reader.size = whole;

	return fine;

}

bool content::unsealing_value ( seal_reader& reader, int32_t field, int32_t into ) {

	const seal_field& one = reader.fields [ field ];
	bool inner = field + 1 < one.end && reader.fields [ field + 1 ].many;
	bool fine = true;
	uint32_t flags = one.flags | ( inner ? reader.fields [ field + 1 ].flags : 0u );

	if ( reader.ended )
		return true;

	if ( reader.depth >= SHEETS_DEEPEST )
		return unsealing_fail ( reader, "it is nested too deeply" );

	reader.depth++;

	if ( one.kind == seal_kind::OTHERS )
		reader.ended = true;
	else if ( one.many || inner )
		fine = unsealing_list ( reader, one.many ? field : field + 1, into );
	else if ( one.kind == seal_kind::LINK )
		fine = unsealing_link ( reader, field, into );
	else if ( field + 1 < one.end )
		fine = unsealing_group ( reader, field, into );
	else
		unsealing_plain ( reader, one, into );

	reader.depth--;

	if ( ( flags & UNSEALING_ALIGNED ) != 0 )
		unsealing_even ( reader );

	return fine && !reader.wrong;

}

bool content::unsealing_list ( seal_reader& reader, int32_t field, int32_t into ) {

	int32_t data = field + 2;
	bool words = field > 0 && reader.fields [ field - 1 ].kind == seal_kind::WORDS;
	int64_t count = unsealing_whole ( reader, 4 );

	if ( reader.wrong || data >= reader.fields [ field ].end || count < 0 || count > reader.size - reader.at )
		return unsealing_fail ( reader, "it is damaged" );

	const seal_field& one = reader.fields [ data ];
	bool whole = data + 1 == one.end && ( one.size == 1 || ( ( one.kind == seal_kind::WHOLE || one.kind == seal_kind::NATURAL ) && ( one.size == 2 || one.size == 4 || one.size == 8 ) ) );

	if ( words || whole ) {

		if ( !words && count > ( reader.size - reader.at ) / one.size )
			return unsealing_fail ( reader, "it is damaged" );

		if ( words )
			unsealing_text ( reader, into, reinterpret_cast < const char* > ( reader.bytes ) + reader.at, static_cast < int32_t > ( count ) );
		else
			unsealing_hex ( reader, into, count * one.size, one.size );

		reader.at += words ? count : count * one.size;

		return !reader.wrong;

	}

	reader.out.nodes [ into ].kind = sheet_kind::LIST;

	for ( int64_t i = 0; i < count && !reader.ended; i++ ) {

		int64_t before = reader.at;

		if ( !unsealing_entry ( reader, data, sheets_add ( reader.out, into ) ) )
			return false;

		if ( reader.at == before && !reader.ended )
			return unsealing_fail ( reader, "it is damaged" );

	}

	return true;

}

bool content::unsealing_entry ( seal_reader& reader, int32_t field, int32_t into ) {

	int32_t first = field + 1;
	int32_t end = reader.fields [ field ].end;
	int32_t second = first < end ? reader.fields [ first ].end : end;
	int32_t inner = first + 1;
	bool named = first < end && second < end && reader.fields [ second ].end == end && unsealing_called ( reader, reader.fields [ field ].type, reader.fields [ field ].type_size, "pair" );
	bool words = named && reader.fields [ first ].kind == seal_kind::WORDS;
	bool wrapped = named && !words && inner < second && reader.fields [ inner ].kind == seal_kind::WORDS && reader.fields [ inner ].end == second;

	if ( !words && !wrapped )
		return unsealing_value ( reader, field, into );

	int32_t made = sheets_add ( reader.out, into );

	reader.out.nodes [ into ].kind = sheet_kind::MAP;

	if ( !unsealing_value ( reader, words ? first : inner, made ) )
		return false;

	sheet_node& key = reader.out.nodes [ made ];

	key.key = key.text;
	key.key_size = key.text_size;
	key.text = 0;
	key.text_size = 0;

	bool fine = unsealing_value ( reader, second, made );

	if ( ( reader.fields [ field ].flags & UNSEALING_ALIGNED ) != 0 )
		unsealing_even ( reader );

	return fine && !reader.wrong;

}

bool content::unsealing_group ( seal_reader& reader, int32_t field, int32_t into ) {

	reader.out.nodes [ into ].kind = sheet_kind::MAP;

	for ( int32_t at = field + 1; at < reader.fields [ field ].end && !reader.ended; at = reader.fields [ at ].end ) {

		int32_t made = sheets_add ( reader.out, into );

		if ( reader.out.nodes.count ( ) > UNSEALING_NODES_MOST )
			return unsealing_fail ( reader, "it is larger than Lathe takes" );

		reader.out.nodes [ made ].key = reader.fields [ at ].name;
		reader.out.nodes [ made ].key_size = reader.fields [ at ].name_size;

		if ( !unsealing_value ( reader, at, made ) )
			return false;

	}

	return true;

}

bool content::unsealing_link ( seal_reader& reader, int32_t field, int32_t into ) {

	int32_t file = field + 1;
	int32_t end = reader.fields [ field ].end;
	int32_t path = file < end ? reader.fields [ file ].end : end;

	if ( path >= end || reader.fields [ file ].size != 4 || ( reader.fields [ path ].size != 4 && reader.fields [ path ].size != 8 ) )
		return unsealing_fail ( reader, "it is damaged" );

	int64_t from = unsealing_whole ( reader, 4 );
	int64_t id = unsealing_whole ( reader, reader.fields [ path ].size );
	stock::text words = stock::writer ( ).number ( id ).take ( );

	if ( reader.wrong || from < 0 || from > reader.beside.count ( ) )
		return unsealing_fail ( reader, "it is damaged" );

	reader.out.nodes [ into ].kind = sheet_kind::MAP;

	int32_t made = unsealing_named ( reader, into, "fileID" );

	unsealing_text ( reader, made, words.get ( ), words.size ( ) );

	if ( from == 0 )
		return !reader.wrong;

	const stock::text& other = reader.beside [ static_cast < int32_t > ( from - 1 ) ];

	made = unsealing_named ( reader, into, "guid" );
	unsealing_text ( reader, made, other.get ( ), other.size ( ) );

	return !reader.wrong;

}

void content::unsealing_plain ( seal_reader& reader, const seal_field& field, int32_t into ) {

	stock::writer words;

	if ( field.size <= 0 )
		return;

	if ( field.size != 1 && field.size != 2 && field.size != 4 && field.size != 8 ) {

		if ( unsealing_has ( reader, field.size ) )
			reader.at += field.size;

		return;

	}

	if ( field.kind == seal_kind::REAL && field.size >= 4 ) {

		uint64_t bits = unsealing_take ( reader, field.size );

		if ( field.size == 4 )
			words.real ( __builtin_bit_cast ( float, static_cast < uint32_t > ( bits ) ) );
		else
			words.real ( __builtin_bit_cast ( double, bits ) );

	} else if ( field.kind == seal_kind::NATURAL ) {

		words.natural ( unsealing_take ( reader, field.size ) );

	} else {

		words.number ( unsealing_whole ( reader, field.size ) );

	}

	unsealing_text ( reader, into, words.get ( ), words.size ( ) );

}

void content::unsealing_text ( seal_reader& reader, int32_t into, const char* letters, int32_t size ) {

	if ( reader.out.letters.count ( ) > SHEETS_SIZE_MOST - size ) {

		unsealing_fail ( reader, "it is larger than Lathe takes" );
		return;

	}

	reader.out.nodes [ into ].text = reader.out.letters.count ( );
	reader.out.nodes [ into ].text_size = size;
	reader.out.letters.add ( letters, size );

}

void content::unsealing_hex ( seal_reader& reader, int32_t into, int64_t count, int32_t step ) {

	const char* digits = "0123456789abcdef";
	int32_t at = reader.out.letters.count ( );

	if ( count > ( SHEETS_SIZE_MOST - at ) / 2 ) {

		unsealing_fail ( reader, "it is larger than Lathe takes" );
		return;

	}

	reader.out.nodes [ into ].text = at;
	reader.out.nodes [ into ].text_size = static_cast < int32_t > ( count * 2 );
	reader.out.letters.resize ( at + static_cast < int32_t > ( count * 2 ) );

	for ( int64_t i = 0; i < count; i++ ) {

		uint8_t one = reader.bytes [ reader.at + ( reader.turned ? i / step * step + step - 1 - i % step : i ) ];

		reader.out.letters [ at + static_cast < int32_t > ( i * 2 ) ] = digits [ one >> 4 ];
		reader.out.letters [ at + static_cast < int32_t > ( i * 2 + 1 ) ] = digits [ one & 15 ];

	}

}

int32_t content::unsealing_named ( seal_reader& reader, int32_t into, const char* name ) {

	int32_t made = sheets_add ( reader.out, into );
	bool file = name [ 0 ] == 'f';

	reader.out.nodes [ made ].key = file ? 0 : 6;
	reader.out.nodes [ made ].key_size = file ? 6 : 4;

	return made;

}

bool content::unsealing_called ( const seal_reader& reader, int32_t at, int32_t size, const char* name ) {

	return size == stock::length ( name ) && stock::bytes_equal ( reader.out.letters.data ( ) + at, name, size );

}

uint64_t content::unsealing_take ( seal_reader& reader, int32_t size ) {

	uint64_t made = 0;

	if ( !unsealing_has ( reader, size ) )
		return 0;

	for ( int32_t i = 0; i < size; i++ )
		made |= static_cast < uint64_t > ( reader.bytes [ reader.at + ( reader.turned ? size - 1 - i : i ) ] ) << ( i * 8 );

	reader.at += size;

	return made;

}

int64_t content::unsealing_whole ( seal_reader& reader, int32_t size ) {

	int32_t spare = 64 - size * 8;

	return static_cast < int64_t > ( unsealing_take ( reader, size ) << spare ) >> spare;

}

bool content::unsealing_has ( seal_reader& reader, int64_t size ) {

	return ( size >= 0 && size <= reader.size - reader.at ) || unsealing_fail ( reader, "it is cut short" );

}

void content::unsealing_even ( seal_reader& reader ) {

	reader.at = stock::min ( ( reader.at + 3 ) & ~3ll, reader.size );

}

bool content::unsealing_fail ( seal_reader& reader, const char* wrong ) {

	if ( !reader.wrong )
		reader.wrong = wrong;

	return false;

}