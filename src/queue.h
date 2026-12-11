#pragma once
#include <vector>
#include <string>
#include <unordered_set>
#include <optional>
class Queue {
 std::vector<std::string> ids; size_t pos=0; bool active=false;
public:
 bool start(const std::vector<std::string>& input) {
  if(active) return false;
  ids.clear(); pos=0; std::unordered_set<std::string> seen;
  for(const auto& id:input) if(!id.empty() && seen.insert(id).second) ids.push_back(id);
  active=!ids.empty(); return active;
 }
 std::optional<std::string> current() const { if(!active) return {}; return ids[pos]; }
 bool complete(const std::string& id) { if(!active || ids[pos]!=id) return false; ++pos; active=pos<ids.size(); return true; }
 size_t done() const {return pos;} size_t total() const {return ids.size();}
 void stop(){active=false;}
 bool running() const {return active;}
};
