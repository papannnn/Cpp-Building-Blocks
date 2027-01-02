#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "vector.hpp"

#include "gtest/gtest.h"

namespace test {
    
    namespace {
        class Tracker {
        public:
            inline static int instance_count = 0;

            Tracker(int value) noexcept: value_{value} {
                ++instance_count;
            }

            Tracker(const Tracker& that) noexcept: value_{that.value_} {
                ++instance_count;
            }

            Tracker(Tracker&& that) noexcept: value_{std::exchange(that.value_, 0)} {
                ++instance_count;
            }

            Tracker& operator=(const Tracker& that) noexcept {
                value_ = that.value_;
                return *this;
            }

            Tracker& operator=(Tracker&& that) noexcept {
                if (this != &that) {
                    value_ = std::exchange(that.value_, 0);
                }
                return *this;
            }

            ~Tracker() {
                --instance_count;
            }

            int getValue() const noexcept {
                return value_;
            }
        
        private:
            int value_{};
        };

        template <bool NoExceptMove = true>
        class ThrowOnCopyTrackerT {
        public:
            inline static int instance_count = 0;
            inline static int copy_count = 0;
            inline static int throw_when = 3;

            ThrowOnCopyTrackerT(int value) noexcept: value_{value} {
                ++instance_count;
            }

            ThrowOnCopyTrackerT(const ThrowOnCopyTrackerT& that): value_{that.value_} {
                ++copy_count;
                if (copy_count == throw_when) {
                    throw std::runtime_error("");
                }
                ++instance_count;
            }

            ThrowOnCopyTrackerT(ThrowOnCopyTrackerT&& that) noexcept(NoExceptMove): value_{std::exchange(that.value_, 0)} {
                
                
                ++instance_count;
            }

            ThrowOnCopyTrackerT& operator=(const ThrowOnCopyTrackerT& that) noexcept {
                value_ = that.value_;
                return *this;
            }

            ThrowOnCopyTrackerT& operator=(ThrowOnCopyTrackerT&& that) noexcept {
                if (this != &that) {
                    value_ = std::exchange(that.value_, 0);
                }
                return *this;
            }

            ~ThrowOnCopyTrackerT() {
                --instance_count;
            }

            int getValue() const noexcept {
                return value_;
            }
        
        private:
            int value_{};
        };

        using ThrowOnCopyTracker = ThrowOnCopyTrackerT<true>;
        using ThrowOnMoveTracker = ThrowOnCopyTrackerT<false>;

        class VectorTest : public ::testing::Test {
        protected:

            void SetUp() override {
                Tracker::instance_count = 0;
                ThrowOnCopyTracker::instance_count = 0;
                ThrowOnCopyTracker::copy_count = 0;
                ThrowOnCopyTracker::throw_when = 3;

                ThrowOnMoveTracker::instance_count = 0;
                ThrowOnMoveTracker::copy_count = 0;
                ThrowOnMoveTracker::throw_when = 3;
            }

        };
    }

    static_assert(std::is_nothrow_move_constructible_v<bb::vector<Tracker>>);
    static_assert(std::is_nothrow_move_assignable_v<bb::vector<Tracker>>);
    static_assert(!std::is_convertible_v<std::size_t, bb::vector<Tracker>>);

    static_assert(std::is_same_v<decltype(std::declval<const bb::vector<int>&>().begin()), const int*>);
    static_assert(std::is_same_v<decltype(std::declval<const bb::vector<int>&>().data()),  const int*>);
    static_assert(std::is_same_v<decltype(std::declval<const bb::vector<int>&>()[0]),      const int&>);
    
    TEST_F(VectorTest, DefaultConstructed) {
        bb::vector<Tracker> v;
        EXPECT_EQ(0, Tracker::instance_count);
        EXPECT_EQ(0, v.size());
        EXPECT_EQ(0, v.capacity());
        EXPECT_TRUE(v.empty());
    }

    TEST_F(VectorTest, PushBackOneElement) {
        bb::vector<Tracker> v;
        v.push_back(Tracker(10));
        EXPECT_EQ(1, Tracker::instance_count);
        ASSERT_EQ(1, v.size());
        EXPECT_EQ(10, v[0].getValue());
        EXPECT_FALSE(v.empty());
    }

