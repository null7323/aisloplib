#include "Extension/Algorithms/MonotonicWindowClassics.h"
#include "tests/Round219Vectors.h"
#include <cstdio>
using namespace ASL;
using W=Algorithms::MonotonicWindowClassics;
int main(){
  int f=0;
  for(const auto& c:Test::SkKCases){auto g=W::ShortestSubarraySumAtLeastK(c.values,(SizeType)c.count,c.target);
    if(g!=c.expected){printf("SK got=%d exp=%d\n",g,c.expected);++f;}}
  printf("SK FAIL=%d\n",f);
  int f2=0;
  for(const auto& c:Test::AdCases){auto g=W::LongestSubarrayAbsDiffLimit(c.values,(SizeType)c.count,c.limit);
    if((int)g!=c.expected){printf("AD got=%zu exp=%d\n",g,c.expected);++f2;}}
  printf("AD FAIL=%d\n",f2);
  int f3=0;
  for(const auto& c:Test::LrKCases){auto g=W::LongestRepeatingCharReplacement(StringView(c.text),(SizeType)c.k);
    if((int)g!=c.expected){printf("LR %s got=%zu exp=%d\n",c.text,g,c.expected);++f3;}}
  printf("LR FAIL=%d\n",f3);
  int f4=0;
  for(const auto& c:Test::MoCases){auto g=W::MaxConsecutiveOnesIII(c.values,(SizeType)c.count,(SizeType)c.flips);
    if((int)g!=c.expected){printf("MO got=%zu exp=%d\n",g,c.expected);++f4;}}
  printf("MO FAIL=%d\n",f4);
  return (f+f2+f3+f4)==0?0:1;
}
