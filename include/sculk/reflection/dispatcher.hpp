// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include "sculk/reflection/detail/concepts.hpp"
#include <format>

namespace sculk::reflection {

// Wrapper conversions intentionally preserve the underlying value's implicit conversions.
// NOLINTBEGIN(google-explicit-constructor)
template <typename T, concepts::is_dispatcher_listener<T> L, bool CallInit = false>
class dispatcher {
public:
    using storage_type  = T;
    using listener_type = L;

    void call() {
        if constexpr (concepts::has_call_func_with_arg<L, T>) {
            listener_.call(storage_);
        } else {
            listener_.call();
        }
    }

    template <typename... Args>
        requires std::constructible_from<T, Args...>
    dispatcher(Args&&... args) : storage_(std::forward<Args>(args)...),
                                 listener_() {
        if constexpr (CallInit) { call(); }
    }

    dispatcher& operator=(const T& other) {
        storage_ = other;
        call();
        return *this;
    }

    dispatcher& operator=(T&& other) {
        storage_ = std::move(other);
        call();
        return *this;
    }

    operator const T&() const noexcept { return storage_; }

    operator T&() noexcept { return storage_; }

    const T& operator*() const noexcept { return storage_; }

    T& operator*() noexcept { return storage_; }

    T const* operator->() const noexcept { return &storage_; }

    T* operator->() noexcept { return &storage_; }

    T& storage() noexcept { return storage_; }

    [[nodiscard]] const T& storage() const noexcept { return storage_; }

    L& listener() noexcept { return listener_; }

    [[nodiscard]] const L& listener() const noexcept { return listener_; }

    friend std::ostream& operator<<(std::ostream& os, const dispatcher& dispatcher) { return os << dispatcher.storage(); }

private:
    T storage_;
    L listener_;
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T, sculk::reflection::concepts::is_dispatcher_listener<T> L, bool CallInit>
struct std::formatter<sculk::reflection::dispatcher<T, L, CallInit>> : std::formatter<T> {
    template <typename FormatContext>
    auto format(const sculk::reflection::dispatcher<T, L, CallInit>& dispatcher, FormatContext& ctx) const {
        return formatter<T>::format(dispatcher.storage(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T, sculk::reflection::concepts::is_dispatcher_listener<T> L, bool CallInit>
struct fmt::formatter<sculk::reflection::dispatcher<T, L, CallInit>> : fmt::formatter<T> {
    template <typename FormatContext>
    auto format(const sculk::reflection::dispatcher<T, L, CallInit>& dispatcher, FormatContext& ctx) const {
        return formatter<T>::format(dispatcher.storage(), ctx);
    }
};
#endif