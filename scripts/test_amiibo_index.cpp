#include "../source/AmiiboIndex.h"
#include <cassert>
#include "../source/IndexGlyphs.h"
#include <cstring>
int main(){
 using namespace AmiiboIndex;
 assert(Group("쭈니")==8);assert(Group("까미")==0);assert(Group("Mario")==26);
 assert(Group("apple")==14);assert(Group("1")==40);
 assert(Hit(0,294,20)==0);assert(Hit(0,294,189)==13);
 assert(Hit(1,294,20)==14);assert(Hit(2,294,20)==27);assert(Hit(2,294,189)==40);
 assert(Hit(0,279,20)==-1);assert(Header(300,10));
 char n[81];DisplayName("쭈니.bin",n,sizeof(n));assert(!strcmp(n,"쭈니"));
 DisplayName("마리오 [0000000000000002-2].bin",n,sizeof(n));assert(!strcmp(n,"마리오"));
 DisplayName("링크 [시간의 오카리나].bin",n,sizeof(n));assert(!strcmp(n,"링크 [시간의 오카리나]"));
 assert(Series(0x0214000100e40502ULL)==5);
 for(int i=0;i<14;++i){
   assert(Group(Label(i))==i);
   unsigned ink=0;
   for(int y=0;y<INDEX_GLYPH_SIDE;++y){assert(index_glyphs[i][y]<1024);ink|=index_glyphs[i][y];}
   assert(ink!=0);
   for(int j=0;j<i;++j)assert(memcmp(index_glyphs[i],index_glyphs[j],sizeof(index_glyphs[i]))!=0);
 }
 assert(!strcmp(PageLabel(0),"KR"));
 assert(Excluded(0x0004000000086500ULL,0x0013000002660102ULL));
 assert(!Excluded(0x0004000000086500ULL,0x02f1000101450502ULL));
 assert(!Excluded(0x0004000000188900ULL,0x0013000002660102ULL));
}
