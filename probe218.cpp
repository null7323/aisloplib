#include "ASL/Algorithms/SegmentTree.h"
#include "tests/Round218Vectors.h"
#include <cstdio>
using namespace ASL;
int main(){
  int f=0;
  for(const auto& c:Test::SegCases){
    Int64 init[10]; for(int i=0;i<10;++i) init[i]=c.initial[i];
    Algorithms::SegmentTree t(init,(SizeType)c.size);
    for(int i=0;i<c.opCount;++i){const auto&op=c.ops[i];long long got=0;
      if(op.kind==0) t.AddRange((SizeType)op.a,(SizeType)op.b,(Int64)op.value);
      else if(op.kind==1) got=(long long)t.RangeSum((SizeType)op.a,(SizeType)op.b);
      else if(op.kind==2) got=(long long)t.RangeMinimum((SizeType)op.a,(SizeType)op.b);
      else got=(long long)t.RangeMaximum((SizeType)op.a,(SizeType)op.b);
      if(got!=op.expected){printf("SEG i=%d k=%d got=%lld exp=%lld\n",i,op.kind,got,op.expected);++f;break;}}
  }
  printf("SEG FAIL=%d\n",f);
  int f2=0;
  for(const auto& c:Test::SegAsgCases){Algorithms::SegmentTreeAssign t((SizeType)c.size);
    for(int i=0;i<c.opCount;++i){const auto&op=c.ops[i];long long got=0;
      if(op.kind==0) t.AssignRange((SizeType)op.a,(SizeType)op.b,(Int64)op.value);
      else got=(long long)t.RangeSum((SizeType)op.a,(SizeType)op.b);
      if(got!=op.expected){printf("ASG i=%d k=%d got=%lld exp=%lld\n",i,op.kind,got,op.expected);++f2;break;}}
  }
  printf("ASG FAIL=%d\n",f2);
  return (f+f2)==0?0:1;
}
