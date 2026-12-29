#include <cstddef>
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

        class VectorTest : public ::testing::Test {
        protected:

            void SetUp() override {
                Tracker::instance_count = 0;
            }

        };
    }
    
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
}