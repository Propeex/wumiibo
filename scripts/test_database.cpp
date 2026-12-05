#include "../wumiibohelper/source/Utils/DatabaseSchema.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
using Utils::Updates::ValidateDb;
int main(){
    std::ifstream in("wumiibohelper/romfs/database.json");
    std::string data((std::istreambuf_iterator<char>(in)),{});
    DynamicJsonDocument d(2*1024*1024);uint32_t version=0;
    assert(ValidateDb(data,d,version)&&version==4);
    assert(d["gameids"]["animal-crossing-new-leaf"].is<JsonArray>());
    assert(d["amiibos"]["animal-crossing-new-leaf"].size()>=506&&d["amiibos"]["animal-crossing-new-leaf"].size()<=511);
    assert(d["amiibos"]["mario-sports-superstars"].size()==90);
    assert(d["titles"].size()==160);
    assert(d["names"].size()>=700);
    auto invalid=[&](auto change){assert(ValidateDb(data,d,version));change(d);std::string s;serializeJson(d,s);assert(!ValidateDb(s,d,version));};
    invalid([](auto& d){d["schema"]=99;});
    invalid([](auto& d){d["gameids"]["animal-crossing-new-leaf"].add("0x0004000000086500");});
    invalid([](auto& d){d["amiibos"]["animal-crossing-new-leaf"][0][1]="bad";});
    invalid([](auto& d){d["names"]["0xffffffffffffffff"]="bad";});
    invalid([](auto& d){d["titles"]["ffffffffffffffff"]="bad";});
    assert(!ValidateDb(data.substr(0,data.size()/2),d,version));
    std::cout<<"Database schema and invalid update tests passed\n";
}
