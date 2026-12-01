#include "UI/Localization.h"
#include "UI/OriginalStrings.h"
#include "Rendering/OriginalFont.h"
#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <iterator>
namespace Tomb {
const wchar_t* LanguageCode(unsigned index){return OriginalStrings::Languages[index<10?index:0];}
const wchar_t* LanguageNameKey(unsigned index){
    static const wchar_t* const names[]={L"str.language.english",L"str.language.russian",L"str.language.german",
        L"str.language.french",L"str.language.spanish",L"str.language.portuguese",L"str.language.italian",
        L"str.language.japanese",L"str.language.chinese",L"str.language.korean"};
    return names[index<10?index:0];
}
float MeasureUiText(const std::wstring& text,const std::wstring& locale,float size) {
    const auto language=LanguageIndex(locale);const unsigned preferred=language==7||language==8?1:language==9?2:0;
    float width=0,maximum=0;
    for(auto code:text) {
        if(code==L'\n'){maximum=std::max(maximum,width);width=0;continue;}
        if(code==L'\r')continue;if(code==160)code=L' ';
        const OriginalFont::Glyph* glyph=nullptr;unsigned family=0;
        for(unsigned attempt=0;attempt<3&&!glyph;++attempt) {
            family=(preferred+attempt)%3;const auto& face=OriginalFont::Families[family];
            const auto end=face.glyphs+face.count;
            const auto found=std::lower_bound(face.glyphs,end,unsigned(code),[](const OriginalFont::Glyph& g,unsigned c){return g.code<c;});
            if(found!=end&&found->code==unsigned(code))glyph=found;
        }
        if(glyph)width+=glyph->advance*size/OriginalFont::Families[family].capHeight;
    }
    return std::max(width,maximum);
}
unsigned LanguageIndex(const std::wstring& locale) {
    std::wstring code=locale;
    std::transform(code.begin(),code.end(),code.begin(),[](wchar_t c){return std::towlower(c);});
    for(unsigned i=0;i<10;++i) {
        const std::wstring prefix=std::wstring(OriginalStrings::Languages[i]).substr(0,2);
        if(code==prefix||code.compare(0,3,prefix+L"-")==0)return i;
    }
    return 0;
}
std::wstring Localized(const wchar_t* key,const std::wstring& locale) {
    const auto begin=std::begin(OriginalStrings::Entries),end=std::end(OriginalStrings::Entries);
    const auto entry=std::lower_bound(begin,end,key,[](const OriginalStrings::Entry& e,const wchar_t* k){return std::wcscmp(e.key,k)<0;});
    if(entry==end||std::wcscmp(entry->key,key)!=0)return key;
    const auto value=entry->values[LanguageIndex(locale)];
    return value[0]?value:entry->values[0];
}
std::wstring LocalizedNumber(const wchar_t* key,const std::wstring& locale,int number) {
    auto value=Localized(key,locale);
    size_t pos=0;
    const auto text=std::to_wstring(number);
    while((pos=value.find(L"{0}",pos))!=std::wstring::npos){value.replace(pos,3,text);pos+=text.size();}
    return value;
}
std::wstring LocalizedCount(const wchar_t* prefix,const std::wstring& locale,int number) {
    int form=number==1?1:2;
    if(LanguageIndex(locale)==1) {
        const int last=number%10,lastTwo=number%100;
        form=lastTwo>=11&&lastTwo<=19?5:last==1?1:last>=2&&last<=4?2:5;
    }
    const auto key=std::wstring(prefix)+L"."+std::to_wstring(form);
    return LocalizedNumber(key.c_str(),locale,number);
}
}
