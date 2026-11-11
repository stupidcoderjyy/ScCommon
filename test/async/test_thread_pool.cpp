//
// Created by jiangyuyun3 on 2026/11/5.
//

#include <atomic>
#include <chrono>
#include <future>
#include <iostream>
#include <thread>
#include <vector>

#include "async/thread_pool.h"
#include "gtest/gtest.h"

namespace {

constexpr int kRounds = 10;
constexpr int kTasksPerRound = 50;
constexpr int kWorkerCount = 4;
constexpr int kAdditionResult = kTasksPerRound;
constexpr int kRoundSum = kTasksPerRound * kAdditionResult;

}  // namespace

using namespace sc::async;

TEST(ThreadPoolTest, StartAndStop) {
  for (int round = 0; round < kRounds; ++round) {
    ThreadPool pool(kWorkerCount);
    std::atomic total{0};
    std::vector<std::future<int>> futures;
    futures.reserve(kTasksPerRound);

    for (int i = 0; i < kTasksPerRound; ++i) {
      futures.push_back(pool.Enqueue([&total, i] {
        const int result = i + (kTasksPerRound - i);
        total.fetch_add(result, std::memory_order_relaxed);
        return result;
      }));
    }

    for (auto& future : futures) {
      EXPECT_EQ(kAdditionResult, future.get());
    }
    pool.WaitForAll();
    EXPECT_EQ(kRoundSum, total.load(std::memory_order_relaxed));

    pool.Stop();
    EXPECT_EQ(ThreadPool::kStopped, pool.state());
    EXPECT_THROW(pool.Enqueue([] {}), std::runtime_error);
  }

  std::cout << "已完成" << std::endl;
}

TEST(ThreadPoolTest, StopDropsQueuedWithoutWaiting) {
  ThreadPool pool(1);
  std::promise<void> started;
  std::promise<void> release;

  auto running = pool.Enqueue([&] {
    started.set_value();
    release.get_future().wait();
    return 1;
  });
  started.get_future().wait();
  auto queued = pool.Enqueue([] { return 2; });

  pool.Stop();
  EXPECT_EQ(ThreadPool::kStopped, pool.state());
  EXPECT_EQ(1u, pool.pending_tasks());
  EXPECT_THROW(queued.get(), std::future_error);
  EXPECT_THROW(pool.Enqueue([] { return 3; }), std::runtime_error);

  release.set_value();
  EXPECT_EQ(1, running.get());
  pool.WaitForAll();
  EXPECT_EQ(0u, pool.pending_tasks());
}

TEST(ThreadPoolTest, PauseAndWaitWaitsOnlyForRunningTasks) {
  ThreadPool pool(1);
  std::promise<void> started;
  std::promise<void> release;
  std::atomic<bool> queued_started{false};

  auto running = pool.Enqueue([&] {
    started.set_value();
    release.get_future().wait();
    return 1;
  });
  started.get_future().wait();
  auto queued = pool.Enqueue([&] {
    queued_started.store(true, std::memory_order_relaxed);
    return 2;
  });

  auto paused = std::async(std::launch::async, [&] { pool.PauseAndWait(); });
  EXPECT_EQ(std::future_status::timeout,
            paused.wait_for(std::chrono::milliseconds(20)));
  release.set_value();
  EXPECT_EQ(1, running.get());
  EXPECT_EQ(std::future_status::ready,
            paused.wait_for(std::chrono::seconds(1)));
  paused.get();
  EXPECT_EQ(ThreadPool::kPaused, pool.state());
  EXPECT_EQ(1u, pool.pending_tasks());
  EXPECT_FALSE(queued_started.load(std::memory_order_relaxed));

  pool.Resume();
  EXPECT_EQ(2, queued.get());
  pool.WaitForAll();
  EXPECT_TRUE(queued_started.load(std::memory_order_relaxed));
}

TEST(ThreadPoolTest, PauseAndResume) {
  for (int round = 0; round < kRounds; ++round) {
    ThreadPool pool(kWorkerCount);
    std::atomic completed{0};
    std::vector<std::future<int>> futures;
    futures.reserve(kTasksPerRound);

    pool.Pause();
    EXPECT_EQ(ThreadPool::kPaused, pool.state());

    for (int i = 0; i < kTasksPerRound; ++i) {
      futures.push_back(pool.Enqueue([&completed, i] {
        const int result = i + (kTasksPerRound - i);
        completed.fetch_add(1, std::memory_order_relaxed);
        return result;
      }));
    }

    EXPECT_EQ(kTasksPerRound, pool.pending_tasks());
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_EQ(0, completed.load(std::memory_order_relaxed));

    pool.Resume();
    EXPECT_EQ(ThreadPool::kRunning, pool.state());

    for (auto& future : futures) {
      EXPECT_EQ(kAdditionResult, future.get());
    }
    pool.WaitForAll();
    EXPECT_EQ(kTasksPerRound, completed.load(std::memory_order_relaxed));

    pool.Stop();
    EXPECT_EQ(ThreadPool::kStopped, pool.state());
  }

  std::cout << "已完成" << std::endl;
}
