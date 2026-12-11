#include "queue.h"
#include "batchstats.h"
#define CHECK(x) if(!(x))return 1;
int main(){for(int n:{10,100,500,1000}){Queue q;BatchStats s;std::vector<std::string> ids;for(int i=0;i<n;++i)ids.push_back(std::to_string(i));CHECK(q.start(ids));for(int i=0;i<n;++i){CHECK(q.current()==ids[i]);CHECK(s.record(decodeRemoval(1+i%3)));CHECK(q.complete(ids[i]));CHECK(s.done()==q.done());}CHECK(!q.running());CHECK(s.done()==unsigned(n));CHECK(!s.record(RemovalResult::Pending));CHECK(q.start(ids));CHECK(q.complete(ids[0]));q.stop();CHECK(!q.current());CHECK(q.done()==1);CHECK(!q.complete(ids[1]));CHECK(q.start(ids));CHECK(q.done()==0);}}
