#pragma once

namespace bb {

    template <typename T>
    class unique_ptr {
    public:
        
        unique_ptr() = default;
        explicit unique_ptr(T* ptr) noexcept {}

        unique_ptr(const unique_ptr<T>&) = delete;
        unique_ptr& operator=(const unique_ptr<T>&) = delete;

        unique_ptr(unique_ptr<T>&& that) noexcept {}
        unique_ptr& operator=(unique_ptr<T>&& that) noexcept {
            return *this;
        }

        ~unique_ptr() {}

        T* get() const noexcept {
            return nullptr;
        }

        T* release() noexcept {
            return nullptr;
        }

        T& operator*() const noexcept {
            return *ptr_;
        }

        T* operator->() const noexcept {
            return nullptr;
        }

        explicit operator bool() const noexcept {
            return false;
        }

        void reset(T* ptr = nullptr) noexcept {}

    private:
        T* ptr_{nullptr};
    };

}