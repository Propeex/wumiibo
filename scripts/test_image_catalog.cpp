#include "../wumiibohelper/source/Utils/ImageCatalog.hpp"
#include <cassert>
int main(){
 using namespace Utils::Images;
 std::string ref;std::vector<Entry> entries;
 const std::string header="WKRIMG1 "+std::string(40,'a')+"\n";
 const std::string row="0000000000000002.t3x 123 "+std::string(64,'b')+" 100\n";
 assert(Parse(header+row,ref,entries)&&entries.size()==1&&entries[0].offset==100);
 assert(AllPresent(entries,{"0000000000000002.t3x"}));
 assert(!AllPresent(entries,{"0000000000000003.t3x"})); // equal count but wrong name
 assert(AllPresent(entries,{"0000000000000002.t3x","0000000000000003.t3x"})); // retain extra resources
 assert(!AllPresent(entries,{}));
 assert(!Parse(header+row+row,ref,entries));
 assert(!Parse(header+"../evil.t3x 123 "+std::string(64,'b')+" 100\n",ref,entries));
 assert(!Parse(header+"0000000000000002.t3x 123 "+std::string(64,'b')+" 28967800\n",ref,entries));
 assert(!Parse(header+"0000000000000002.t3x 123 "+std::string(64,'b')+" -1\n",ref,entries));
}
