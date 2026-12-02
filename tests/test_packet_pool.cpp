#include "test_config.h"

#include "server/phonon_packet_pool.h"

#include <set>

TEST_SUITE("PhononPacketPool") {

TEST_CASE("a new pool has no active packets") {
	PhononPacketPool pool(8);
	CHECK(pool.get_active_count() == 0);
}

TEST_CASE("request_packet hands out an active packet") {
	PhononPacketPool pool(8);
	PhononPacket *packet = pool.request_packet();

	REQUIRE(packet != nullptr);
	CHECK(packet->active);
	CHECK(pool.get_active_count() == 1);
}

TEST_CASE("every request gets a different packet") {
	PhononPacketPool pool(8);
	std::set<PhononPacket *> seen;
	for (int i = 0; i < 8; i++) {
		seen.insert(pool.request_packet());
	}
	CHECK(seen.size() == 8);
	CHECK(seen.count(nullptr) == 0);
	CHECK(pool.get_active_count() == 8);
}

TEST_CASE("an exhausted pool returns nullptr instead of growing") {
	PhononPacketPool pool(2);
	pool.request_packet();
	pool.request_packet();

	CHECK(pool.request_packet() == nullptr);
	CHECK(pool.get_active_count() == 2);
}

TEST_CASE("a recycled packet is reset and can be handed out again") {
	PhononPacketPool pool(1);
	PhononPacket *packet = pool.request_packet();
	REQUIRE(packet != nullptr);
	packet->energy = 5.0f;
	packet->bounce_count = 3;
	packet->distance_travelled = 120.0f;

	pool.recycle_packet(*packet);

	CHECK_FALSE(packet->active);
	CHECK(packet->energy == 0.0f);
	CHECK(packet->bounce_count == 0);
	CHECK(packet->distance_travelled == 0.0f);
	CHECK(pool.get_active_count() == 0);

	// Pool of one: the only packet must come back
	CHECK(pool.request_packet() == packet);
}

TEST_CASE("clear_pool frees every packet") {
	PhononPacketPool pool(4);
	for (int i = 0; i < 4; i++) {
		pool.request_packet();
	}

	pool.clear_pool();

	CHECK(pool.get_active_count() == 0);
	CHECK(pool.request_packet() != nullptr);
}

TEST_CASE("for_each_active visits only active packets") {
	PhononPacketPool pool(8);
	PhononPacket *a = pool.request_packet();
	PhononPacket *b = pool.request_packet();
	PhononPacket *c = pool.request_packet();
	pool.recycle_packet(*b);

	std::set<PhononPacket *> visited;
	pool.for_each_active([&visited](PhononPacket &p) { visited.insert(&p); });

	CHECK(visited == std::set<PhononPacket *>{ a, c });
}

TEST_CASE("for_each_active can modify packets") {
	PhononPacketPool pool(4);
	pool.request_packet();
	pool.request_packet();

	pool.for_each_active([](PhononPacket &p) { p.energy = 1.5f; });

	int checked = 0;
	const PhononPacketPool &read_only = pool;
	read_only.for_each_active([&checked](const PhononPacket &p) {
		CHECK(p.energy == 1.5f);
		checked++;
	});
	CHECK(checked == 2);
}

} // TEST_SUITE
