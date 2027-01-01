#include <jinja2cpp/binding/nlohmann_json.h>
#include <jinja2cpp/json_adapter.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>

#include "conformance.h"

#include <gtest/gtest.h>

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

// The rendering rows live in the conformance suite (conformance.h), which runs them on both nlohmann types; this
// file keeps what is specific to the binding: its traits, its pointer overloads of Reflect (docs/tasks/0311)

// Reflect(const std::shared_ptr<J>&) shares the document: it outlives the caller's pointer (task 0311)
TEST(NlohmannJsonOwnershipTest, ConstSharedPtrLvalueKeepsTheDocumentAlive)
{
    auto doc = std::make_shared<nlohmann::json>(nlohmann::json::parse(R"({"a": [1, 2, {"b": "kept"}]})"));
    std::weak_ptr<nlohmann::json> weak = doc;
    const std::shared_ptr<nlohmann::json>& constRef = doc;
    std::optional<jinja2::Value> view = jinja2::Reflect(constRef);
    doc.reset();
    ASSERT_FALSE(weak.expired());

    jinja2::Template tpl;
    ASSERT_TRUE(tpl.Load("{{ j.a[2].b }}|{{ j.a|length }}"));
    {
        const jinja2::ValuesMap params{ { "j", *view } };
        EXPECT_EQ("kept|3", tpl.RenderAsString(params).value());
    }

    view.reset();
    EXPECT_TRUE(weak.expired());
}

// The view never changes a shared document, even when it drops the last reference: a weak_ptr may be locked on another
// thread meanwhile. The deleter runs once no pointer reaches the document, and sees it whole (task 0769)
TEST(NlohmannJsonOwnershipTest, LastViewLeavesTheSharedDocumentWhole)
{
    const auto base = nlohmann::json::parse(R"({"a": [1, 2, {"b": "kept"}]})");
    nlohmann::json atDelete;
    bool deleted = false;
    std::shared_ptr<nlohmann::json> doc(new nlohmann::json(base), [&atDelete, &deleted](nlohmann::json* owned) {
        atDelete = *owned;
        deleted = true;
        delete owned;
    });
    std::optional<jinja2::Value> view = jinja2::Reflect(std::move(doc));
    EXPECT_FALSE(deleted);
    view.reset();
    EXPECT_TRUE(deleted);
    EXPECT_EQ(base, atDelete);
}

// A pointer that does not own the document (an aliasing one, a no-op deleter) leaves it to its owner (task 0769)
TEST(NlohmannJsonOwnershipTest, LastViewLeavesADocumentOwnedElsewhereWhole)
{
    const auto base = nlohmann::json::parse(R"({"a": [1, 2, 3]})");
    nlohmann::json doc = base;
    auto owner = std::make_shared<int>(0);
    std::shared_ptr<nlohmann::json> alias(owner, &doc);
    owner.reset(); // `alias` holds the last reference to it
    jinja2::Reflect(std::move(alias));
    EXPECT_EQ(base, doc);
    jinja2::Reflect(std::shared_ptr<nlohmann::json>(&doc, [](nlohmann::json*) {}));
    EXPECT_EQ(base, doc);
}

// A host's cache locks its weak_ptr while the last Value drops: it gets nothing or the whole document (task 0769)
TEST(NlohmannJsonOwnershipTest, WeakPtrLockedWhileTheLastViewDrops)
{
    const nlohmann::json base(nlohmann::json::array_t(200, 1));
    for (int round = 0; round < 200; ++round)
    {
        auto doc = std::make_shared<nlohmann::json>(base);
        const std::weak_ptr<nlohmann::json> cache = doc;
        std::optional<jinja2::Value> view = jinja2::Reflect(std::move(doc));
        std::atomic<bool> ready{ false };
        std::atomic<bool> start{ false };
        std::shared_ptr<nlohmann::json> locked;
        std::thread reader([&] {
            ready = true;
            while (!start)
            {
                std::this_thread::yield();
            }
            locked = cache.lock();
        });
        while (!ready)
        {
            std::this_thread::yield();
        }
        start = true;
        view.reset();
        reader.join();
        ASSERT_TRUE(!locked || *locked == base) << "round " << round;
    }
}

