//
// Created by jiangyuyun3 on 2026/11/5.
//

#ifndef SCCOMMON_THREAD_POOL_H
#define SCCOMMON_THREAD_POOL_H
#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace sc::async {

class ThreadPool {
 public:
  enum State { kRunning, kPaused, kStopped };

  explicit ThreadPool(
      std::uint32_t threads = std::thread::hardware_concurrency()) {
    if (threads == 0) threads = 1;
    workers_.reserve(threads);
    for (std::uint32_t i = 0; i < threads; ++i) {
      workers_.emplace_back([this] { WorkerLoop(); });
    }
  }

  ~ThreadPool() {
    Stop();
    WaitForAll();
    workers_.clear();
  }

  ThreadPool(const ThreadPool&) = delete;
  ThreadPool& operator=(const ThreadPool&) = delete;

  template <class F, class... Args>
    requires std::invocable<std::decay_t<F>, std::decay_t<Args>...>
  auto Enqueue(F&& f, Args&&... args)
      -> std::future<std::invoke_result_t<F, Args...>> {
    using ReturnType = std::invoke_result_t<F, Args...>;
    auto task = std::make_shared<std::packaged_task<ReturnType()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...));
    auto future = task->get_future();
    {
      std::unique_lock lock(mutex_worker_);
      EnsureNotStopped();
      tasks_.emplace([task] { (*task)(); });
      // release 保证写操作完成后再修改 pending_tasks_
      pending_tasks_.fetch_add(1, std::memory_order_release);
    }
    cv_queue_.notify_one();
    return future;
  }

  void Stop() {
    std::unique_lock lock(mutex_worker_);
    state_.store(kStopped, std::memory_order_relaxed);
    const auto discarded = tasks_.size();
    decltype(tasks_) empty_tasks;
    tasks_.swap(empty_tasks);
    pending_tasks_.fetch_sub(discarded, std::memory_order_release);
    cv_queue_.notify_all();
  }

  void Pause() {
    std::unique_lock lock(mutex_worker_);
    EnsureNotStopped();
    state_.store(kPaused, std::memory_order_relaxed);
  }

  void PauseAndWait() {
    std::unique_lock lock(mutex_worker_);
    EnsureNotStopped();
    state_.store(kPaused, std::memory_order_relaxed);
    cv_finished_.wait(lock, [this] {
      return pending_tasks_.load(std::memory_order_acquire) == tasks_.size();
    });
  }

  void Resume() {
    {
      std::unique_lock lock(mutex_worker_);
      state_.store(kRunning, std::memory_order_relaxed);
      EnsureNotStopped();
    }
    cv_queue_.notify_all();
  }

  void WaitForAll() {
    std::unique_lock lock(mutex_worker_);
    cv_finished_.wait(lock, [this] {
      return pending_tasks_.load(std::memory_order_acquire) == 0;
    });
  }

  State state() const { return state_.load(std::memory_order_relaxed); }

  std::size_t pending_tasks() const {
    return pending_tasks_.load(std::memory_order_relaxed);
  }

 private:
  void WorkerLoop() {
    while (true) {
      std::function<void()> task;
      bool has_task = false;
      {
        std::unique_lock lock(mutex_worker_);
        // 条件不满足释放lock，唤醒后重新加锁
        cv_queue_.wait(lock, [this] {
          const auto s = state();
          return s == kStopped || (s == kRunning && !tasks_.empty());
        });
        if (state() == kStopped && tasks_.empty()) {
          break;  // 线程退出
        }
        if (!tasks_.empty()) {
          task = std::move(tasks_.front());
          tasks_.pop();
          has_task = true;
        }
      }
      if (!has_task) {
        continue;
      }
      // 执行任务
      task();
      {
        // 确保PauseAndWait进入等待后，再减小计数
        std::unique_lock lock(mutex_worker_);
        pending_tasks_.fetch_sub(1, std::memory_order_release);
      }
      cv_finished_.notify_all();
    }
  }

  void EnsureNotStopped() const {
    if (state() == kStopped) {
      throw std::runtime_error("Pool stopped");
    }
  }

  std::queue<std::function<void()>> tasks_;
  std::atomic<State> state_{kRunning};
  std::atomic<std::size_t> pending_tasks_{0};
  mutable std::mutex mutex_worker_;  // 保护工作线程的状态判断和取任务
  std::condition_variable cv_finished_;
  std::condition_variable cv_queue_;
  std::vector<std::jthread> workers_;
};

}  // namespace sc::async

#endif  // SCCOMMON_THREAD_POOL_H
