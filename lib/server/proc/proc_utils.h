#pragma once

#include <cstdint>
#include <optional>

namespace spectatord
{
// get the maximum buffer size available on the system
int max_buffer_size(const char* proc_file = "/proc/sys/net/core/rmem_max");

struct udp_info_t
{
	// total number of packets dropped between min_port and max_port
	int64_t num_dropped;
	// size of receive queue in bytes
	int64_t rx_queue_bytes;
};

// read one table of udp sockets, such as /proc/net/udp or /proc/net/udp6
std::optional<udp_info_t> udp_info(int port, const char* proc_file);

// read the sockets of a port from both the given IPv4 and IPv6 tables. If the port is in both, the
// values are added.
std::optional<udp_info_t> udp_info(int port, const char* proc_file_v4, const char* proc_file_v6);

// read the sockets of a port from both the IPv4 and the IPv6 tables, which are separate files. The
// daemon listens on `::` by default, and that socket is only listed in /proc/net/udp6. If the port is
// in both, the values are added.
std::optional<udp_info_t> udp_info(int port);

}  // namespace spectatord
