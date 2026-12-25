#pragma once

#include <utility>
namespace bb {

    template <typename T>
    class unique_ptr {
    public:
        
        unique_ptr() = default;
        explicit unique_ptr(T* ptr) noexcept: ptr_{ptr}  {}

        unique_ptr(const unique_ptr<T>&) = delete;
        unique_ptr& operator=(const unique_ptr<T>&) = delete;

        unique_ptr(unique_ptr<T>&& that) noexcept : ptr_{std::exchange(that.ptr_, nullptr)} {}
        unique_ptr& operator=(unique_ptr<T>&& that) noexcept {
            reset(that.release());
            return *this;
        }

        ~unique_ptr() {
            delete ptr_;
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
            delete oldPtr;
        }

    private:
        T* ptr_{nullptr};
    };

}