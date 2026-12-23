#include "tags.h"
#include <gtest/gtest.h>
#include <fmt/format.h>

namespace
{

using spectator::Tags;
TEST(Tags, Init)
{
	Tags t;
	EXPECT_EQ(t.size(), 0);

	t.add("k2", "v2");
	EXPECT_EQ(t.size(), 1);
	t.add("k1", "some-value");
	EXPECT_EQ(t.size(), 2);
	t.add("k1", "v1");
	EXPECT_EQ(t.size(), 2);

	Tags t2{{"k1", "v1"}, {"k2", "v3"}};
	t2.add("k2", "v2");

	EXPECT_EQ(t, t2);
}

TEST(Tags, Hash)
{
	Tags t;
	t.add("k1", "v1");
	t.add("k1", "v1.1");
	t.add("k2", "v2");

	Tags t2{{"k2", "v2"}, {"k1", "v1.1"}};
	EXPECT_EQ(t, t2);
	EXPECT_EQ(t.hash(), t2.hash());
}

TEST(Tags, At)
{
	Tags t;
	for (auto i = 0; i < 16; ++i)
	{
		t.add(fmt::format("K{}", i), fmt::format("V{}", i));
	}
	t.add("A000", "V000");

	using spectator::intern_str;
	for (auto i = 15; i >= 0; --i)
	{
		auto k = intern_str(fmt::format("K{}", i));
		auto v = intern_str(fmt::format("V{}", i));
		EXPECT_EQ(t.at(k), v);
	}
	auto k = intern_str("A000");
	auto v = intern_str("V000");
	EXPECT_EQ(t.at(k), v);
}

// add n tags of the form K<num> = V<num>
auto prepare_tags(Tags* tags) -> void
{
	for (auto i = 0; i < 16; ++i)
	{
		tags->add(fmt::format("K{}", i), fmt::format("V{}", i));
	}
}

auto verify_tags(const Tags& tags, int n) -> void
{
	ASSERT_TRUE(tags.capacity() >= (size_t)n);
	for (auto i = n - 1; i >= 0; --i)
	{
		auto k = spectator::intern_str(fmt::format("K{}", i));
		auto v = spectator::intern_str(fmt::format("V{}", i));
		EXPECT_EQ(tags.at(k), v);
	}
}

TEST(Tags, Copy)
{
	for (auto size = 1; size < 16; ++size)
	{
		Tags t;
		prepare_tags(&t);

		Tags t2{t};
		ASSERT_EQ(t2.size(), t.size());
		ASSERT_TRUE(t2.capacity() >= t2.size());
		ASSERT_TRUE(t2.capacity() >= t.size());
		verify_tags(t, size);
	}
}

TEST(Tags, Copy_Add)
{
	using spectator::intern_str;
	for (auto size = 15; size < 16; ++size)
	{
		Tags t;
		prepare_tags(&t);
		Tags t2{t};

		// add to the end
		t2.add(fmt::format("K{}", size), fmt::format("V{}", size));

		// add to the beginning
		t2.add("A000", "V000");

		// add to the middle
		t2.add(fmt::format("K{}-", size), "V000");

		verify_tags(t2, size + 1);
		auto k = intern_str("A000");
		auto v = intern_str("V000");
		EXPECT_EQ(t2.at(k), v);

		k = intern_str(fmt::format("K{}-", size + 1));
		EXPECT_EQ(t2.at(k), t.at(v));
	}
}

auto make_tags(const std::string& prefix, int n) -> spectator::Tags
{
	spectator::Tags t;
	for (auto i = 0; i < n; ++i)
	{
		t.add(fmt::format("{}k{:02}", prefix, i), fmt::format("{}v{:02}", prefix, i));
	}
	return t;
}

TEST(Tags, MoveAssign)
{
	using spectator::intern_str;
	// large over large: the old storage is released, and more tags can be added after
	auto t = make_tags("a", 20);
	t = make_tags("b", 30);
	EXPECT_EQ(t.size(), 30);
	EXPECT_FALSE(t.has(intern_str("ak00")));
	EXPECT_EQ(t.at(intern_str("bk29")), intern_str("bv29"));
	for (auto i = 30; i < 100; ++i)
	{
		t.add(fmt::format("bk{:02}", i), fmt::format("bv{:02}", i));
	}
	EXPECT_EQ(t.size(), 100);
	EXPECT_EQ(t.at(intern_str("bk99")), intern_str("bv99"));
	EXPECT_EQ(t.at(intern_str("bk00")), intern_str("bv00"));

	// large over small, and small over large
	auto small = make_tags("c", 2);
	small = make_tags("d", 20);
	EXPECT_EQ(small.size(), 20);
	EXPECT_EQ(small.at(intern_str("dk19")), intern_str("dv19"));
	small = make_tags("e", 3);
	EXPECT_EQ(small.size(), 3);
	EXPECT_EQ(small.at(intern_str("ek02")), intern_str("ev02"));
	EXPECT_FALSE(small.has(intern_str("dk19")));

	// the same object
	auto& same = small;
	small = std::move(same);
	EXPECT_EQ(small.size(), 3);
}

}  // namespace