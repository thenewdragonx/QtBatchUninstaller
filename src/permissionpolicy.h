#pragma once
struct PermissionPolicy {
 bool android, accepted, context, visibility, deletion;
 constexpr bool needsIntro() const { return android && !accepted; }
 constexpr bool canLoad() const { return !android || (accepted && context && visibility); }
 constexpr bool canRequestDeletion() const { return android && canLoad() && deletion; }
};
