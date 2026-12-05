#include "../source/KoreanSearch.h"
#include <cassert>
int main(){
    using KoreanSearch::Match;
    assert(Match("쭈니.bin","ㅉㄴ"));
    assert(Match("부케","ㅂㅋ"));
    assert(Match("부케","부ㅋ"));
    assert(Match("병태","ᄇᄐ"));
    assert(Match("Mario.bin","MARIO"));
    assert(Match("슈퍼 마리오","마리"));
    assert(!Match("부케","ㅂㅌ"));
    assert(!Match("부케","부타"));
    assert(!Match("Mario","MarioX"));
    assert(Match("",""));
}
