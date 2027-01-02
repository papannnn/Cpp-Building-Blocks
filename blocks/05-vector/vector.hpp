#pragma once

#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

namespace bb {

    template <typename T>
    class vector {
    public:

        vector() = default;

        explicit vector(std::size_t count): vector() {
            reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                std::construct_at(start_ + i);
                ++size_;
            }
        }

        vector(std::size_t count, const T& val): vector() {
            reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                push_back(val);
            }
        }

        vector(std::initializer_list<T> list): vector() {
            reserve(list.size());
            for (std::size_t i = 0; i < list.size(); ++i) {
                push_back(*(list.begin() + i));
            }
        }

        vector(const vector<T>& that): vector() {
            reserve(that.size());
            for (std::size_t i = 0; i < that.size(); ++i) {
                std::construct_at(start_ + i, that[i]);
                ++size_;
            }
        }

        vector(vector<T>&& that) noexcept: vector() {
            swap(that);
        }

        vector& operator=(const vector<T>& that) {
            vector<T> tmp(that);
            
            swap(tmp);

            return *this;
        }

        vector& operator=(vector<T>&& that) noexcept {
            vector<T> tmp(std::move(that));
            swap(tmp);
            return *this;
        }

        ~vector() {
            clear();
            ::operator delete(start_);
        }

        std::size_t size() const noexcept {
            return size_;
        }
        
        std::size_t capacity() const noexcept {
            return capacity_;
        }

        void push_back(const T& val) {
            emplace_back(val);
        }

        void push_back(T&& val) {
            emplace_back(std::move(val));
        }

        template <typename ...Args>
        void emplace_back(Args&&... args) {
            if (size_ < capacity_) {
                std::construct_at(start_ + size_, std::forward<Args>(args)...);
                ++size_;
                return;
            }

            std::size_t capacityNew = capacity_ == 0 ? 1 : capacity_ * 2;
            std::size_t classSize = sizeof(T);
            T* rawMemory = static_cast<T*>(::operator new(classSize * capacityNew));
            
            bool tailConstructed = false;
            std::size_t constructedCnt = 0;

            try {
                std::construct_at(rawMemory + size_, std::forward<Args>(args)...);
                tailConstructed = true;

                for (std::size_t i = 0; i < size_; ++i) {
                    std::construct_at(rawMemory + i, std::move_if_noexcept(start_[i]));
                    ++constructedCnt;
                }
            } catch (...) {

                if (tailConstructed) {
                    std::destroy_at(rawMemory + size_);
                }

                for (std::size_t i = 0; i < constructedCnt; ++i) {
                    std::destroy_at(rawMemory + i);
                }

                ::operator delete(rawMemory);

                throw;
            }

            for (std::size_t i = 0; i < size_; ++i) {
                std::destroy_at(start_ + i);
            }

            ::operator delete(start_);
            ++size_;
            start_ = rawMemory;
            capacity_ = capacityNew;
        }

        void pop_back() noexcept {
            assert(size_ > 0);
            --size_;
            std::destroy_at(start_ + size_);
        }
        
        void reserve(std::size_t capacityNew) {
            if (capacityNew <= capacity_) {
                return;
            }

            reallocate(capacityNew);
        }

        void resize(std::size_t count) {
            if (count == size_) {
                return;
            }

            if (count < size_) {
                for (std::size_t i = count; i < size_; ++i) {
                    std::destroy_at(start_ + i);
                }

                size_ = count;
                return;
            }

            reserve(count);

            for (std::size_t i = size_; i < count; ++i) {
                push_back(T());
            }
        }

        void resize(std::size_t count, const T& val) {
            if (count == size_) {
                return;
            }

            if (count < size_) {
                for (std::size_t i = count; i < size_; ++i) {
                    std::destroy_at(start_ + i);
                }

                size_ = count;
                return;
            }

            T tmp(val);
            reserve(count);
            for (std::size_t i = size_; i < count; ++i) {
                push_back(tmp);
            }
        }

        void shrink_to_fit() {
            if (capacity_ > size_) {
                reallocate(size_);
            }
        }

        bool empty() const noexcept {
            return size_ == 0;
        }

        void clear() noexcept {
            for (std::size_t i = 0; i < size_; ++i) {
                std::destroy_at(start_ + i);
            }
            size_ = 0;
        }

        T* begin() {
            return start_;
        }

        T* end() {
            return start_ + size_;
        }

        const T* begin() const {
            return start_;
        }

        const T* end() const {
            return start_ + size_;
        }

        T& operator[]([[maybe_unused]] std::size_t idx) noexcept {
            return start_[idx];
        }

        const T& operator[]([[maybe_unused]] std::size_t idx) const noexcept {
            return start_[idx];
        }

        void swap(vector<T>& other) noexcept {
            std::swap(size_, other.size_);
            std::swap(capacity_, other.capacity_);
            std::swap(start_, other.start_);
        }

        const T& at(std::size_t idx) const {
            if (idx >= size_) {
                throw std::out_of_range("");
            }

            return start_[idx];
        }

        T& at(std::size_t idx) {
            if (idx >= size_) {
                throw std::out_of_range("");
            }

            return start_[idx];
        }

        const T& front() const {
            assert(size_ > 0);
            return start_[0];
        }

        T& front() {
            assert(size_ > 0);
            return start_[0];
        }

        const T& back() const {
            assert(size_ > 0);
            return start_[size_ - 1];
        }

        T& back() {
            assert(size_ > 0);
            return start_[size_ - 1];
        }

        T* data() {
            return start_;
        }

        const T* data() const {
            return start_;
        }

        T* erase(const T* pos) {
            std::size_t idx = pos - begin();
            assert(idx < size_);

            for (std::size_t i = idx; i < size_ - 1; ++i) {
                start_[i] = std::move(start_[i + 1]);
            }
            pop_back();
            return start_ + idx;
        }

        template <typename ...Args>
        T* emplace(const T* pos, Args&&... args) {
            std::size_t idx = pos - start_;
            assert(idx <= size_);

            if (idx == size_) {
                emplace_back(std::forward<Args>(args)...);
                return start_ + idx;
            }

            T tmp(std::forward<Args>(args)...);
            if (size_ == capacity_) {
                reserve(capacity_ * 2);
            }

            std::construct_at(start_ + size_, std::move(start_[size_ - 1]));
            for (std::size_t i = size_ - 1; i > idx; --i) {
                start_[i] = std::move(start_[i - 1]);
            }

            start_[idx] = std::move(tmp);
            ++size_;
            return start_ + idx;
        }

        T* insert(const T* pos, const T& val) {
            return emplace(pos, val);
        }

        T* insert(const T* pos, T&& val) {
            return emplace(pos, std::move(val));
        }

    private:
        T* start_{};
        std::size_t size_{0};
        std::size_t capacity_{0};

        void reallocate(std::size_t capacityNew) {
            if (capacityNew == 0) {
                ::operator delete(start_);
                start_ = nullptr;
                size_ = 0;
                capacity_ = 0;
                return;
            }

            std::size_t classSize = sizeof(T);
            T* rawMemory = static_cast<T*>(::operator new(classSize * capacityNew));
            std::size_t constructedCnt = 0;

            try {
                for (std::size_t i = 0; i < size_; ++i) {
                    std::construct_at(rawMemory + i, std::move_if_noexcept(start_[i]));
                    ++constructedCnt;
                }
            } catch (...) {

                for (std::size_t i = 0 ; i < constructedCnt; ++i) {
                    std::destroy_at(rawMemory + i);
                }

                ::operator delete(rawMemory);

                throw;
            }
            

            for (std::size_t i = 0; i < size_; ++i) {
                std::destroy_at(start_ + i);
            }

            ::operator delete(start_);
            start_ = rawMemory;
            capacity_ = capacityNew;
        }
    };

}