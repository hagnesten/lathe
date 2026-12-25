#include "gui/languages/tongues/tongues.h"
#include "stock/strings/text/text.h"

constinit const gui::tongue_row gui::tongues_table [ TONGUES_COUNT ] = {
	{ "ar", "Arabic", "العربية" },
	{ "bg", "Bulgarian", "Български" },
	{ "bn", "Bengali", "বাংলা" },
	{ "ca", "Catalan", "Català" },
	{ "cs", "Czech", "Čeština" },
	{ "da", "Danish", "Dansk" },
	{ "de", "German", "Deutsch" },
	{ "el", "Greek", "Ελληνικά" },
	{ "en", "English", "English" },
	{ "es", "Spanish", "Español" },
	{ "es-419", "Spanish, Latin America", "Español de Latinoamérica" },
	{ "et", "Estonian", "Eesti" },
	{ "fa", "Persian", "فارسی" },
	{ "fi", "Finnish", "Suomi" },
	{ "fr", "French", "Français" },
	{ "he", "Hebrew", "עברית" },
	{ "hi", "Hindi", "हिन्दी" },
	{ "hr", "Croatian", "Hrvatski" },
	{ "hu", "Hungarian", "Magyar" },
	{ "id", "Indonesian", "Bahasa Indonesia" },
	{ "it", "Italian", "Italiano" },
	{ "ja", "Japanese", "日本語" },
	{ "ko", "Korean", "한국어" },
	{ "lt", "Lithuanian", "Lietuvių" },
	{ "lv", "Latvian", "Latviešu" },
	{ "nb", "Norwegian", "Norsk bokmål" },
	{ "nl", "Dutch", "Nederlands" },
	{ "pl", "Polish", "Polski" },
	{ "pt-BR", "Portuguese, Brazil", "Português do Brasil" },
	{ "pt-PT", "Portuguese, Portugal", "Português de Portugal" },
	{ "ro", "Romanian", "Română" },
	{ "ru", "Russian", "Русский" },
	{ "sk", "Slovak", "Slovenčina" },
	{ "sl", "Slovenian", "Slovenščina" },
	{ "sr", "Serbian", "Српски" },
	{ "sv", "Swedish", "Svenska" },
	{ "th", "Thai", "ไทย" },
	{ "tr", "Turkish", "Türkçe" },
	{ "uk", "Ukrainian", "Українська" },
	{ "vi", "Vietnamese", "Tiếng Việt" },
	{ "zh-Hans", "Chinese, simplified", "简体中文" },
	{ "zh-Hant", "Chinese, traditional", "繁體中文" }
};

const gui::tongue_row* gui::tongues_find ( const char* code ) {

	for ( const tongue_row& one : tongues_table )
		if ( code && stock::equal_folded ( one.code, code ) )
			return &one;

	return nullptr;

}