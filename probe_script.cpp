#include "ASL/Scripting/ScriptEngine.h"
#include <cstdio>
using namespace ASL; using namespace ASL::Scripting;
int main(){
  ScriptEngine e;
  auto dump=[](const char* tag, ScriptResult& r){ std::printf("%s ok=%d", tag, r.Success?1:0);
     if(r.Success && r.Value.IsNumber()) std::printf(" num=%.1f", r.Value.AsNumber());
     if(!r.Error.IsEmpty()) std::printf(" err=%s", r.Error.CStr()); std::printf("\n"); };
  ScriptResult r1; e.Run(ScriptLanguage::JavaScript, String("1+2"), r1); dump("js-expr", r1);
  ScriptResult r2; e.Run(ScriptLanguage::Lua, String("return 1+2"), r2); dump("lua-expr", r2);
  ScriptResult r3; e.Run(ScriptLanguage::JavaScript, String("var a=2; a*3"), r3); dump("js-stmt", r3);
}
