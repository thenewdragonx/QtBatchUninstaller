#pragma once
#include "removalpolicy.h"
struct BatchStats {
 unsigned removed=0, cancelled=0, failed=0;
 bool record(RemovalResult r){switch(r){case RemovalResult::Removed: ++removed;break;case RemovalResult::Cancelled:++cancelled;break;case RemovalResult::Failed:++failed;break;default:return false;}return true;}
 unsigned done() const{return removed+cancelled+failed;}
};
