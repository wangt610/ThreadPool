#ifndef ScHEDULEDTHREADPOOL_HPP
#define ScHEDULEDTHREADPOOL_HPP
#include"SyncQueue3.hpp"
#include<thread>
#include<vector>
#include<atomic>
#include<functional>
#include<list>
#include<future>
#include<chrono>
#include<memory>
class ScheduledThreadPool{
    private:
    SyncQueue3 taskqueue;
    std::list<std::shared_ptr<std::thread>> threadgroup;
    std::atomic_bool isrunning;
    std::once_flag flag;

    void Start(int threadNum){
        isrunning=true;
        for(int i=0;i<threadNum;++i){
            threadgroup.emplace_back(std::make_shared<std::thread>([this](){this->Run();}));
        }
    }
    void Run(){
        while(isrunning.load()){
            pairTask p;
            if(taskqueue.Take(p)==0){
                if(p.second){
                    p.second();
                }
            }
        }
    }
    void StopThreadGroup(){
        taskqueue.Stop();
        isrunning.store(false);
        for(auto& th:threadgroup){
            if(th->joinable()){
                th->join();
            }
        }
        threadgroup.clear();
    }
    public:
    ScheduledThreadPool(const int qusize=10,const int numthreads=8):taskqueue(qusize),isrunning(false){
        Start(numthreads);
    }
    ~ScheduledThreadPool(){
        Stop();
    }
    void Stop(){
        std::call_once(flag,[this]()->void{StopThreadGroup();});

    }
    template<class Func,typename... Args>
    void execute(int intetval,Func&& f,Args&&... args){
        auto task=std::make_shared<std::function<void(void)>>(std::bind(std::forward<Func>(f),std::forward<Args>(args)...));
        auto tk=pairTask(intetval,[task](){(*task)();});
        if(taskqueue.Put(tk)!=0){
            (*task)();
        }
    }
    template <class Func,typename... Args>
    auto submit(int interval,Func&& f,Args&&... args)->std::future<decltype(f(args...))>{
        using R=decltype(f(args...));
        auto task=std::make_shared<std::packaged_task<R()>>(std::bind(std::forward<Func>(f),std::forward<Args>(args)...));
        auto wrapperfunc=[task](){(*task)();};
        auto tk=pairTask(interval,wrapperfunc);
        if(taskqueue.Put(tk)!=0){
            (*task)();
        }
        return task->get_future();
    }
};
#endif