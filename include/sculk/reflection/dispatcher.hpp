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
/**
 * @brief Store a value and notify a listener after assignment.
 * @tparam T Stored value type.
 * @tparam L Listener with a compatible call() or call(value) method.
 * @tparam CallInit Whether construction invokes the listener.
 * @note Mutations through references, dereference or storage() do not notify.
 */
template <typename T, concepts::is_dispatcher_listener<T> L, bool CallInit = false>
class dispatcher {
public:
    using storage_type  = T;
    using listener_type = L;

    /// @brief Invoke the listener with the value if supported, otherwise without arguments.
    /// @note Listener exceptions propagate.
    void call() {
        if constexpr (concepts::has_call_func_with_arg<L, T>) {
            listener_.call(storage_);
        } else {
            listener_.call();
        }
    }

    /// @brief Construct the value and default-construct the listener.
    /// @tparam Args Constructor argument types.
    /// @param args Arguments forwarded to T.
    /// @note Invokes the listener after construction when CallInit is true.
    template <typename... Args>
        requires std::constructible_from<T, Args...>
    dispatcher(Args&&... args) : storage_(std::forward<Args>(args)...),
                                 listener_() {
        if constexpr (CallInit) { call(); }
    }

    /// @brief Copy-assign the value, then notify the listener.
    /// @param other New value.
    /// @return This dispatcher.
    dispatcher& operator=(const T& other) {
        storage_ = other;
        call();
        return *this;
    }

    /// @brief Move-assign the value, then notify the listener.
    /// @param other New value.
    /// @return This dispatcher.
    dispatcher& operator=(T&& other) {
        storage_ = std::move(other);
        call();
        return *this;
    }

    /// @return Const reference to the stored value.
    operator const T&() const noexcept { return storage_; }

    /// @return Mutable reference; mutations through it do not notify the listener.
    operator T&() noexcept { return storage_; }

    /// @return Const reference to the stored value.
    const T& operator*() const noexcept { return storage_; }

    /// @return Mutable reference; mutations through it do not notify the listener.
    T& operator*() noexcept { return storage_; }

    /// @return Pointer to the const stored value.
    T const* operator->() const noexcept { return &storage_; }

    /// @return Pointer to the stored value; mutations through it do not notify.
    T* operator->() noexcept { return &storage_; }

    /// @return Mutable reference; mutations through it do not notify the listener.
    T& storage() noexcept { return storage_; }

    /// @return Const reference to the stored value.
    [[nodiscard]] const T& storage() const noexcept { return storage_; }

    /// @return Mutable reference to the listener.
    L& listener() noexcept { return listener_; }

    /// @return Const reference to the listener.
    [[nodiscard]] const L& listener() const noexcept { return listener_; }

    /// @brief Write the stored value to a stream.
    /// @param os Destination stream.
    /// @param dispatcher Wrapper to print.
    /// @return The destination stream.
    friend std::ostream& operator<<(std::ostream& os, const dispatcher& dispatcher) { return os << dispatcher.storage(); }

private:
    T storage_;
    L listener_;
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T, sculk::reflection::concepts::is_dispatcher_listener<T> L, bool CallInit>
// NOLINTNEXTLINE(cert-dcl58-cpp) -- formatter specialization for a program-defined type.
struct std::formatter<sculk::reflection::dispatcher<T, L, CallInit>> : std::formatter<T> {
    /// @brief Format the stored value using the underlying type's formatter.
    /// @param dispatcher Wrapper to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::dispatcher<T, L, CallInit>& dispatcher, FormatContext& ctx) const {
        return formatter<T>::format(dispatcher.storage(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T, sculk::reflection::concepts::is_dispatcher_listener<T> L, bool CallInit>
struct fmt::formatter<sculk::reflection::dispatcher<T, L, CallInit>> : fmt::formatter<T> {
    /// @brief Format the stored value using the underlying fmt formatter.
    /// @param dispatcher Wrapper to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::dispatcher<T, L, CallInit>& dispatcher, FormatContext& ctx) const {
        return formatter<T>::format(dispatcher.storage(), ctx);
    }
};
#endif