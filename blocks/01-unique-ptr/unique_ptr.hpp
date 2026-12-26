#pragma once

#include <utility>

namespace bb {

    template <typename T>
    struct default_delete {
        void operator()(T* ptr) const noexcept {
            delete ptr;
        }
    };

    template <typename T, typename Deleter = default_delete<T>>
    class unique_ptr {
    public:
        
        unique_ptr() = default;
        explicit unique_ptr(T* ptr) noexcept: ptr_{ptr}  {}
        explicit unique_ptr(T* ptr, Deleter deleter) noexcept : ptr_{ptr}, deleter_{std::move(deleter)} {}

        unique_ptr(const unique_ptr&) = delete;
        unique_ptr& operator=(const unique_ptr&) = delete;

        unique_ptr(unique_ptr&& that) noexcept : ptr_{std::exchange(that.ptr_, nullptr)}, deleter_{std::move(that.deleter_)} {}
        unique_ptr& operator=(unique_ptr&& that) noexcept {
            reset(that.release());
            deleter_ = std::move(that.deleter_);
            return *this;
        }

        ~unique_ptr() {
            if (ptr_ != nullptr) {
                deleter_(ptr_);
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
                deleter_(oldPtr);
            }
        }

        Deleter& get_deleter() noexcept {
            return deleter_;
        }

        const Deleter& get_deleter() const noexcept {
            return deleter_;
        }

    private:
        T* ptr_{nullptr};
        [[no_unique_address]] Deleter deleter_{};
    };

}