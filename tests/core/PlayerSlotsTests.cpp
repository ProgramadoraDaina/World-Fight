#include "TestHarness.h"

#include "core/PlayerSlots.h"

using namespace wf::core;

TEST(slots_assign_first_two_devices_in_order) {
    PlayerSlots slots;
    slots.connect(10);
    slots.connect(20);
    CHECK(slots.playerFor(10) == Player::One);
    CHECK(slots.playerFor(20) == Player::Two);
}

TEST(slots_unknown_device_has_no_player) {
    PlayerSlots slots;
    CHECK(!slots.playerFor(99).has_value());
    slots.connect(1);
    CHECK(!slots.playerFor(99).has_value());
}

TEST(slots_disconnect_keeps_other_assignments) {
    PlayerSlots slots;
    slots.connect(10);
    slots.connect(20);
    slots.disconnect(10);
    CHECK(!slots.playerFor(10).has_value());
    CHECK(slots.playerFor(20) == Player::Two);
}

TEST(slots_reconnecting_device_takes_lowest_free_slot) {
    PlayerSlots slots;
    slots.connect(10);
    slots.connect(20);
    slots.disconnect(10);
    slots.connect(30);
    CHECK(slots.playerFor(30) == Player::One);
    CHECK(slots.playerFor(20) == Player::Two);
}

TEST(slots_third_device_waits_and_gets_freed_slot) {
    PlayerSlots slots;
    slots.connect(10);
    slots.connect(20);
    slots.connect(30);
    CHECK(!slots.playerFor(30).has_value());
    slots.disconnect(20);
    CHECK(slots.playerFor(10) == Player::One);
    CHECK(slots.playerFor(30) == Player::Two);
}

TEST(slots_waiting_devices_are_served_in_connection_order) {
    PlayerSlots slots;
    slots.connect(1);
    slots.connect(2);
    slots.connect(3);
    slots.connect(4);
    slots.disconnect(1);
    CHECK(slots.playerFor(3) == Player::One);
    CHECK(!slots.playerFor(4).has_value());
    slots.disconnect(3);
    CHECK(slots.playerFor(4) == Player::One);
}

TEST(slots_waiting_device_disconnecting_leaves_slots_untouched) {
    PlayerSlots slots;
    slots.connect(1);
    slots.connect(2);
    slots.connect(3);
    slots.disconnect(3);
    CHECK(slots.playerFor(1) == Player::One);
    CHECK(slots.playerFor(2) == Player::Two);
    slots.disconnect(1);
    CHECK(!slots.playerFor(3).has_value());
}

TEST(slots_duplicate_connect_is_a_no_op) {
    PlayerSlots slots;
    slots.connect(10);
    slots.connect(10);
    slots.connect(20);
    CHECK(slots.playerFor(10) == Player::One);
    CHECK(slots.playerFor(20) == Player::Two);
    slots.connect(20);
    CHECK(slots.playerFor(20) == Player::Two);
}

TEST(slots_unknown_disconnect_is_a_no_op) {
    PlayerSlots slots;
    slots.connect(10);
    slots.disconnect(77);
    CHECK(slots.playerFor(10) == Player::One);
}
