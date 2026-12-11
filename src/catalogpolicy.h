#pragma once
#include <cstdint>
#include <limits>
constexpr bool descendingKnown(std::int64_t a,std::int64_t b){return a>=0 && (b<0 || a>b);}
constexpr bool matchesState(int mode,bool removed){return mode==0 || (mode==1&&!removed) || (mode==2&&removed);}
struct SizeSummary { std::int64_t bytes=0; int count=0,unknown=0; void add(std::int64_t n){++count;if(n<0 || n>std::numeric_limits<std::int64_t>::max()-bytes)++unknown;else bytes+=n;} };
