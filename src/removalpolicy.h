#pragma once
// Только подтверждённое отсутствие пакета позволяет зачеркнуть строку.
enum class RemovalResult { Pending=0, Removed=1, Cancelled=2, Failed=3 };
constexpr RemovalResult decodeRemoval(int code) {
 switch(code){case 0:return RemovalResult::Pending;case 1:return RemovalResult::Removed;case 2:return RemovalResult::Cancelled;default:return RemovalResult::Failed;}
}
