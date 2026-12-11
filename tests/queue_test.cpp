#include "queue.h"
#include <cstdlib>
#include <iostream>
#define CHECK(x) do {if(!(x)){std::cerr<<#x<<'\n';return 1;}}while(false)
int main(){Queue q; CHECK(!q.start({})); CHECK(!q.current()); CHECK(q.start({"a","b","a",""})); CHECK(q.total()==2); CHECK(!q.start({"c"})); CHECK(!q.complete("b")); CHECK(q.done()==0); CHECK(q.complete("a")); CHECK(q.current()=="b"); CHECK(q.complete("b")); CHECK(!q.running()); CHECK(!q.complete("b")); for(int n:{100,500,1000}){std::vector<std::string> ids; for(int i=0;i<n;++i)ids.push_back(std::to_string(i)); CHECK(q.start(ids)); for(auto& id:ids)CHECK(q.complete(id)); CHECK(q.done()==size_t(n)); CHECK(!q.running());} }
