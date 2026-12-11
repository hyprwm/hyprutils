#pragma once

#include <functional>

namespace Hyprutils::Utils {
    // calls a function when it goes out of scope
    class CScopeGuard {
      public:
        CScopeGuard(const std::function<void()>& fn_);
        ~CScopeGuard();

        // a copy would run fn twice
        CScopeGuard(const CScopeGuard&)            = delete;
        CScopeGuard& operator=(const CScopeGuard&) = delete;

      private:
        std::function<void()> fn;
    };
}
