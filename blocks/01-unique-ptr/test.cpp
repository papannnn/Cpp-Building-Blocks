#include <string>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "unique_ptr.hpp"

namespace test {

    namespace {

        class Base {
        public:

            explicit Base(int value) noexcept : value_{value} {}

            virtual ~Base() = default;

            int getValue() {
                return value_;
            }

        private:
            int value_{};
        };

        class Derived : public Base {
        public:
            explicit Derived(int value) noexcept : Base{value} {}
        };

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

        template <typename T>
        class CountingDeleter {
        public:

            int* calledCntPtr{};

            CountingDeleter(int* ptr): calledCntPtr{ptr} {}

            void operator()(T* ptr) const noexcept {
                delete ptr;
                ++(*calledCntPtr);
            }
        };

        class UniquePtrTest : public ::testing::Test {
        protected:

            void SetUp() override {
                Tracker::instance_count = 0;
            }

        };

        struct FinalDeleter final {
            void operator()(Tracker* ptr) const noexcept {
                delete ptr;
            }
        };

        void deleteFunc(Tracker* ptr) {
            delete ptr;
        }
    }

    static_assert(sizeof(bb::unique_ptr<Tracker>) == 8);
    static_assert(sizeof(bb::unique_ptr<Tracker, decltype([](Tracker* ptr) { delete ptr; })>) == 8);
    static_assert(sizeof(bb::unique_ptr<Tracker, CountingDeleter<Tracker>>) == 16);
    static_assert(sizeof(bb::unique_ptr<Tracker, decltype(&deleteFunc)>) == 16);
    static_assert(sizeof(bb::unique_ptr<Tracker, FinalDeleter>) == 16);
    