    TEST_F(VectorTest, PushBackLotsOfElements) {
        bb::vector<Tracker> v;

        for (int i = 0; i < 100; ++i) {
            v.push_back(i);
            ASSERT_EQ(i + 1, v.size());
            EXPECT_GE(v.capacity(), v.size());
            EXPECT_EQ(i, v[i].getValue());
            EXPECT_EQ(i + 1, Tracker::instance_count);
        }

        for (int i = 0; i < 100; ++i) {
            EXPECT_EQ(i, v[i].getValue());
        }
    }

    TEST_F(VectorTest, DestructorDestroyEveryElements) {
        {
            bb::vector<Tracker> v;

            for (int i = 0; i < 100; ++i) {
                v.push_back(i);
            }

            EXPECT_EQ(100, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(VectorTest, PushBackOwnElement) {
        bb::vector<Tracker> v;
        v.push_back(10);     // the vector is now full: size 1, capacity 1
        v.push_back(v[0]);   // push a copy of its own first element
        ASSERT_EQ(2, v.size());
        EXPECT_EQ(10, v[0].getValue());
        EXPECT_EQ(10, v[1].getValue());
    }

    TEST_F(VectorTest, PushBackOwnElementMove) {
        bb::vector<Tracker> v;
        v.push_back(10);     // the vector is now full: size 1, capacity 1
        v.push_back(std::move(v[0]));   // push a copy of its own first element
        ASSERT_EQ(2, v.size());
        EXPECT_EQ(0, v[0].getValue());
        EXPECT_EQ(10, v[1].getValue());
    }

    TEST_F(VectorTest, PopBackOneTime) {
        bb::vector<Tracker> v;
        v.push_back(10);
        v.push_back(20);
        v.push_back(30);
        std::size_t capacity = v.capacity();
        v.pop_back();
        ASSERT_EQ(2, v.size());
        EXPECT_EQ(capacity, v.capacity());
        EXPECT_EQ(10, v[0].getValue());
        EXPECT_EQ(20, v[1].getValue());
        EXPECT_EQ(2, Tracker::instance_count);
    }

    TEST_F(VectorTest, Clear) {
        bb::vector<Tracker> v;
        v.push_back(10);
        v.push_back(20);
        v.push_back(30);
        std::size_t capacity = v.capacity();
        v.clear();
        EXPECT_EQ(0, v.size());
        EXPECT_EQ(capacity, v.capacity());
        EXPECT_EQ(0, Tracker::instance_count);
        EXPECT_TRUE(v.empty());
    }

    TEST_F(VectorTest, PushBackAfterClear) {
        bb::vector<Tracker> v;
        v.push_back(10);
        v.push_back(20);
        v.push_back(30);
        std::size_t capacity = v.capacity();
        v.clear();
        v.push_back(1);
        ASSERT_EQ(1, v.size());
        EXPECT_EQ(capacity, v.capacity());
        EXPECT_EQ(1, v[0].getValue());
        EXPECT_EQ(1, Tracker::instance_count);
    }

    TEST_F(VectorTest, CopyConstructor) {
        bb::vector<Tracker> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);

        bb::vector<Tracker> v2(v1);
        ASSERT_EQ(v1.size(), v2.size());
        EXPECT_EQ(3, v2.capacity());

        EXPECT_EQ(v1[0].getValue(), v2[0].getValue());
        EXPECT_EQ(v1[1].getValue(), v2[1].getValue());
        EXPECT_EQ(v1[2].getValue(), v2[2].getValue());

        v2[1] = 20;
        EXPECT_EQ(2, v1[1].getValue());
        EXPECT_EQ(20, v2[1].getValue());
        EXPECT_EQ(6, Tracker::instance_count);
    }

    TEST_F(VectorTest, CopyConstructorEmpty) {
        bb::vector<Tracker> v1;
        bb::vector<Tracker> v2(v1);

        EXPECT_EQ(0, Tracker::instance_count);
        EXPECT_EQ(0, v2.size());
        EXPECT_EQ(0, v2.capacity());
        EXPECT_TRUE(v2.empty());
    }

    TEST_F(VectorTest, ThrowOnCopy) {
        bb::vector<ThrowOnCopyTracker> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);
        v1.push_back(4);
        v1.push_back(5);

        EXPECT_THROW(bb::vector<ThrowOnCopyTracker> v2(v1), std::runtime_error);
        EXPECT_EQ(5, ThrowOnCopyTracker::instance_count);
    }

    TEST_F(VectorTest, CopyAssignment) {
        bb::vector<Tracker> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);
        v1.push_back(4);
        v1.push_back(5);

        bb::vector<Tracker> v2;
        v2.push_back(6);
        v2.push_back(7);
        v2.push_back(8);

        EXPECT_EQ(8, Tracker::instance_count);
        v2 = v1;
        EXPECT_EQ(10, Tracker::instance_count);
        EXPECT_EQ(5, v2.size());
        EXPECT_EQ(5, v2.capacity());

        EXPECT_EQ(5, v1.size());
        EXPECT_EQ(8, v1.capacity());

        for (std::size_t i = 0; i < v1.size(); ++i) {
            EXPECT_EQ(v1[i].getValue(), v2[i].getValue());
        }
    }

