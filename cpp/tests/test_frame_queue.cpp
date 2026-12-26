#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "frame_queue.hpp"

using namespace std::chrono_literals;

TEST(DropOldestQueue, PopsInOrder) {
    DropOldestQueue<int> q(3);
    q.push(1);
    q.push(2);
    EXPECT_EQ(q.pop(), 1);
    EXPECT_EQ(q.pop(), 2);
}

TEST(DropOldestQueue, FullQueueDropsOldest) {
    DropOldestQueue<int> q(2);
    q.push(1);
    q.push(2);
    q.push(3);
    EXPECT_EQ(q.dropped(), 1u);
    EXPECT_EQ(q.pop(), 2);
    EXPECT_EQ(q.pop(), 3);
}

TEST(DropOldestQueue, CloseDrainsThenEnds) {
    DropOldestQueue<int> q(2);
    q.push(1);
    q.close();
    EXPECT_EQ(q.pop(), 1);
    EXPECT_EQ(q.pop(), std::nullopt);
}

TEST(DropOldestQueue, PushAfterCloseIsIgnored) {
    DropOldestQueue<int> q(2);
    q.close();
    q.push(1);
    EXPECT_EQ(q.pop(), std::nullopt);
}

TEST(DropOldestQueue, PopWaitsForProducer) {
    DropOldestQueue<int> q(1);
    std::jthread producer([&] {
        std::this_thread::sleep_for(20ms);
        q.push(7);
    });
    EXPECT_EQ(q.pop(), 7);
}

TEST(DropOldestQueue, CloseWakesWaitingConsumer) {
    DropOldestQueue<int> q(1);
    std::jthread closer([&] {
        std::this_thread::sleep_for(20ms);
        q.close();
    });
    EXPECT_EQ(q.pop(), std::nullopt);
}

TEST(DropOldestQueue, FastProducerSlowConsumerLosesNothingSilently) {
    // Like camera -> inference: every item is either received or counted as dropped,
    // and the consumer never sees items out of order.
    constexpr int kItems = 10000;
    DropOldestQueue<int> q(1);
    std::vector<int> received;
    std::jthread consumer([&] {
        while (auto v = q.pop()) received.push_back(*v);
    });
    for (int i = 0; i < kItems; ++i) q.push(i);
    q.close();
    consumer.join();

    EXPECT_EQ(received.size() + q.dropped(), static_cast<size_t>(kItems));
    EXPECT_TRUE(std::is_sorted(received.begin(), received.end()));
    ASSERT_FALSE(received.empty());
    EXPECT_EQ(received.back(), kItems - 1);  // the newest item is never dropped
}
