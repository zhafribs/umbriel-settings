#pragma once

#include <iostream>
#include <string_view>

namespace test_support {
  inline int failures = 0;

  inline void expect(bool condition, std::string_view message) {
    if (!condition) {
      std::cerr << "FAIL: " << message << '\n';
      ++failures;
    }
  }

  inline int finish() {
    if (failures != 0) {
      std::cerr << failures << " test(s) failed\n";
      return 1;
    }
    return 0;
  }
} // namespace test_support
