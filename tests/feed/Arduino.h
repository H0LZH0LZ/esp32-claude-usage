// Ersatz für Arduino.h, nur so viel, wie src/feed.cpp am PC braucht
#pragma once
#include <cstdio>
#include <cstring>
#include <string>

class String {
 public:
  String(const char* s = "") : s_(s) {}
  String operator+(const char* o) const { return String((s_ + o).c_str()); }
  const char* c_str() const { return s_.c_str(); }
  size_t length() const { return s_.size(); }
 private:
  std::string s_;
};

// eigener Name, neuere glibc bringt strlcpy schon mit
#define strlcpy test_strlcpy
inline size_t test_strlcpy(char* d, const char* s, size_t n) {
  const size_t l = strlen(s);
  if (n) { const size_t k = l < n - 1 ? l : n - 1; memcpy(d, s, k); d[k] = 0; }
  return l;
}
