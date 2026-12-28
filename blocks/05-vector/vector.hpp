#pragma once

#include <cstddef>
#include <initializer_list>

namespace bb {

    template <typename T>
    class vector {
    public:

        vector() = default;
        explicit vector([[maybe_unused]] std::size_t size) {}
        vector([[maybe_unused]] std::size_t size, [[maybe_unused]] const T& val) {}

        vector([[maybe_unused]] std::initializer_list<T> list) {}

        vector([[maybe_unused]] const vector<T>& that) {}
        vector([[maybe_unused]] vector<T>&& that) noexcept {}

        vector& operator=([[maybe_unused]] const vector<T>& that) {
            return *this;
        }

        vector& operator=([[maybe_unused]] vector<T>&& that) noexcept {
            return *this;
        }

        ~vector() {}

        std::size_t size() const noexcept {
            return size_;
        }
        
        std::size_t capacity() const noexcept {
            return capacity_;
        }

        void push_back([[maybe_unused]] const T& val) {}
        void push_back([[maybe_unused]] T&& val) {}

        template <typename ...Args>
        void emplace_back([[maybe_unused]] Args&&... args) {}

        void pop_back() noexcept {}
        
        void reserve([[maybe_unused]] std::size_t capacity) {}

        bool empty() const noexcept {
            return false;
        }

        void clear() noexcept {}

        T* begin() {
            return nullptr;
        }

        T* end() {
            return nullptr;
        }

        T& operator[]([[maybe_unused]] std::size_t idx) noexcept {
            return start_[idx];
        }

        const T& operator[]([[maybe_unused]] std::size_t idx) const noexcept {
            return start_[idx];
        }

    private:
        T* start_{};
        std::size_t size_{0};
        std::size_t capacity_{0};
    };

}