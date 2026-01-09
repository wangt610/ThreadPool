#ifndef SYNCQUEUE3_HPP
#define SYNCQUEUE3_HPP
#include<iostream>
#include<mutex>
#include<condition_variable>
#include<queue>
#include<atomic>
#include<functional>
#include<thread>
#include<list>
using task=std::function<void()>;

struct pairTask{
    size_t first;
    task second;
    public:
    pairTask() :first(0),second(nullptr){}
    pairTask(size_t f,task s):first(f),second(s){}
    operator size_t() const{
        return first;
    }
    ~pairTask(){}
};
class SyncQueue3{
    private:
    std::priority_queue<pairTask,std::vector<pairTask>,std::greater<pairTask>> m_queue;
    size_t m_maxsize;
    mutable std::mutex m_mutex;
    std::condition_variable m_notempty;
    std::condition_variable m_notfull;
    std::condition_variable m_condition;
    size_t m_Waittime;
    std::atomic_bool m_needstop;
    bool IsFull() const{
       bool full=m_queue.size()>=m_maxsize;
       if(full){
           std:: cout<<"queue is full,producer need wait"<<std::endl;
       }
       return full;
    }
    bool IsEmpty() const{
        bool empty=m_queue.empty();
        if(empty){
            std::cout<<"queue is empty,consumer need wait"<<std::endl;
        }
        return empty;
    }
    int AddTask(const pairTask& p){
        std::unique_lock<std::mutex>locker(m_mutex);
       bool waitret=m_notfull.wait_for(locker,std::chrono::seconds(m_Waittime),[=](){return !IsFull()||m_needstop.load();});
       if(!waitret){
           return 1;
       }
       if(m_needstop.load()){
           return 2;
       }
       m_queue.push(p);
       m_notempty.notify_all();
       return 0;
    }
    public:
    SyncQueue3(int bucketsize,size_t maxsize=200,size_t waittime=1)
        :m_maxsize(maxsize),m_Waittime(waittime),m_needstop(false){}
        bool Empty()const{
            std::lock_guard<std::mutex>locker(m_mutex);
            return m_queue.empty();
        }
        bool Full()const{
            std::lock_guard<std::mutex>locker(m_mutex);
            return m_queue.size()>=m_maxsize;
        }
        size_t Size()const{
            std::lock_guard<std::mutex>locker(m_mutex);
            return m_queue.size();
        }
        size_t Count()const{
            return m_queue.size();
        }
        void Stop(){
            std::unique_lock<std::mutex>locker(m_mutex);
            while(!m_needstop.load()&&!IsEmpty()){
                m_notfull.wait(locker);
            }
            m_needstop.store(true);
            m_notempty.notify_all();
            m_notfull.notify_all();
        }
        int Take(pairTask& p){
            std::unique_lock<std::mutex>locker(m_mutex);
            while(!m_needstop.load()&&IsEmpty()){
                m_notempty.wait(locker);
            }
            if(m_needstop.load()){
                return 2;
            }
            // if(p.first!=m_queue.top().first){
            //     return -1;
            // }
            p=m_queue.top();
            m_queue.pop();
            while(std::cv_status::timeout!=m_notempty.wait_for(locker,std::chrono::seconds(p.first)));
            m_notfull.notify_all();
            return 0;
        }
        int Put(const pairTask& p){
            return AddTask(p);
        }

};
#endif