#include <gtest/gtest.h>

#include "common/threads/queue.h"

TEST(QueueSmoke, PushPop) {
    Queue<int> q;
    q.push(42);
    EXPECT_EQ(q.pop(), 42);
}
