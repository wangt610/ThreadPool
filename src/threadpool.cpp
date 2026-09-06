// 线程池模块动态库编译单元
//
// 本模块四个线程池（FixedThreadPool / CachedThreadPool /
// ScheduledThreadPool / WorkStealingPool）全部是头文件内联类，
// 任务队列 SyncQueue / SyncQueue1 / SyncQueue2 是类模板。
// 仅 #include 头文件不会在动态库中产生任何导出符号，因此本文件：
//   1. 对任务队列模板按 task = std::function<void()> 显式实例化；
//   2. 提供外部链接函数引用各池的公开接口，强制内联成员函数代码发射到 .so。
// 该函数本身无需被调用（保留符号即可），也不会启动任何线程。

#include "CacheThreadPool.hpp"
#include "FiexdThreadPool.hpp"
#include "ScheduledThreadPool.hpp"
#include "WorkStealingPool.hpp"

// 1. 显式实例化任务队列模板（模板位于全局命名空间）
template class SyncQueue<std::function<void()>>;
template class SyncQueue1<std::function<void()>>;
template class SyncQueue2<std::function<void()>>;

// 2. 引用各池公开接口，强制发射内联成员函数符号（外部链接，不可放入匿名命名空间）
void threadpool_emit_pool_symbols()
{
    FixedThreadPool fixed(1, 4);
    fixed.AddTask([] {});
    fixed.Stop();

    CachedThreadPool cached(1, 4);
    cached.execute([] {});
    (void)cached.submit([] { return 0; });
    cached.Stop();

    WorkStealingPool stealing(4, 1);
    std::function<void()> task = [] {};
    stealing.addTask(task);
    stealing.addTask([] {});
    (void)stealing.submit([] { return 0; });
    stealing.Stop();

    ScheduledThreadPool scheduled(4, 1);
    scheduled.execute(0, [] {});
    (void)scheduled.submit(0, [] { return 0; });
    scheduled.Stop();
}
