#pragma once
#include <vector>
#include <string>
#include <algorithm>
namespace Tomb {
// DataManager storyStages / PlayerPrefs totm_kstst: space-separated stars[:prize].
// Public stage numbers are one-based; the iOS methods use zero-based indices.
class StoryProgress {
public:
    static const int StageCount=200;
    StoryProgress():entries(1) {}
    int LastUnlocked() const {return std::min(int(StageCount),int(entries.size()));}
    bool Finished() const {return entries.size()>StageCount;}
    int Stars(int stage) const {return Valid(stage)?entries[stage-1].stars:0;}
    bool PrizeClaimed(int stage) const {return Valid(stage)&&entries[stage-1].prize;}
    int TotalStars() const {int total=0;for(const auto& entry:entries)total+=entry.stars;return total;}
    bool Complete(int stage,int stars) {
        if(!Valid(stage)||stage>StageCount)return false;
        auto& entry=entries[stage-1];const int best=std::max(entry.stars,std::min(3,std::max(0,stars)));
        bool changed=best!=entry.stars;entry.stars=best;
        // The original appends a zero even after the final stage (completion sentinel).
        if(stage==int(entries.size())){entries.push_back(Entry());changed=true;}
        return changed;
    }
    bool ClaimPrize(int stage) {
        if(!Valid(stage)||stage>StageCount||entries[stage-1].prize)return false;
        entries[stage-1].prize=true;return true;
    }
    void ImportUnlocked(int stage) {entries.resize(std::max(1,std::min(int(StageCount),stage)));}
    std::wstring Serialize() const {
        std::wstring text;
        for(const auto& entry:entries) {
            if(!text.empty())text+=L' ';
            text+=wchar_t(L'0'+entry.stars);
            if(entry.prize)text+=L":1";
        }
        return text;
    }
    bool Restore(const std::wstring& text) {
        if(text.empty()||text.size()>StageCount*4+1)return false;
        std::vector<Entry> restored;size_t pos=0;
        while(pos<text.size()) {
            const wchar_t digit=text[pos++];if(digit<L'0'||digit>L'3')return false;
            Entry entry;entry.stars=digit-L'0';
            if(pos<text.size()&&text[pos]==L':') {
                if(++pos>=text.size()||(text[pos]!=L'0'&&text[pos]!=L'1'))return false;
                entry.prize=text[pos++]==L'1';
            }
            restored.push_back(entry);
            if(restored.size()>StageCount+1)return false;
            if(pos==text.size())break;
            if(text[pos++]!=L' '||pos==text.size())return false;
        }
        if(restored.size()==StageCount+1&&(restored.back().stars||restored.back().prize))return false;
        entries.swap(restored);return true;
    }
private:
    struct Entry {int stars=0;bool prize=false;};
    bool Valid(int stage) const {return stage>=1&&stage<=int(entries.size());}
    std::vector<Entry> entries;
};
}
