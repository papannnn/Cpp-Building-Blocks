#pragma once

#include <utility>

#include "deleter_holder.hpp"

namespace bb {

    template <typename T>
    struct default_delete {
        void operator()(T* ptr) const noexcept {
            delete ptr;
        }
    };

    template <typename T, typename Deleter = default_delete<T>>
    class unique_ptr : private detail::deleter_holder<Deleter> {
    public:
        
        unique_ptr() = default;
        explicit unique_ptr(T* ptr) noexcept: ptr_{ptr}  {}
        explicit unique_ptr(T* ptr, Deleter deleter) noexcept : bb::detail::deleter_holder<Deleter>{std::move(deleter)}, ptr_{ptr} {}

        unique_ptr(const unique_ptr&) = delete;
        unique_ptr& operator=(const unique_ptr&) = delete;

        unique_ptr(unique_ptr&& that) noexcept : bb::detail::deleter_holder<Deleter>{std::move(that.get_deleter())}, ptr_{std::exchange(that.ptr_, nullptr)} {}
        unique_ptr& operator=(unique_ptr&& that) noexcept {
            reset(that.release());
            get_deleter() = std::move(that.get_deleter());
            return *this;
        }

        ~unique_ptr() {
            if (ptr_ != nullptr) {
                get_deleter()(ptr_);
            }
        }

        T* get() const noexcept {
            return ptr_;
        }

        T* release() noexcept {
            return std::exchange(ptr_, nullptr);
        }

        T& operator*() const noexcept {
            return *ptr_;
        }

        T* operator->() const noexcept {
            return ptr_;
        }

        explicit operator bool() const noexcept {
            return ptr_ != nullptr;
        }

        void reset(T* ptr = nullptr) noexcept {
            T* oldPtr = ptr_;
            ptr_ = ptr;
            if (oldPtr != nullptr) {
                get_deleter()(oldPtr);
            }
        }

        Deleter& get_deleter() noexcept {
            return detail::deleter_holder<Deleter>::get();
        }

        const Deleter& get_deleter() const noexcept {
            return detail::deleter_holder<Deleter>::get();
        }

    private:
        T* ptr_{nullptr};
    };


    template <typename T, typename... Args>
    unique_ptr<T> make_unique(Args&&... args) {
        return unique_ptr<T>(new T(std::forward<Args>(args)...));
    }

}