    static_assert(!std::is_copy_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(!std::is_copy_assignable_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_move_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_move_assignable_v<bb::unique_ptr<Tracker>>);

    static_assert(!std::is_copy_constructible_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);
    static_assert(!std::is_copy_assignable_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);
    static_assert(std::is_move_constructible_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);
    static_assert(std::is_move_assignable_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);

    static_assert(std::is_nothrow_default_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_nothrow_constructible_v<bb::unique_ptr<Tracker>, Tracker*>);
    static_assert(std::is_nothrow_move_constructible_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_nothrow_move_assignable_v<bb::unique_ptr<Tracker>>);
    static_assert(std::is_nothrow_destructible_v<bb::unique_ptr<Tracker>>);

    static_assert(std::is_nothrow_constructible_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>, Tracker*, CountingDeleter<Tracker>>);
    static_assert(std::is_nothrow_move_constructible_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);
    static_assert(std::is_nothrow_move_assignable_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);
    static_assert(std::is_nothrow_destructible_v<bb::unique_ptr<Tracker, CountingDeleter<Tracker>>>);

    static_assert(std::is_constructible_v<bb::unique_ptr<Base[]>, Base*>);
    static_assert(!std::is_constructible_v<bb::unique_ptr<Base[]>, Derived*>);
    static_assert(sizeof(bb::unique_ptr<Base[]>) == 8);

    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().get()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().release()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().reset()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().reset(std::declval<Tracker*>())));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().operator*()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().operator->()));
    static_assert(noexcept(std::declval<bb::unique_ptr<Tracker>>().get_deleter()));
    static_assert(noexcept(std::declval<const bb::unique_ptr<Tracker>>().get_deleter()));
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

    TEST_F(UniquePtrTest, CustomDeleterNotCalledOnNullptr) {
        int expectedCnt = 0;
        {
            CountingDeleter<Tracker> deleter(&expectedCnt);
            Tracker* rawPtr = nullptr;
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr(rawPtr, deleter);
            EXPECT_EQ(0, expectedCnt);
        }
        
        EXPECT_EQ(0, expectedCnt);
    }

    TEST_F(UniquePtrTest, CustomDeleterCallOnRealPtr) {
        int expectedCnt = 0;
        {
            CountingDeleter<Tracker> deleter(&expectedCnt);
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr(rawPtr, deleter);
            EXPECT_EQ(0, expectedCnt);
        }
        
        EXPECT_EQ(1, expectedCnt);
    }

    TEST_F(UniquePtrTest, CustomDeleterCallOnReset) {
        int expectedCnt = 0;
        {
            CountingDeleter<Tracker> deleter(&expectedCnt);
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr(rawPtr, deleter);
            ptr.reset();
            EXPECT_EQ(1, expectedCnt);
        }
        EXPECT_EQ(1, expectedCnt);
    }

    TEST_F(UniquePtrTest, CustomDeleterCallOnResetNewPtr) {
        int expectedCnt = 0;
        {
            CountingDeleter<Tracker> deleter(&expectedCnt);
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr(rawPtr, deleter);
            ptr.reset(new Tracker(20));
            EXPECT_EQ(1, expectedCnt);
        }
        EXPECT_EQ(2, expectedCnt);
    }

    TEST_F(UniquePtrTest, CustomDeleterNotCalledOnRelease) {
        int expectedCnt = 0;
        Tracker* rawPtr = new Tracker(10);
        {
            CountingDeleter<Tracker> deleter(&expectedCnt);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr(rawPtr, deleter);
            ptr.release();
            EXPECT_EQ(0, expectedCnt);
        }
        EXPECT_EQ(0, expectedCnt);
        delete rawPtr;
    }

    TEST_F(UniquePtrTest, CustomDeleterOnMoveConstructor) {
        int expectedCnt = 0;
        {
            CountingDeleter<Tracker> deleter(&expectedCnt);
            Tracker* rawPtr = new Tracker(10);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr1(rawPtr, deleter);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr2 = std::move(ptr1);
            ASSERT_EQ(0, expectedCnt);
        }
        ASSERT_EQ(1, expectedCnt);
    }

    TEST_F(UniquePtrTest, CustomDeleterOnMoveAssignment) {
        int expectedCnt1 = 0;
        int expectedCnt2 = 0;
        {
            CountingDeleter<Tracker> deleter1(&expectedCnt1);
            CountingDeleter<Tracker> deleter2(&expectedCnt2);
            Tracker* rawPtr1 = new Tracker(10);
            Tracker* rawPtr2 = new Tracker(20);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr1(rawPtr1, deleter1);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr2(rawPtr2, deleter2);
            ptr2 = std::move(ptr1);
            ASSERT_EQ(0, expectedCnt1);
            ASSERT_EQ(1, expectedCnt2);
        }
        ASSERT_EQ(1, expectedCnt1);
        ASSERT_EQ(1, expectedCnt2);
    }

    TEST_F(UniquePtrTest, GetDeleterChangePtr) {
        int count = 0;
        int otherCount = 0;
        {
            Tracker* rawPtr = new Tracker(10);
            CountingDeleter<Tracker> deleter(&count);
            bb::unique_ptr<Tracker, CountingDeleter<Tracker>> ptr(rawPtr, deleter);
            CountingDeleter<Tracker>& deleter1 = ptr.get_deleter();
            deleter1.calledCntPtr = &otherCount;
        }
        EXPECT_EQ(0, count);
        EXPECT_EQ(1, otherCount);
    }

    TEST_F(UniquePtrTest, MakeUniqueReturnProperObject) {
        {
            auto ptr = bb::make_unique<Tracker>(10);
            ASSERT_TRUE(ptr);
            EXPECT_EQ(10, ptr->getValue());
            EXPECT_EQ(1, Tracker::instance_count);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, MakeUniqueReturnDefault) {
        auto ptr = bb::make_unique<int>();
        ASSERT_TRUE(ptr);
        EXPECT_EQ(0, *ptr);
    }

    TEST_F(UniquePtrTest, MakeUniqueMultipleParameter) {
        auto ptr = bb::make_unique<std::string>(3, 'a');
        ASSERT_TRUE(ptr);
        EXPECT_EQ("aaa", *ptr);
    }

    TEST_F(UniquePtrTest, MakeUniqueMoveTheParam) {
        auto before = bb::make_unique<int>(5);
        ASSERT_TRUE(before);
        int* rawPtr = before.get();
        auto after = bb::make_unique<bb::unique_ptr<int>>(std::move(before));
        ASSERT_TRUE(after);
        EXPECT_FALSE(before);
        EXPECT_EQ(5, **after);
        EXPECT_EQ(rawPtr, after->get());
    }

    TEST_F(UniquePtrTest, MakeUniqueRespectReference) {
        struct Dummy {
            int& val;
        };
        
        int v = 10;
        auto ptr = bb::make_unique<Dummy>(v);
        ptr->val = 20;
        EXPECT_EQ(20, v);
    }

    TEST_F(UniquePtrTest, ConvertibleToTheirBaseClass) {
        bb::unique_ptr<Derived> derived = bb::make_unique<Derived>(10);
        ASSERT_TRUE(derived);
        EXPECT_EQ(10, derived->getValue());
        bb::unique_ptr<Base> base = std::move(derived);
        ASSERT_TRUE(base);
        EXPECT_FALSE(derived);
        EXPECT_EQ(10, base->getValue());
    }

    TEST_F(UniquePtrTest, ConvertibleAndDeleterWorks) {
        int counter = 0;
        Derived* rawPtr = new Derived(10);
        CountingDeleter<Base> deleter{&counter};
        bb::unique_ptr<Derived, CountingDeleter<Base>> derived(rawPtr, deleter);
        {
            bb::unique_ptr<Base, CountingDeleter<Base>> base = std::move(derived);
            EXPECT_FALSE(derived);
            EXPECT_EQ(rawPtr, base.get());
            EXPECT_EQ(0, counter);
        }
        EXPECT_EQ(1, counter);
    }

    TEST_F(UniquePtrTest, ConvertibleMoveAssignment) {
        int count = 0;
        Derived* rawPtrDerived = new Derived{10};
        Base* rawPtrBase = new Base{20};
        CountingDeleter<Base> deleter{&count};
        {
            bb::unique_ptr<Derived, CountingDeleter<Base>> derived{rawPtrDerived, deleter};
            bb::unique_ptr<Base, CountingDeleter<Base>> base{rawPtrBase, deleter};

            EXPECT_EQ(0, count);

            base = std::move(derived);
            
            EXPECT_EQ(1, count);
            EXPECT_FALSE(derived);
            EXPECT_TRUE(base);
            EXPECT_EQ(rawPtrDerived, base.get());
        }
        EXPECT_EQ(2, count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayDefaultConstructor) {
        bb::unique_ptr<Tracker[]> ptr;
        EXPECT_EQ(0, Tracker::instance_count);
        EXPECT_EQ(nullptr, ptr.get());
    }

    TEST_F(UniquePtrTest, UniquePtrArrayDestroyObjectEndOfScope) {
        {
            Tracker* rawPtr = new Tracker[3]{10, 20, 30};
            bb::unique_ptr<Tracker[]> ptr(rawPtr);
            ASSERT_TRUE(ptr);
            EXPECT_EQ(3, Tracker::instance_count);
            EXPECT_EQ(10, ptr[0].getValue());
            EXPECT_EQ(20, ptr[1].getValue());
            EXPECT_EQ(30, ptr[2].getValue());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayMoveConstructor) {
        {
            Tracker* rawPtr = new Tracker[3]{10, 20, 30};
            bb::unique_ptr<Tracker[]> ptr(rawPtr);
            ASSERT_TRUE(ptr);
            bb::unique_ptr<Tracker[]> ptr1 = std::move(ptr);
            ASSERT_TRUE(ptr1);
            ASSERT_FALSE(ptr);
            EXPECT_EQ(3, Tracker::instance_count);
            EXPECT_EQ(10, ptr1[0].getValue());
            EXPECT_EQ(20, ptr1[1].getValue());
            EXPECT_EQ(30, ptr1[2].getValue());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayMoveAssignment) {
        {
            Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};
            Tracker* rawPtr2 = new Tracker[3]{40, 50, 60};

            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);
            bb::unique_ptr<Tracker[]> ptr2{rawPtr2};

            ASSERT_TRUE(ptr1);
            ASSERT_TRUE(ptr2);
            EXPECT_EQ(6, Tracker::instance_count);

            ptr2 = std::move(ptr1);
            
            EXPECT_EQ(3, Tracker::instance_count);
            EXPECT_FALSE(ptr1);
            ASSERT_TRUE(ptr2);
            EXPECT_EQ(10, ptr2[0].getValue());
            EXPECT_EQ(20, ptr2[1].getValue());
            EXPECT_EQ(30, ptr2[2].getValue());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayMoveAssignmentToEmptyPtr) {
        {
            Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};

            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);
            bb::unique_ptr<Tracker[]> ptr2;

            ASSERT_TRUE(ptr1);
            ASSERT_FALSE(ptr2);
            EXPECT_EQ(3, Tracker::instance_count);

            ptr2 = std::move(ptr1);
            
            EXPECT_EQ(3, Tracker::instance_count);
            EXPECT_FALSE(ptr1);
            ASSERT_TRUE(ptr2);
            EXPECT_EQ(10, ptr2[0].getValue());
            EXPECT_EQ(20, ptr2[1].getValue());
            EXPECT_EQ(30, ptr2[2].getValue());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayRelease) {
        Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};
        {
            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);

            ASSERT_TRUE(ptr1);
            EXPECT_EQ(3, Tracker::instance_count);

            EXPECT_EQ(rawPtr1, ptr1.release());
            ASSERT_FALSE(ptr1);
        }
        EXPECT_EQ(3, Tracker::instance_count);
        delete[] rawPtr1;
    }

    TEST_F(UniquePtrTest, UniquePtrArrayReset) {
        Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};
        {
            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);

            ASSERT_TRUE(ptr1);
            EXPECT_EQ(3, Tracker::instance_count);

            ptr1.reset();
            EXPECT_EQ(0, Tracker::instance_count);
            ASSERT_FALSE(ptr1);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayResetNullptr) {
        Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};
        {
            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);

            ASSERT_TRUE(ptr1);
            EXPECT_EQ(3, Tracker::instance_count);

            ptr1.reset(nullptr);
            EXPECT_EQ(0, Tracker::instance_count);
            ASSERT_FALSE(ptr1);
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayResetNewPtr) {
        Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};
        {
            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);

            ASSERT_TRUE(ptr1);
            EXPECT_EQ(3, Tracker::instance_count);

            Tracker* rawPtr2 = new Tracker[1]{40};
            ptr1.reset(rawPtr2);
            EXPECT_EQ(1, Tracker::instance_count);
            ASSERT_TRUE(ptr1);
            EXPECT_EQ(rawPtr2, ptr1.get());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

    TEST_F(UniquePtrTest, UniquePtrArrayWriteThroughOperator) {
        Tracker* rawPtr1 = new Tracker[3]{10, 20, 30};
        {
            bb::unique_ptr<Tracker[]> ptr1(rawPtr1);

            ASSERT_TRUE(ptr1);
            EXPECT_EQ(3, Tracker::instance_count);

            ptr1[1] = Tracker(25);
            ASSERT_TRUE(ptr1);
            EXPECT_EQ(3, Tracker::instance_count);
            EXPECT_EQ(10, ptr1[0].getValue());
            EXPECT_EQ(25, ptr1[1].getValue());
            EXPECT_EQ(30, ptr1[2].getValue());
        }
        EXPECT_EQ(0, Tracker::instance_count);
    }

}