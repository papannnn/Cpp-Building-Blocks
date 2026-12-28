#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

#include "deleter_holder.hpp"

namespace bb {

    template <typename T>
    struct default_delete {
        void operator()(T* ptr) const noexcept {
            delete ptr;
        }

        default_delete() = default;

        template <typename U>
        requires std::is_convertible_v<U*, T*>
        default_delete(const default_delete<U>&) noexcept {}

    };

    template <typename T>
    struct default_delete<T[]> {
        void operator()(T* ptr) const noexcept {
            delete[] ptr;
        }
    };

    template <typename T, typename Deleter = default_delete<T>>
    class unique_ptr : private detail::deleter_holder<Deleter> {
    public:
        
        unique_ptr() = default;
        explicit unique_ptr(T* ptr) noexcept: ptr_{ptr}  {}
        explicit unique_ptr(T* ptr, Deleter deleter) noexcept : bb::detail::deleter_holder<Deleter>{std::move(deleter)}, ptr_{ptr} {}

        template<typename U, typename E>
        requires std::is_convertible_v<U*, T*> && std::is_convertible_v<E, Deleter>
        unique_ptr(unique_ptr<U, E>&& that) noexcept : bb::detail::deleter_holder<Deleter>{std::move(that.get_deleter())}, ptr_{that.release()} {}

        unique_ptr(const unique_ptr&) = delete;
        unique_ptr& operator=(const unique_ptr&) = delete;

        unique_ptr(unique_ptr&& that) noexcept : bb::detail::deleter_holder<Deleter>{std::move(that.get_deleter())}, ptr_{std::exchange(that.ptr_, nullptr)} {}
        unique_ptr& operator=(unique_ptr&& that) noexcept {
            reset(that.release());
            get_deleter() = std::move(that.get_deleter());
            return *this;
        }

        template <typename U, typename E>
        requires std::is_convertible_v<U*, T*> && std::is_assignable_v<Deleter&, E>
        unique_ptr& operator=(unique_ptr<U, E>&& that) noexcept {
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

    template <typename T, typename Deleter>
    class unique_ptr<T[], Deleter> : private detail::deleter_holder<Deleter> {
    public:

        unique_ptr() = default;
       
        template<typename U>
        requires std::is_same_v<U, T>
        explicit unique_ptr(U* ptr) noexcept : ptr_{ptr} {}

        template<typename U>
        requires std::is_same_v<U, T>
        explicit unique_ptr(U* ptr, Deleter deleter) noexcept : bb::detail::deleter_holder<Deleter>{std::move(deleter)}, ptr_{ptr} {}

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

        explicit operator bool() const noexcept {
            return ptr_ != nullptr;
        }

        template<typename U>
        requires std::is_same_v<U, T>
        void reset(U* ptr) noexcept {
            T* oldPtr = ptr_;
            ptr_ = ptr;
            if (oldPtr != nullptr) {
                get_deleter()(oldPtr);
            }
        }

        void reset(std::nullptr_t = nullptr) noexcept {
            reset(static_cast<T*>(nullptr));
        }

        T& operator[](std::size_t idx) const noexcept {
            T* address = ptr_ + idx;
            return *address;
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