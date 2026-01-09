#ifndef CACHETHREADPOOL_HPP
#define CACHETHREADPOOL_HPP
#include "SyncQueue1.hpp"
#include <vector>
#include <thread>
#include <unordered_map>
#include <atomic>
#include <functional>
#include <iostream>
#include <memory>
#include<future>
using namespace std;
int MaxTaskCoubt = 2;
const int KeepAliveTime = 10;
class CachedThreadPool
{
public:
    using task = std::function<void()>;

private:
    unordered_map<thread::id, shared_ptr<thread>> m_threadMap;
    int m_coreThreadCount;        // 核心线程数
    int m_maxThreadCount;         // 最大线程数
    atomic_int m_threadCount;     // 当前线程数
    atomic_int m_idleThreadCount; // 空闲线程数
    mutable mutex mtx;
    SyncQueue1<task> m_queue;
    atomic_bool m_running;
    once_flag m_flag;
    void start(int numThreads)
    {
        m_running = true;
        m_threadCount = numThreads;
        for (int i = 0; i < numThreads; ++i)
        {
            auto tha = make_shared<thread>([this]()
                                           { this->run(); });
            m_threadMap.emplace(tha->get_id(), tha);
            m_idleThreadCount++;
        }
    }
    void run(){
        auto tid=this_thread::get_id();
        auto starttime=chrono::high_resolution_clock().now();
        while(m_running){
           task task;
           if(m_queue.Size()==0&&m_queue.Empty()){
               auto now=chrono::high_resolution_clock().now();
               auto idleDuration=chrono::duration_cast<chrono::seconds>(now - starttime).count();
               if(idleDuration>=KeepAliveTime&&m_threadCount.load()>m_coreThreadCount){
                   cout<<"thread "<<tid<<" is exiting due to idle timeout."<<endl;
                   m_threadCount--;
                   m_idleThreadCount--;
                   return;
               }
           }
           if(!m_queue.Take((task))&&m_running){
                m_idleThreadCount--;
                if(task){
                     task();
                }
                m_idleThreadCount++;
                starttime=chrono::high_resolution_clock().now();
           }
          }
    }
    void StopThreadGroup(){
     
    }
public:
    CachedThreadPool(int initNumThreads = 8, int taskPoolSize = MaxTaskCoubt) : m_coreThreadCount(initNumThreads), m_maxThreadCount(thread::hardware_concurrency() * 2 + 1), m_idleThreadCount(0), m_threadCount(0), m_queue(taskPoolSize), m_running(false)
    {
        start(m_coreThreadCount);
    }
    void Stop(){
        std::call_once(m_flag,[this](){StopThreadGroup();});
    }
    ~CachedThreadPool(){
        Stop();
    }
    template<typename F,typename...Args>
    void execute(F&& f,Args&&... args){
       auto task=make_shared<std::function<void()>>(std::bind(std::forward<F>(f),std::forward<Args>(args)...));
       if(m_queue.Put([task](){(*task)();})!=0){
        (*task)();
       }
    }
    template<typename F,typename...Args>   
    auto submit(F&&f ,Args&&... args)->future<decltype(f(args...))>{
        using ReturnType=decltype(f(args...));
        auto task=make_shared<std::packaged_task<ReturnType()>>(std::bind(std::forward<F>(f),std::forward<Args>(args)...));
        if(m_queue.Put([task](){(*task)();})!=0){
            (*task)();
        }
        if(m_idleThreadCount.load()<=0&&m_threadCount.load()<m_maxThreadCount){
            auto tha=make_shared<thread>([this](){this->run();});
            {
                lock_guard<mutex> lock(mtx);
                m_threadMap.emplace(tha->get_id(),tha);
            }
            m_threadCount++;
            m_idleThreadCount++;
        }
        return task->get_future();
    }
};
#endif