TEST(NlohmannJsonOwnershipTest, NullPointerIsAnEmptyValue)
{
    EXPECT_TRUE(jinja2::Reflect(static_cast<const nlohmann::json*>(nullptr)).IsNone());
    EXPECT_TRUE(jinja2::Reflect(static_cast<const nlohmann::ordered_json*>(nullptr)).IsNone());
    EXPECT_TRUE(jinja2::Reflect(std::shared_ptr<nlohmann::json>()).IsNone());
}

// Release empties a document without allocating, and Copy builds an equal one, for both nlohmann types (task 0487)
template<typename T>
class NlohmannReleaseTest : public ::testing::Test
{
};
using NlohmannJsonTypes = ::testing::Types<nlohmann::json, nlohmann::ordered_json>;
struct NlohmannJsonTypeNames
{
    template<typename T>
    static std::string GetName(int /*index*/)
    {
        return std::is_same_v<T, nlohmann::json> ? "json" : "ordered_json";
    }
};
TYPED_TEST_SUITE(NlohmannReleaseTest, NlohmannJsonTypes, NlohmannJsonTypeNames);

TYPED_TEST(NlohmannReleaseTest, ReleaseEmptiesAndCopyKeepsTheOrder)
{
    using Json = TypeParam;
    using Traits = jinja2::JsonTraits<Json>;
    static_assert(noexcept(Traits::Release(std::declval<Json&>())));
    const auto doc = Json::parse(R"({"z": [1, [2, [], {}], {"y": "text", "x": [null, true, 2.5]}], "a": {}, "m": "s", "b": [[[[]]]]})");
    Json copy;
    Traits::Copy(doc, copy);
    EXPECT_EQ(doc, copy);
    EXPECT_EQ(doc.dump(), copy.dump()); // the same member order, which ordered_json keeps from the text

    Traits::Release(copy);
    EXPECT_TRUE(copy.is_object());
    EXPECT_TRUE(copy.empty());

    Json scalar = "text";
    Traits::Release(scalar);
    EXPECT_EQ("text", scalar);
}

// Past the 256 ancestors the drain keeps, it starts again from the root: a chain much deeper than that, and a wide
// level below it, still end empty
TYPED_TEST(NlohmannReleaseTest, ReleaseEmptiesADeepDocument)
{
    using Json = TypeParam;
    Json doc = Json::array();
    Json* cur = &doc;
    for (int level = 0; level < 1000; ++level)
    {
        if (level % 2 == 0)
        {
            cur->push_back(level);
            cur->push_back(Json::object());
            cur = &(*cur)[1]["k"];
            *cur = Json::array();
        }
        else
        {
            cur->push_back(Json::array());
            cur = &(*cur)[0];
        }
    }
    for (int item = 0; item < 1000; ++item)
    {
        cur->push_back(Json::array({ item, "s" }));
    }
    jinja2::JsonTraits<Json>::Release(doc);
    EXPECT_TRUE(doc.is_array());
    EXPECT_TRUE(doc.empty());
}

// Copy appends the members in order (no lookup per key) and hands a deep document to nlohmann's own copy past
// its depth cap; Release bounds its work on a chain far deeper than its ancestor ring and leaves the rest to the
// destructor
TYPED_TEST(NlohmannReleaseTest, WideAndDeepDocuments)
{
    using Json = TypeParam;
    using Traits = jinja2::JsonTraits<Json>;
    Json wide = Json::object();
    for (int key = 3000; key > 0; --key)
    {
        wide["k" + std::to_string(key)] = Json::array({ key });
    }
    Json wideCopy;
    Traits::Copy(wide, wideCopy);
    EXPECT_EQ(wide.dump(), wideCopy.dump());
    Traits::Release(wideCopy);
    EXPECT_TRUE(wideCopy.empty());

    Json deep = Json::array();
    Json* cur = &deep;
    for (int level = 0; level < 100000; ++level)
    {
        cur->push_back(Json::array());
        cur = &cur->back();
    }
    cur->push_back("leaf");
    Json deepCopy;
    {
        Json shallow = Json::array();
        Json* at = &shallow;
        for (int level = 0; level < 400; ++level)
        {
            at->push_back(Json::object({ { "k", Json::array() } }));
            at = &at->back()["k"];
        }
        Traits::Copy(shallow, deepCopy);
        EXPECT_EQ(shallow, deepCopy);
        Traits::Release(deepCopy);
        Traits::Release(shallow);
    }
    Traits::Release(deep); // bounded: returns with part of the chain left
    EXPECT_TRUE(deep.is_array());
}