    TEST_F(VectorTest, CopyAssignmentFromEmptyVector) {
        bb::vector<Tracker> v1;
        
        bb::vector<Tracker> v2;
        v2.push_back(6);
        v2.push_back(7);
        v2.push_back(8);

        EXPECT_EQ(3, Tracker::instance_count);
        v2 = v1;
        EXPECT_EQ(0, Tracker::instance_count);

        EXPECT_EQ(0, v2.size());
        EXPECT_EQ(0, v1.size());
    }

    TEST_F(VectorTest, CopyAssignmentSelfAssignment) {
        bb::vector<Tracker> v2;
        v2.push_back(6);
        v2.push_back(7);
        v2.push_back(8);

        auto& alias = v2;
        EXPECT_EQ(3, Tracker::instance_count);

        v2 = alias;
        EXPECT_EQ(3, Tracker::instance_count);
        EXPECT_EQ(3, v2.size());

        EXPECT_EQ(6, v2[0].getValue());
        EXPECT_EQ(7, v2[1].getValue());
        EXPECT_EQ(8, v2[2].getValue());
    }

    TEST_F(VectorTest, CopyAssignmentThrowError) {
        bb::vector<ThrowOnCopyTracker> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);

        bb::vector<ThrowOnCopyTracker> v2;
        v2.push_back(5);
        v2.push_back(6);
        v2.push_back(7);
        v2.push_back(8);

        EXPECT_THROW(v2 = v1, std::runtime_error);
        EXPECT_EQ(3, v1.size());
        ASSERT_EQ(4, v2.size());

