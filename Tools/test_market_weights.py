"""Run the market job and journal pin in their shared C++ scope, without Unreal."""
from pathlib import Path
from tempfile import TemporaryDirectory

from test_banks import run_suite


def test_market_weights():
    source = Path(__file__).resolve().parents[1] / 'Unreal/Source/Witness'

    def extract(file, start, end):
        text = (source / (file + '.inl')).read_text(encoding='utf-8')
        i = text.index(start)
        return text[i:text.index(end, i)]

    # Keep a conflicting name in scope even if the prop is renamed. Both
    # production lookups must still select the job, never the mesh index.
    code = r'''
#include <cstdio>
#include <cwchar>
#include <iterator>
using TCHAR=wchar_t;
#define TEXT(x) L##x
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"Market check failed: %s\n",#x);return 1;}}while(false)
#include "Banks.inl"
#include "MissionHours.inl"
struct FVector { double X,Y,Z; bool operator==(const FVector&) const=default; };
namespace Shore {
    struct FStop { FVector Where; const TCHAR *Goal,*Verb; int Range; };
    constexpr FStop Stops[2]={};
}
''' + extract('BanksPlaces', 'namespace Banks', 'static const TCHAR* const StoryHead') + r'''
}
struct PropShadow { enum { Scales=4 }; };
struct Scene : PropShadow {
    Banks::FStory Tale;
    Banks::FFisher Fisher;
    Banks::FValley Valley;
    struct { bool Aboard=false; FVector Pos{}; } Lake;
    int At=3;
    bool CloseTo(const Shore::FStop& Stop)const{return &Stop==&Banks::Lane[At];}
    enum { TradeThread=1 };
''' + extract('MarketRuntime', 'enum EStock', ';') + ';\n' + extract(
        'BanksActions', 'int AvailableJob()', 'int Nearby()') + extract(
        'AtlasRuntime', 'struct FInkSpot', '// Stable IDs') + r'''
    FInkSpot PinAt(int ID)const {
        using namespace Banks;
''' + extract('AtlasRuntime', 'if(ID>=96 && ID<100)', 'if((ID>=100') + r'''
        return {};
    }
};
int main() {
    Scene Town;
    auto& S=Town.Tale;
    S.Stage=Banks::Market; S.Day=4; S.Minute=480;
    const int Job=Town.AvailableJob();
    CHECK(Job==1 && Job==Banks::Scales && S.CanWork(Job));
    const auto Pin=Town.PinAt(96+Job);
    CHECK(Pin.Foot==Banks::Lane[3].Where && !Pin.Done && Pin.Hours.Open(S));
    CHECK(!std::wcscmp(Pin.Name,L"Sort the market weights"));
    S.Day=6;
    CHECK(!S.CanWork(Job) && !Pin.Hours.Open(S));
    S.Day=7;
    const int Purse=S.Coins;
    S.Work(Job);
    CHECK(S.Coins>Purse && S.News==1 && !S.CanWork(Job) && Town.PinAt(97).Done);
    Town.At=4;
    CHECK(Town.AvailableJob()==Banks::Letters && Town.PinAt(98).Foot==Banks::Lane[4].Where);
    std::puts("Market weights passed: job 1, pin 97, Sabbath, wages, neighboring copyist.");
}
'''
    with TemporaryDirectory(prefix='witness-market-') as folder:
        (Path(folder) / 'weights.cpp').write_text(code, encoding='utf-8')
        run_suite('weights', source_dir=folder)


if __name__ == '__main__':
    test_market_weights()
