#include "test_config.h"

#include "server/phonon_hit_buffer.h"

#include <vector>

namespace {

PhononHit hit_at(float p_time) {
	PhononHit hit;
	hit.time = p_time;
	return hit;
}

// Times of everything in the buffer, oldest first
std::vector<float> times_in(const PhononHitBuffer &p_buffer) {
	std::vector<float> times;
	p_buffer.for_each([&times](const PhononHit &h) { times.push_back(h.time); });
	return times;
}

} // namespace

TEST_SUITE("PhononHitBuffer") {

TEST_CASE("a new buffer is empty with the requested capacity") {
	PhononHitBuffer buffer(4);
	CHECK(buffer.size() == 0);
	CHECK(buffer.capacity() == 4);
	CHECK_FALSE(buffer.is_full());
}

TEST_CASE("hits come back oldest first") {
	PhononHitBuffer buffer(4);
	buffer.push(hit_at(1.0f));
	buffer.push(hit_at(2.0f));
	buffer.push(hit_at(3.0f));

	CHECK(buffer.size() == 3);
	CHECK(buffer[0].time == 1.0f);
	CHECK(buffer[2].time == 3.0f);
	CHECK(times_in(buffer) == std::vector<float>{ 1.0f, 2.0f, 3.0f });
}

TEST_CASE("pushing into a full buffer overwrites the oldest hit") {
	PhononHitBuffer buffer(3);
	for (float t : { 1.0f, 2.0f, 3.0f }) {
		buffer.push(hit_at(t));
	}
	CHECK(buffer.is_full());

	buffer.push(hit_at(4.0f));
	buffer.push(hit_at(5.0f));

	CHECK(buffer.size() == 3);
	CHECK(times_in(buffer) == std::vector<float>{ 3.0f, 4.0f, 5.0f });
}

TEST_CASE("drop_older_than removes only hits before the cutoff") {
	PhononHitBuffer buffer(8);
	for (float t : { 1.0f, 2.0f, 3.0f, 4.0f }) {
		buffer.push(hit_at(t));
	}

	SUBCASE("cutoff in the middle") {
		buffer.drop_older_than(2.5f);
		CHECK(times_in(buffer) == std::vector<float>{ 3.0f, 4.0f });
	}
	SUBCASE("a hit exactly at the cutoff is kept") {
		buffer.drop_older_than(2.0f);
		CHECK(times_in(buffer) == std::vector<float>{ 2.0f, 3.0f, 4.0f });
	}
	SUBCASE("cutoff after everything empties the buffer") {
		buffer.drop_older_than(10.0f);
		CHECK(buffer.size() == 0);
	}
	SUBCASE("cutoff before everything keeps it all") {
		buffer.drop_older_than(0.0f);
		CHECK(buffer.size() == 4);
	}
}

TEST_CASE("the ring keeps working after wrapping around") {
	PhononHitBuffer buffer(3);
	for (float t : { 1.0f, 2.0f, 3.0f }) {
		buffer.push(hit_at(t));
	}
	buffer.drop_older_than(2.5f); // front has moved past the start of the storage
	buffer.push(hit_at(4.0f));
	buffer.push(hit_at(5.0f)); // these wrap around to the start of the storage

	CHECK(times_in(buffer) == std::vector<float>{ 3.0f, 4.0f, 5.0f });
	CHECK(buffer.is_full());
}

TEST_CASE("clear empties the buffer but keeps its capacity") {
	PhononHitBuffer buffer(4);
	buffer.push(hit_at(1.0f));
	buffer.push(hit_at(2.0f));

	buffer.clear();

	CHECK(buffer.size() == 0);
	CHECK(buffer.capacity() == 4);
	buffer.push(hit_at(3.0f));
	CHECK(times_in(buffer) == std::vector<float>{ 3.0f });
}

TEST_CASE("set_capacity resizes and drops stored hits") {
	PhononHitBuffer buffer(2);
	buffer.push(hit_at(1.0f));

	buffer.set_capacity(5);

	CHECK(buffer.capacity() == 5);
	CHECK(buffer.size() == 0);
}

TEST_CASE("a zero-capacity buffer ignores pushes") {
	PhononHitBuffer buffer(0);
	buffer.push(hit_at(1.0f));
	CHECK(buffer.size() == 0);
}

TEST_CASE("a hit keeps all its fields") {
	PhononHitBuffer buffer(2);
	PhononHit hit;
	hit.time = 1.25f;
	hit.energy = 0.5f;
	hit.frequency = 440.0f;
	hit.direction = godot::Vector2(1, 0);
	hit.bounces = 2;
	hit.emission_id = 42;
	hit.tag = godot::StringName("footstep");

	buffer.push(hit);

	const PhononHit &stored = buffer[0];
	CHECK(stored.energy == 0.5f);
	CHECK(stored.frequency == 440.0f);
	CHECK(stored.direction == godot::Vector2(1, 0));
	CHECK(stored.bounces == 2);
	CHECK(stored.emission_id == 42u);
	CHECK(stored.tag == godot::StringName("footstep"));
}

} // TEST_SUITE
