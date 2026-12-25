#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "unique_ptr.hpp"

namespace test {

    namespace {

        class Tracker {
        public:
            inline static int instance_count = 0;

            Tracker(int value): value_{value} {
                ++instance_count;
            }

            Tracker(const Tracker& that): value_{that.value_} {
                ++instance_count;
            }

            Tracker(Tracker&& that): value_{std::exchange(that.value_, 0)} {
                ++instance_count;
            }

            Tracker& operator=(const Tracker& that) {
                value_ = that.value_;
                return *this;
            }

            Tracker& operator=(Tracker&& that) {
                if (this != &that) {
                    value_ = std::exchange(that.value_, 0);
                }
                return *this;
            }

            ~Tracker() {
                --instance_count;
            }

            int getValue() {
                return value_;
            }
        
        private:
            int value_{};
        };

        class UniquePtrTest : public ::testing::Test {
        protected:

            void SetUp() override {
                Tracker::instance_count = 0;
            }

        };
    }

    static_assert(!std::is_copy_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(!std::is_copy_assignable_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_move_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_move_assignable_v<bb::unique_ptr<Tracker>>);

    static_assert(std::is_nothrow_default_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_nothrow_constructible_v<bb::unique_ptr<Tracker>, Tracker*>);
    static_assert(std::is_nothrow_move_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_nothrow_move_assignable_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_nothrow_destructible_v<bb::unique_ptr<Tracker>>);

    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().get()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().release()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().reset()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().reset(std::declval<Tracker*>())));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().operator*()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().operator->()));
    static_assert(noexcept(static_cast<bool>(std::declval<bb::unique_ptr<Tracker>>())));

    TEST_F(UniquePtrTest, DefaultConstructorEmptyPtr) {
        bb::unique_ptr<Tracker> ptr;
        EXPECT_EQ(0, Tracker::instance_count);
        EXPECT_FALSE(ptr);
        EXPECT_EQ(nullptr, ptr.get());
    }

    TEST_F(UniquePtrTest, DestroysObjectAtEndOfScope) {
        {
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker> ptr(rawPtr);
            ASSERT_TRUE(ptr);
            EXPECT_EQ(rawPtr, ptr.get());
            EXPECT_EQ(10, ptr->getValue());
            EXPECT_EQ(rawPtr, &*ptr);
            EXPECT_EQ(10, (*ptr).getValue());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, MoveConstructor) {
        {
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker> ptr1(rawPtr);
            bb::unique_ptr<Tracker> ptr2 = std::move(ptr1);
            EXPECT_FALSE(ptr1);
            ASSERT_TRUE(ptr2);
            EXPECT_EQ(nullptr, ptr1.get());
            EXPECT_EQ(rawPtr, ptr2.get());
            EXPECT_EQ(10, ptr2->getValue());
            EXPECT_EQ(rawPtr, &*ptr2);
            EXPECT_EQ(10, (*ptr2).getValue());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, MoveAssignmentToEmptyUniquePtr) {
        {
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker> ptr1(rawPtr);
            bb::unique_ptr<Tracker> ptr2;

            ptr2 = std::move(ptr1);
            EXPECT_FALSE(ptr1);
            ASSERT_TRUE(ptr2);
            EXPECT_EQ(nullptr, ptr1.get());
            EXPECT_EQ(rawPtr, ptr2.get());
            EXPECT_EQ(10, ptr2->getValue());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, MoveAssignmentToExistingUniquePtr) {
        {
            Tracker* rawPtr1 = new Tracker(10);
            Tracker* rawPtr2 = new Tracker(20);

            bb::unique_ptr<Tracker> ptr1(rawPtr1);
            bb::unique_ptr<Tracker> ptr2(rawPtr2);

            EXPECT_EQ(2, Tracker::instance_count);

            ptr2 = std::move(ptr1);

            EXPECT_FALSE(ptr1);
            ASSERT_TRUE(ptr2);
            EXPECT_EQ(nullptr, ptr1.get());
            EXPECT_EQ(rawPtr1, ptr2.get());
            EXPECT_EQ(10, ptr2->getValue());
            EXPECT_EQ(rawPtr1, &*ptr2);
            EXPECT_EQ(10, (*ptr2).getValue());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, MoveAssignmentToSelfPtr) {
        {
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker> ptr(rawPtr);
            auto& alias = ptr;

            EXPECT_EQ(1, Tracker::instance_count);

            ptr = std::move(alias);
            EXPECT_EQ(1, Tracker::instance_count);
            ASSERT_TRUE(ptr);
            EXPECT_EQ(rawPtr, ptr.get());
            EXPECT_EQ(rawPtr, &*ptr);
            EXPECT_EQ(10, ptr->getValue());
            EXPECT_EQ(10, (*ptr).getValue());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, Release) {
        Tracker* rawPtr = new Tracker(10);
        {
            bb::unique_ptr<Tracker> ptr(rawPtr);

            Tracker* releasedPtr = ptr.release();
            EXPECT_EQ(rawPtr, releasedPtr);
            EXPECT_FALSE(ptr);
            EXPECT_EQ(nullptr, ptr.get());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(1, Tracker::instance_count);
        delete rawPtr;
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, ResetDestroyOwnedObject) {
        Tracker* rawPtr = new Tracker(10);
        {
            bb::unique_ptr<Tracker> ptr(rawPtr);

            EXPECT_EQ(1, Tracker::instance_count);
            
            ptr.reset();

            EXPECT_FALSE(ptr);
            EXPECT_EQ(nullptr, ptr.get());
            EXPECT_EQ(0, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, ResetReplaceCurrentObject) {
        Tracker* rawPtr = new Tracker(10);
        {
            bb::unique_ptr<Tracker> ptr(rawPtr);

            Tracker* rawNewPtr = new Tracker(20);

            EXPECT_EQ(2, Tracker::instance_count);

            ptr.reset(rawNewPtr);

            ASSERT_TRUE(ptr);
            EXPECT_EQ(rawNewPtr, ptr.get());
            EXPECT_EQ(20, ptr->getValue());
            EXPECT_EQ(rawNewPtr, &*ptr);
            EXPECT_EQ(20, (*ptr).getValue());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, ResetOnEmptyUniquePtr) {
        bb::unique_ptr<Tracker> ptr;
        
        EXPECT_EQ(0, Tracker::instance_count);
        ptr.reset();
        EXPECT_EQ(0, Tracker::instance_count);
        EXPECT_FALSE(ptr);
        EXPECT_EQ(nullptr, ptr.get());
    }

}