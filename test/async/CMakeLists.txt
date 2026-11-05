add_test_target(test_async
    SOURCES test_thread_pool.cpp
    LIBS sc::async
)