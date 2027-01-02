// The shared value whose only way to change it checks that nobody else holds it (docs/tasks/0770)
#include "gtest/gtest.h"

#include "../src/shared_value.h"

#include <atomic>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

using jinja2::SharedValue;

namespace
{
using Strings = SharedValue<std::vector<std::string>>;

// A holder reads the value and has no way to write it but Edit: code that forgets the check does not compile
static_assert(std::is_same_v<decltype(*std::declval<Strings&>()), const std::vector<std::string>&>);
static_assert(std::is_same_v<decltype(std::declval<Strings&>().operator->()), const std::vector<std::string>*>);
static_assert(std::is_same_v<decltype(std::declval<Strings&>().ShareAsStd()), std::shared_ptr<const std::vector<std::string>>>);

struct ThrowsOnCopy
{
    explicit ThrowsOnCopy(int init)
        : value(init)
    {
    }
    ThrowsOnCopy(const ThrowsOnCopy& other)
        : value(other.value)
    {
        if (value == 1)
        {
            throw std::runtime_error("copy");
        }
    }
    ThrowsOnCopy(ThrowsOnCopy&&) noexcept = default;
    ThrowsOnCopy& operator=(const ThrowsOnCopy&) = delete;
    ThrowsOnCopy& operator=(ThrowsOnCopy&&) = delete;
    ~ThrowsOnCopy() = default;

    int value;
};
} // namespace

TEST(SharedValueTest, EmptyHoldsNothing)
{
    const Strings empty;
    EXPECT_FALSE(static_cast<bool>(empty));
    EXPECT_FALSE(empty.IsSole());
    EXPECT_FALSE(static_cast<bool>(empty.ShareAsStd()));
}

TEST(SharedValueTest, TheOnlyHolderEditsInPlace)
{
    Strings value({ "a" });
    const auto* before = &*value;
    EXPECT_TRUE(value.IsSole());
    value.Edit([](auto& items) { items.emplace_back("b"); });
    EXPECT_EQ(before, &*value);
    EXPECT_EQ((std::vector<std::string>{ "a", "b" }), *value);
}

TEST(SharedValueTest, AnotherHolderKeepsWhatItHad)
{
    Strings value({ "a" });
    const Strings other = value;
    EXPECT_FALSE(value.IsSole());
    value.Edit([](auto& items) { items.emplace_back("b"); });
    EXPECT_EQ(1U, other->size());
    EXPECT_EQ(2U, value->size());
    // Both are alone now
    EXPECT_TRUE(value.IsSole());
    EXPECT_TRUE(other.IsSole());
}

// The case a std::shared_ptr's count gets wrong (docs/tasks/0769): a weak pointer locked after the check. Here it locks
// only while a strong pointer counts as a holder, so an edit then goes to a copy
TEST(SharedValueTest, AWeakPointerNeverSeesAnEdit)
{
    Strings value({ "a" });
    auto shared = value.ShareAsStd();
    const std::weak_ptr<const std::vector<std::string>> weak = shared;
    EXPECT_EQ(&*value, shared.get());
    EXPECT_FALSE(value.IsSole());
    value.Edit([](auto& items) { items.emplace_back("b"); });
    EXPECT_EQ(1U, weak.lock()->size());
    shared = value.ShareAsStd();
    shared.reset();
    EXPECT_TRUE(weak.expired());
    EXPECT_TRUE(value.IsSole());
}

TEST(SharedValueTest, TheStdPointerKeepsTheValueAlive)
{
    std::shared_ptr<const std::vector<std::string>> shared;
    {
        const Strings value({ std::string(100, 'a') });
        shared = value.ShareAsStd();
    }
    EXPECT_EQ(std::string(100, 'a'), shared->front());
}

TEST(SharedValueTest, AFailedCopyOrEditOfACopyChangesNothing)
{
    SharedValue<ThrowsOnCopy> value(ThrowsOnCopy(1));
    const auto other = value;
    bool called = false;
    EXPECT_THROW(value.Edit([&called](ThrowsOnCopy& item) {
        called = true;
        item.value = 2;
    }),
                 std::runtime_error);
    EXPECT_FALSE(called);
    EXPECT_EQ(1, value->value);

    Strings items({ "a" });
    const auto holder = items;
    EXPECT_THROW(items.Edit([](auto& list) {
        list.clear();
        throw std::runtime_error("edit");
    }),
                 std::runtime_error);
    EXPECT_EQ(1U, items->size());
    EXPECT_EQ(&*holder, &*items);
}

// TSan: another thread reads its holder and drops it, then this one edits in place. Only the count orders the two: with
// a relaxed load in IsSole, TSan reports the edit
TEST(SharedValueTest, EditsInPlaceAfterAnotherThreadLetGo)
{
    for (int round = 0; round != 100; ++round)
    {
        Strings value({ "a", "b" });
        const auto* before = &*value;
        std::size_t seen = 0;
        std::thread reader([copy = value, &seen]() mutable {
            seen = copy->size() + copy->front().size();
            copy = Strings();
        });
        while (!value.IsSole())
        {
            std::this_thread::yield();
        }
        value.Edit([](auto& items) { items.clear(); });
        reader.join();
        EXPECT_EQ(3U, seen);
        EXPECT_EQ(before, &*value);
        EXPECT_TRUE(value->empty());
    }
}

// TSan: another thread reads its holder, or locks a weak pointer, while this one edits. The weak pointer's control block
// counts as a holder, so the edit goes to a copy
TEST(SharedValueTest, EditsWhileAnotherThreadReads)
{
    for (int round = 0; round != 200; ++round)
    {
        Strings value({ "a", "b" });
        auto shared = value.ShareAsStd();
        const std::weak_ptr<const std::vector<std::string>> weak = shared;
        std::atomic<int> bad{ 0 };
        std::thread reader([copy = value, &weak, &bad]() mutable {
            const auto whole = [](const std::vector<std::string>& items) { return items.size() == 2 && items[0] == "a" && items[1] == "b"; };
            if (!whole(*copy))
            {
                bad.fetch_add(1, std::memory_order_relaxed);
            }
            copy = Strings();
            if (const auto locked = weak.lock(); locked && !whole(*locked))
            {
                bad.fetch_add(1, std::memory_order_relaxed);
            }
        });
        shared.reset();
        value.Edit([](auto& items) { items.clear(); });
        reader.join();
        EXPECT_EQ(0, bad.load());
        EXPECT_TRUE(value->empty());
    }
}
