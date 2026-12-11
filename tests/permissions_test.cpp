#include "permissionpolicy.h"
#include <iostream>
int main(){
 int count=0;
 for(int i=0;i<32;++i){
  PermissionPolicy p{bool(i&1),bool(i&2),bool(i&4),bool(i&8),bool(i&16)};
  const bool load=!p.android||(p.accepted&&p.context&&p.visibility);
  if(p.needsIntro()!=(p.android&&!p.accepted) || p.canLoad()!=load ||
     p.canRequestDeletion()!=(p.android&&load&&p.deletion)) return 1;
  ++count;
 }
 std::cout << count << " permission combinations passed\n";
}
