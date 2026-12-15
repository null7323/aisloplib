#include "Extension/Algorithms/StringParseClassics.h"
#include "tests/Round220Vectors.h"
#include <cstdio>
using namespace ASL;
using S=Algorithms::StringParseClassics;
static int checksum(const String& s){int t=0;for(SizeType i=0;i<s.Length();++i)t+=(unsigned char)s[i];return t;}
int main(){
  int f=0;
  for(const auto& c:Test::AtoiCases){bool ok=false;auto g=S::ParseInteger(StringView(c.text),&ok);
    if((ok?1:0)!=c.ok||g!=c.expected){printf("ATOI [%s] ok=%d/%d got=%d exp=%d\n",c.text,ok?1:0,c.ok,g,c.expected);++f;}}
  printf("ATOI FAIL=%d\n",f);
  int f2=0;
  for(const auto& c:Test::SayCases){auto s=S::CountAndSay((SizeType)c.n);
    if((int)s.Length()!=c.length||checksum(s)!=c.checksum){printf("SAY n=%d len=%zu/%d sum=%d/%d\n",c.n,s.Length(),c.length,checksum(s),c.checksum);++f2;}}
  printf("SAY FAIL=%d\n",f2);
  int f3=0;
  for(const auto& c:Test::MulCases){auto s=S::MultiplyStrings(StringView(c.a),StringView(c.b));
    if(s!=StringView(c.product)){printf("MUL %s*%s got=%s exp=%s\n",c.a,c.b,s.Data(),c.product);++f3;}}
  printf("MUL FAIL=%d\n",f3);
  int f4=0;
  for(const auto& c:Test::ShpCases){auto g=S::ShortestPalindromeLength(StringView(c.text));
    if((int)g!=c.expected){printf("SHP [%s] got=%zu exp=%d\n",c.text,g,c.expected);++f4;}}
  printf("SHP FAIL=%d\n",f4);
  int f5=0;
  for(const auto& c:Test::CmpCases){auto g=S::CompressLength(StringView(c.text));
    if((int)g!=c.expected){printf("CMP [%s] got=%zu exp=%d\n",c.text,g,c.expected);++f5;}}
  printf("CMP FAIL=%d\n",f5);
  return (f+f2+f3+f4+f5)==0?0:1;
}
