#include "catalogpolicy.h"
#include <iostream>
int main(){for(auto a:{-1,0,1,100})for(auto b:{-1,0,1,100}){if(descendingKnown(a,b)!=(a>=0&&(b<0||a>b)))return 1;}for(int m=0;m<3;++m)for(bool r:{false,true})if(matchesState(m,r)!=(m==0||(m==1&&!r)||(m==2&&r)))return 2;SizeSummary s;for(int i=0;i<5000;++i)s.add(i%2?1024:-1);if(s.count!=5000||s.unknown!=2500||s.bytes!=2560000)return 3;SizeSummary t;t.add(INT64_MAX);t.add(1);if(t.bytes!=INT64_MAX||t.unknown!=1)return 4;}
