#pragma once
#include <string>
namespace Tomb {
float MeasureUiText(const std::wstring& text,const std::wstring& locale,float capitalHeight);
unsigned LanguageIndex(const std::wstring& locale);
const wchar_t* LanguageCode(unsigned index);
const wchar_t* LanguageNameKey(unsigned index);
std::wstring Localized(const wchar_t* key,const std::wstring& locale);
std::wstring LocalizedNumber(const wchar_t* key,const std::wstring& locale,int number);
std::wstring LocalizedCount(const wchar_t* prefix,const std::wstring& locale,int number);
}