        EXPECT_EQ(7, ThrowOnCopyTracker::instance_count);
        EXPECT_EQ(5, v2[0].getValue());
        EXPECT_EQ(6, v2[1].getValue());
        EXPECT_EQ(7, v2[2].getValue());
        EXPECT_EQ(8, v2[3].getValue());
    }

    TEST_F(VectorTest, MoveConstructor) {
        bb::vector<Tracker> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);

        void* ptr = &v1[0];
        std::size_t size = v1.size();
        std::size_t capacity = v1.capacity();

        EXPECT_EQ(3, Tracker::instance_count);

        bb::vector<Tracker> v2 = std::move(v1);
        
        EXPECT_EQ(3, Tracker::instance_count);
        EXPECT_EQ(0, v1.size());
        EXPECT_EQ(0, v1.capacity());
        EXPECT_TRUE(v1.empty());
        
        EXPECT_EQ(ptr, &v2[0]);
        ASSERT_EQ(size, v2.size());
        EXPECT_EQ(capacity, v2.capacity());

        EXPECT_EQ(1, v2[0].getValue());
        EXPECT_EQ(2, v2[1].getValue());
        EXPECT_EQ(3, v2[2].getValue());
    }

    TEST_F(VectorTest, MoveAssignment) {
        bb::vector<Tracker> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);
        v1.push_back(4);
        v1.push_back(5);

        bb::vector<Tracker> v2;
        v2.push_back(6);
        v2.push_back(7);
        v2.push_back(8);

        EXPECT_EQ(8, Tracker::instance_count);
        v2 = std::move(v1);
        EXPECT_EQ(5, Tracker::instance_count);
        EXPECT_EQ(5, v2.size());
        EXPECT_EQ(8, v2.capacity());

        EXPECT_EQ(0, v1.size());
        EXPECT_EQ(0, v1.capacity());
        EXPECT_TRUE(v1.empty());

        EXPECT_EQ(1, v2[0].getValue());
        EXPECT_EQ(2, v2[1].getValue());
        EXPECT_EQ(3, v2[2].getValue());
        EXPECT_EQ(4, v2[3].getValue());
        EXPECT_EQ(5, v2[4].getValue());
    }

    TEST_F(VectorTest, MoveAssignmentSelfAssignment) {
        bb::vector<Tracker> v2;
        v2.push_back(6);
        v2.push_back(7);
        v2.push_back(8);

        auto& alias = v2;
        EXPECT_EQ(3, Tracker::instance_count);

        v2 = std::move(alias);
        EXPECT_EQ(3, Tracker::instance_count);
        EXPECT_EQ(3, v2.size());

        EXPECT_EQ(6, v2[0].getValue());
        EXPECT_EQ(7, v2[1].getValue());
        EXPECT_EQ(8, v2[2].getValue());
    }

    TEST_F(VectorTest, PushBackNoThrowWhenSafe) {
        // Disable throw
        ThrowOnCopyTracker::throw_when = 0;

        bb::vector<ThrowOnCopyTracker> v;
        v.push_back(1);
        v.push_back(2);
        v.push_back(3);
        v.push_back(4);

        // Enable throw & Reset copy cnt
        ThrowOnCopyTracker::throw_when = 1;
        ThrowOnCopyTracker::copy_count = 0;
        EXPECT_EQ(4, v.capacity());
        EXPECT_EQ(4, v.size());
        EXPECT_NO_THROW(v.push_back(5));
    }

    TEST_F(VectorTest, PushBackThrowWhenNotSafe) {
        // Disable throw
        ThrowOnMoveTracker::throw_when = 0;

        bb::vector<ThrowOnMoveTracker> v;
        v.push_back(1);
        v.push_back(2);
        v.push_back(3);
        v.push_back(4);

        // Enable throw & Reset copy cnt
        ThrowOnMoveTracker::throw_when = 3;
        ThrowOnMoveTracker::copy_count = 0;
        EXPECT_EQ(4, v.capacity());
        EXPECT_EQ(4, v.size());
        EXPECT_THROW(v.push_back(5), std::runtime_error);
        EXPECT_EQ(4, v.size());
        EXPECT_EQ(4, v.capacity());
        EXPECT_EQ(4, ThrowOnMoveTracker::instance_count);

        EXPECT_EQ(1, v[0].getValue());
        EXPECT_EQ(2, v[1].getValue());
        EXPECT_EQ(3, v[2].getValue());
        EXPECT_EQ(4, v[3].getValue());
    }

    TEST_F(VectorTest, ReserveNotThrowWhenSafe) {
        // Disable throw
        ThrowOnCopyTracker::throw_when = 0;

        bb::vector<ThrowOnCopyTracker> v;
        v.push_back(1);
        v.push_back(2);
        v.push_back(3);
        v.push_back(4);

        // Enable throw & Reset copy cnt
        ThrowOnCopyTracker::throw_when = 3;
        ThrowOnCopyTracker::copy_count = 0;
        EXPECT_EQ(4, v.capacity());
        EXPECT_EQ(4, v.size());
        EXPECT_NO_THROW(v.reserve(10));
        EXPECT_EQ(4, v.size());
        EXPECT_EQ(10, v.capacity());
        EXPECT_EQ(4, ThrowOnCopyTracker::instance_count);

        EXPECT_EQ(1, v[0].getValue());
        EXPECT_EQ(2, v[1].getValue());
        EXPECT_EQ(3, v[2].getValue());
        EXPECT_EQ(4, v[3].getValue());
    }

    TEST_F(VectorTest, ReserveThrowWhenNotSafe) {
        // Disable throw
        ThrowOnMoveTracker::throw_when = 0;

        bb::vector<ThrowOnMoveTracker> v;
        v.push_back(1);
        v.push_back(2);
        v.push_back(3);
        v.push_back(4);

        // Enable throw & Reset copy cnt
        ThrowOnMoveTracker::throw_when = 3;
        ThrowOnMoveTracker::copy_count = 0;
        EXPECT_EQ(4, v.capacity());
        EXPECT_EQ(4, v.size());
        EXPECT_THROW(v.reserve(10), std::runtime_error);
        EXPECT_EQ(4, v.size());
        EXPECT_EQ(4, v.capacity());
        EXPECT_EQ(4, ThrowOnMoveTracker::instance_count);

        EXPECT_EQ(1, v[0].getValue());
        EXPECT_EQ(2, v[1].getValue());
        EXPECT_EQ(3, v[2].getValue());
        EXPECT_EQ(4, v[3].getValue());
    }

    TEST_F(VectorTest, ConstructorCount) {
        bb::vector<int> v(5);
        ASSERT_EQ(5, v.size());
        EXPECT_EQ(5, v.capacity());

        for (std::size_t i = 0; i < 5; ++i) {
            EXPECT_EQ(0, v[i]);
        }
    }

    TEST_F(VectorTest, ConstructorCountWithVal) {
        bb::vector<Tracker> v(5, 1);
        ASSERT_EQ(5, v.size());
        EXPECT_EQ(5, v.capacity());
        EXPECT_EQ(5, Tracker::instance_count);

        for (std::size_t i = 0; i < 5; ++i) {
            EXPECT_EQ(1, v[i].getValue());
        }
    }

    TEST_F(VectorTest, ConstructorInitializerList) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        ASSERT_EQ(5, v.size());
        EXPECT_EQ(5, v.capacity());
        EXPECT_EQ(5, Tracker::instance_count);

        EXPECT_EQ(1, v[0].getValue());
        EXPECT_EQ(2, v[1].getValue());
        EXPECT_EQ(3, v[2].getValue());
        EXPECT_EQ(4, v[3].getValue());
        EXPECT_EQ(5, v[4].getValue());
    }

    TEST_F(VectorTest, ConstructorInitializerListOneVal) {
        bb::vector<Tracker> v{5};
        ASSERT_EQ(1, v.size());
        EXPECT_EQ(1, v.capacity());
        EXPECT_EQ(1, Tracker::instance_count);

        EXPECT_EQ(5, v[0].getValue());
    }

    TEST_F(VectorTest, ConstructorCountValExceptionSafety) {
        EXPECT_THROW(bb::vector<ThrowOnCopyTracker> v(5, 1), std::runtime_error);
        EXPECT_EQ(0, ThrowOnCopyTracker::instance_count);
    }

    TEST_F(VectorTest, At) {
        bb::vector<int> v{1, 2, 3, 4, 5};
        EXPECT_EQ(3, v.at(2));
        EXPECT_EQ(5, v.at(4));
        EXPECT_THROW(v.at(5), std::out_of_range);
    }

    TEST_F(VectorTest, FrontBack) {
        bb::vector<int> v{1, 2, 3, 4, 5};
        EXPECT_EQ(1, v.front());
        EXPECT_EQ(5, v.back());

        v.front() = 99;
        v.back() = 20;
        EXPECT_EQ(99, v.front());
        EXPECT_EQ(20, v.back());

        EXPECT_EQ(99, v[0]);
        EXPECT_EQ(20, v[4]);
    }

    TEST_F(VectorTest, Data) {
        bb::vector<int> v{1, 2, 3, 4, 5};
        EXPECT_EQ(&v[0], v.data());
    }

    TEST_F(VectorTest, BeginEnd) {
        bb::vector<int> v{1, 2, 3, 4, 5};
        std::size_t i = 0;
        for (const auto& num : v) {
            EXPECT_EQ(v[i++], num);
        }

        EXPECT_EQ(5, i);
        EXPECT_EQ(5, v.end() - v.begin());
    }

    TEST_F(VectorTest, ResizeGrow) {
        bb::vector<int> v{1, 2};
        v.resize(4);
        ASSERT_EQ(4, v.size());
        EXPECT_EQ(1, v[0]);
        EXPECT_EQ(2, v[1]);
        EXPECT_EQ(0, v[2]);
        EXPECT_EQ(0, v[3]);
    }

    TEST_F(VectorTest, ResizeShrink) {
        bb::vector<Tracker> v{1, 2};
        std::size_t cap = v.capacity();
        EXPECT_EQ(2, Tracker::instance_count);
        v.resize(1, 99);
        EXPECT_EQ(1, Tracker::instance_count);
        ASSERT_EQ(1, v.size());
        EXPECT_EQ(cap, v.capacity());
        EXPECT_EQ(1, v[0].getValue());
    }

    TEST_F(VectorTest, ResizeGrowVal) {
        bb::vector<int> v{1, 2};
        v.resize(4, 99);
        ASSERT_EQ(4, v.size());
        EXPECT_EQ(1, v[0]);
        EXPECT_EQ(2, v[1]);
        EXPECT_EQ(99, v[2]);
        EXPECT_EQ(99, v[3]);
    }

    TEST_F(VectorTest, ResizeOwnVector) {
        bb::vector<int> v{1, 2};
        ASSERT_EQ(2, v.capacity());

        v.resize(4, v[0]);
        ASSERT_EQ(4, v.size());
        EXPECT_EQ(1, v[0]);
        EXPECT_EQ(2, v[1]);
        EXPECT_EQ(1, v[2]);
        EXPECT_EQ(1, v[3]);
    }

    TEST_F(VectorTest, ShrinkToFitFull) {
        bb::vector<int> v{1, 2, 3};
        v.pop_back();
        
        ASSERT_EQ(2, v.size());
        EXPECT_EQ(3, v.capacity());

        v.shrink_to_fit();

        ASSERT_EQ(2, v.size());
        EXPECT_EQ(2, v.capacity());

        EXPECT_EQ(1, v[0]);
        EXPECT_EQ(2, v[1]);
    }

    TEST_F(VectorTest, ShrinkToFitEmpty) {
        bb::vector<int> v{1, 2, 3, 4, 5};
        v.clear();

        EXPECT_EQ(0, v.size());
        EXPECT_EQ(5, v.capacity());

        v.shrink_to_fit();

        EXPECT_EQ(0, v.size());
        EXPECT_EQ(0, v.capacity());
        EXPECT_EQ(nullptr, v.data());
    }

    TEST_F(VectorTest, EraseFirst) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, Tracker::instance_count);
        auto* ptr = v.erase(v.begin());
        EXPECT_EQ(4, Tracker::instance_count);
        ASSERT_EQ(4, v.size());
        EXPECT_EQ(v.begin(), ptr);
        bb::vector<int> expectedValue{2, 3, 4, 5};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, EraseMid) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, Tracker::instance_count);
        auto* ptr = v.erase(v.begin() + 1);
        EXPECT_EQ(4, Tracker::instance_count);
        ASSERT_EQ(4, v.size());
        EXPECT_EQ(v.begin() + 1, ptr);
        bb::vector<int> expectedValue{1, 3, 4, 5};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, EraseLast) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, Tracker::instance_count);
        auto* ptr = v.erase(v.begin() + 4);
        EXPECT_EQ(4, Tracker::instance_count);
        ASSERT_EQ(4, v.size());
        EXPECT_EQ(v.end(), ptr);
        bb::vector<int> expectedValue{1, 2, 3, 4};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, EraseInsideLoop) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, Tracker::instance_count);
        for (auto* it = v.begin(); it != v.end();) {
            if (it->getValue() % 2 == 1) {
                it = v.erase(it);
            } else {
                ++it;
            }
        }

        EXPECT_EQ(2, Tracker::instance_count);
        ASSERT_EQ(2, v.size());
        bb::vector<int> expectedValue{2, 4};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, InsertFirst) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, v.size());
        EXPECT_EQ(5, Tracker::instance_count);
        EXPECT_EQ(5, v.capacity());

        auto* ptr = v.insert(v.begin(), 9);
        ASSERT_EQ(6, v.size());
        EXPECT_EQ(6, Tracker::instance_count);
        EXPECT_EQ(10, v.capacity());
        EXPECT_EQ(v.begin(), ptr);

        bb::vector<int> expectedValue{9, 1, 2, 3, 4, 5};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, InsertMiddle) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        v.pop_back();
        EXPECT_EQ(4, v.size());
        EXPECT_EQ(4, Tracker::instance_count);
        EXPECT_EQ(5, v.capacity());

        auto* ptr = v.insert(v.begin() + 2, 9);
        ASSERT_EQ(5, v.size());
        EXPECT_EQ(5, Tracker::instance_count);
        EXPECT_EQ(5, v.capacity());
        EXPECT_EQ(v.begin() + 2, ptr);

        bb::vector<int> expectedValue{1, 2, 9, 3, 4};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, InsertLast) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, v.size());
        EXPECT_EQ(5, Tracker::instance_count);
        EXPECT_EQ(5, v.capacity());

        auto* ptr = v.insert(v.begin() + 5, 9);
        ASSERT_EQ(6, v.size());
        EXPECT_EQ(6, Tracker::instance_count);
        EXPECT_EQ(10, v.capacity());
        EXPECT_EQ(v.end() - 1, ptr);

        bb::vector<int> expectedValue{1, 2, 3, 4, 5, 9};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, InsertSelf) {
        bb::vector<Tracker> v{1, 2, 3, 4, 5};
        EXPECT_EQ(5, v.size());
        EXPECT_EQ(5, Tracker::instance_count);
        EXPECT_EQ(5, v.capacity());

        v.insert(v.begin(), v[0]);
        ASSERT_EQ(6, v.size());
        EXPECT_EQ(6, Tracker::instance_count);
        EXPECT_EQ(10, v.capacity());

        bb::vector<int> expectedValue{1, 1, 2, 3, 4, 5};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i].getValue());
        }
    }

    TEST_F(VectorTest, Emplace) {
        bb::vector<std::string> v{"hello", "world", "hey", "there"};

        EXPECT_EQ(4, v.size());
        EXPECT_EQ(4, v.capacity());
        v.emplace(v.begin() + 2, 3, 'a');
        ASSERT_EQ(5, v.size());
        EXPECT_EQ(8, v.capacity());

        bb::vector<std::string> expectedValue{"hello", "world", "aaa", "hey", "there"};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i]);
        }
    }

    TEST_F(VectorTest, MoveOnlyElement) {
        bb::vector<std::unique_ptr<Tracker>> v{};

        v.reserve(3);

        v.push_back(std::make_unique<Tracker>(1));
        v.push_back(std::make_unique<Tracker>(2));
        v.push_back(std::make_unique<Tracker>(3));

        EXPECT_EQ(3, v.capacity());

        v.push_back(std::make_unique<Tracker>(5));

        EXPECT_EQ(6, v.capacity());

        v.shrink_to_fit();

        v.emplace_back(std::make_unique<Tracker>(9));

        EXPECT_EQ(8, v.capacity());

        v.shrink_to_fit();

        v.insert(v.begin() + 2, std::make_unique<Tracker>(20));
        EXPECT_EQ(10, v.capacity());

        v.erase(v.begin());
        ASSERT_EQ(5, v.size());

        bb::vector<int> expectedValue{2,  20, 3, 5, 9};
        for (std::size_t i = 0; i < expectedValue.size(); ++i) {
            EXPECT_EQ(expectedValue[i], v[i]->getValue());
        }
        EXPECT_EQ(Tracker::instance_count, v.size());
    }
}