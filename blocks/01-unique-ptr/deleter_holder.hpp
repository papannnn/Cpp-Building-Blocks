#pragma once

#include <type_traits>
#include <utility>

namespace bb::detail {

    template <typename Deleter, bool UseEBO = std::is_empty_v<Deleter> && !std::is_final_v<Deleter>>
    class deleter_holder {
    public:

        deleter_holder() = default;

        deleter_holder(Deleter deleter) noexcept : deleter_{std::move(deleter)} {}

        Deleter& get() noexcept {
            return deleter_;
        }

        const Deleter& get() const noexcept {
            return deleter_;
        }

    private:
        Deleter deleter_{};
    };

    template <typename Deleter>
    class deleter_holder<Deleter, true> : private Deleter {
    public:

        deleter_holder() = default;

        deleter_holder(Deleter deleter) noexcept : Deleter{std::move(deleter)} {}

        Deleter& get() noexcept {
            return *this;
        }

        const Deleter& get() const noexcept {
            return *this;
        }

    };
}