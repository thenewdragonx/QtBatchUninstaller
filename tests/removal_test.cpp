#include "removalpolicy.h"
int main(){for(int i=-100;i<=100;++i){auto r=decodeRemoval(i);if((r==RemovalResult::Removed)!=(i==1))return 1;if((r==RemovalResult::Pending)!=(i==0))return 2;if((r==RemovalResult::Cancelled)!=(i==2))return 3;}return 0;}
