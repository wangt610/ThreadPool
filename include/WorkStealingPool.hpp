#ifndef WORKSTEALINGPOOL_HPP
#define WORKSTEALINGPOOL_HPP
#include "SyncQueue2.hpp"
#include <vector>
#include <thread>
#include <atomic>
#include<future>
#include<list>
#include <functional>
#include <iostream>
using namespace std;
class WorkStealingPool{
    public:
    using task=std::function<void()>;
    private:
    size_t m_numthreads;
    vector<thread> m_threads;
    atomic_bool m_running;
    SyncQueue2<task> m_queues;
    std::once_flag m_flag;
    void Start(int numthreads){
        m_running=true;
        for(int i=0;i<numthreads;++i){
            m_threads.emplace_back([this,i](){this->Run(i);});
        }
    }
    void Run(int index){
        while(m_running.load()){
           std::list<task>t;
           if(m_queues.Take(index,t)==0){
               for(auto& f:t){
                   if(f){
                       f();
                   }
               }
            }else{
                int i=threadnum();
                if(i!=index&&m_queues.Take(i,t)==0){
                    for(auto& f:t){
                        if(f){
                            cout<<"thread "<<index<<" stole task from thread "<<i<<endl;
                            f();
                        }
                    }
            }
        }
    }
}
    int threadnum(){
        return rand()%m_numthreads;
    }
      void StopThread(){
        m_queues.Stop();
        m_running.store(false);
        for(auto& th:m_threads){
            if(th.joinable()){
                th.join();
            }
        }
        m_threads.clear();
    }
  public:
  WorkStealingPool(int qusize=100,const int numthreads=8):m_numthreads(numthreads),m_queues(numthreads,qusize),m_running(false){
    Start(m_numthreads);
}
    ~WorkStealingPool(){
        Stop();
    }
  
    void Stop(){
        std::call_once(m_flag,[this]()->void{StopThread();});
    }
    void addTask(const task& t){
        int index=threadnum();
        if(m_queues.Put(index,t)!=0){
            cout<<"task queue is full , run task in caller thread!"<<endl;
            t();
        }
    }
    void addTask(task&& t){
        int index=threadnum();
        if(m_queues.Put(index,std::forward<task>(t))!=0){
            cout<<"task queue is full , run task in caller thread!"<<endl;
            t();
        }
    }
    template<class F,class...Args>
    auto submit(F&& f,Args&&... args)->std::future<decltype(f(args...))>{
        using R=decltype(f(args...));
        auto task=std::make_shared<std::packaged_task<R()>>(std::bind(std::forward<F>(f),std::forward<Args>(args)...));
        std::future<R> fut=task->get_future();
        int index=threadnum();
        if(m_queues.Put(index,[task](){(*task)();})!=0){
            cout<<"task queue is full , run task in caller thread!"<<endl;
            (*task)();
        }
        return fut;
    }
};
#endif