#include "gtest/gtest.h"
#include "proc_utils.h"

namespace
{
using spectatord::max_buffer_size;
using spectatord::udp_info;
using spectatord::udp_info_t;

TEST(ProcUtils, max_buffer)
{
	// test repeated calls which should only read from the file once
	EXPECT_EQ(max_buffer_size("test-resources/rmem_max"), 65536);
	EXPECT_EQ(max_buffer_size("test-resources/rmem_max"), 65536);
	EXPECT_EQ(max_buffer_size("test-resources/rmem_max"), 65536);

	// get default when we can't read the file
	constexpr auto kDefault = 16777216;
	EXPECT_EQ(max_buffer_size("/foo/bar"), kDefault);
}

TEST(ProcUtils, udp_info)
{
	auto res = udp_info(1234, "test-resources/net_udp_1");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 166662);
	EXPECT_EQ(res->rx_queue_bytes, 0);

	res = udp_info(1235, "test-resources/net_udp_1");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 10);
	EXPECT_EQ(res->rx_queue_bytes, 0x100);

	res = udp_info(1, "test-resources/net_udp_1");
	ASSERT_FALSE(res.has_value());

	res = udp_info(1234, "/does-not-exist-dir/does-not-exist-file");
	ASSERT_FALSE(res.has_value());
}

TEST(ProcUtils, udp6_info)
{
	// a socket on `::` is only listed in /proc/net/udp6, where the addresses are 32 hex digits
	auto res = udp_info(1234, "test-resources/net_udp6_1");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 42);
	EXPECT_EQ(res->rx_queue_bytes, 0x200);

	res = udp_info(1, "test-resources/net_udp6_1");
	ASSERT_FALSE(res.has_value());
}

TEST(ProcUtils, udp_info_both_tables)
{
	// port 1234 is in both tables, so the values are added
	auto res = udp_info(1234, "test-resources/net_udp_1", "test-resources/net_udp6_1");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 166662 + 42);
	EXPECT_EQ(res->rx_queue_bytes, 0x200);

	// port 1235 is only in the IPv4 table
	res = udp_info(1235, "test-resources/net_udp_1", "test-resources/net_udp6_1");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 10);
	EXPECT_EQ(res->rx_queue_bytes, 0x100);

	// a missing table does not hide the other one
	res = udp_info(1234, "/does-not-exist-dir/does-not-exist-file", "test-resources/net_udp6_1");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 42);
	res = udp_info(1234, "test-resources/net_udp_1", "/does-not-exist-dir/does-not-exist-file");
	ASSERT_TRUE(res.has_value());
	EXPECT_EQ(res->num_dropped, 166662);

	res = udp_info(1, "test-resources/net_udp_1", "test-resources/net_udp6_1");
	ASSERT_FALSE(res.has_value());
}
}  // namespace