// The view of a std::shared_ptr leaves the document to its other owners, and destroys it with the last reference
TEST(NlohmannJsonOwnershipTest, SharedDocumentDiesWithTheLastReference)
{
    const auto* const text = R"({"a": [1, 2]})";
    auto doc = std::make_shared<nlohmann::json>(nlohmann::json::parse(text));
    std::optional<jinja2::Value> view = jinja2::Reflect(doc);
    view.reset();
    EXPECT_EQ(nlohmann::json::parse(text), *doc);

    std::weak_ptr<nlohmann::json> weak = doc;
    view = jinja2::Reflect(std::move(doc));
    jinja2::Template tpl;
    ASSERT_TRUE(tpl.Load("{{ j.a|join(',') }}"));
    EXPECT_EQ("1,2", tpl.RenderAsString(jinja2::ValuesMap{ { "j", *view } }).value());
    view.reset();
    EXPECT_TRUE(weak.expired());
}

// ordered_json keeps its members in a vector: the view of a large object indexes them (docs/tasks/0732)
TEST(NlohmannJsonOrderedTest, LargeObjectFindsEveryKey)
{
    nlohmann::ordered_json doc = nlohmann::ordered_json::object();
    for (int idx = 999; idx >= 0; --idx)
    {
        doc["k" + std::to_string(idx)] = idx;
    }
    const nlohmann::ordered_json same = doc;
    const jinja2::ValuesMap params{ { "d", jinja2::Reflect(&doc) }, { "e", jinja2::Reflect(&same) } };
    jinja2::Template tpl;
    ASSERT_TRUE(tpl.Load("{% set ns = namespace(n=0) %}{% for k in d %}{% set ns.n = ns.n + d[k] %}{% endfor %}{{ ns.n }}|{{ d == e }}|{{ d.k7 }}|{{ 'k1000' in d }}"));
    EXPECT_EQ("499500|True|7|False", tpl.RenderAsString(params).value());

    // The document changes between two renders of one view: a key it has now is found, and an array has no keys
    doc.erase("k50");
    doc["renamed"] = 7;
    ASSERT_TRUE(tpl.Load("{{ d.renamed }}|{{ 'renamed' in d }}|{{ d.k50 is defined }}"));
    EXPECT_EQ("7|True|False", tpl.RenderAsString(params).value());
    doc = std::vector<int>(1000);
    ASSERT_TRUE(tpl.Load("{{ d.k7 is defined }}"));
    EXPECT_EQ("False", tpl.RenderAsString(params).value());
}

// The nlohmann traits are viewable and copyable
static_assert(jinja2::IsJsonViewable<nlohmann::json> && jinja2::IsJsonCopyable<nlohmann::json>);
static_assert(jinja2::IsJsonViewable<nlohmann::ordered_json> && jinja2::IsJsonCopyable<nlohmann::ordered_json>);

namespace
{
struct NlohmannSorted
{
    using Json = nlohmann::json;
    static Json Parse(std::string_view text) { return Json::parse(text.begin(), text.end()); }
    static constexpr bool kSortedKeys = true;
    static constexpr bool kViewable = true;
    static constexpr bool kBigIntText = false;
    static constexpr bool kViewDuplicateKeys = false; // the parser keeps the last value
};

struct NlohmannOrdered
{
    using Json = nlohmann::ordered_json;
    static Json Parse(std::string_view text) { return Json::parse(text.begin(), text.end()); }
    static constexpr bool kSortedKeys = false;
    static constexpr bool kViewable = true;
    static constexpr bool kBigIntText = false;
    static constexpr bool kViewDuplicateKeys = false;
};

} // namespace

using NlohmannBindings = ::testing::Types<NlohmannSorted, NlohmannOrdered>;
INSTANTIATE_TYPED_TEST_SUITE_P(Nlohmann, JsonConformance, NlohmannBindings, JsonBindingNames);
