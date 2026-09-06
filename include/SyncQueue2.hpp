#ifndef SYNCQUEUE2_HPP
#define SYNCQUEUE2_HPP
#include<mutex>
#include<condition_variable>
#include<queue>
#include<atomic>
#include<vector>
#include<functional>
#include<iostream>
#include<list>
using namespace std;
template<class T>
class SyncQueue2{
    private:
    std::vector<std::list<T>> queues;
    size_t m_bucketCount;
    size_t maxsize;
    mutable std::mutex mtx;
    std::condition_variable notEmpty;
    std::condition_variable notFull;
    std::atomic_bool m_needStop;
    size_t m_waitTime;
    bool IsFull(int index)const{
        bool full = queues[index].size()>=maxsize;
        if(full){
            std::cout<<"the bucket "<<index<<" is full , waiting for consuming..."<<std::endl;
        }
        return full;
    }
    bool IsEmpty(int index)const{
        bool empty= queues[index].empty();
        if(empty){
            std::cout<<"the bucket "<<index<<" is empty , waiting for producing..."<<std::endl;
        }
        return empty;
    }
    public:
    SyncQueue2(int bucketCount,int size=100 ,int timeout=1):m_bucketCount(bucketCount),maxsize(size),m_waitTime(timeout),m_needStop(false){
        queues.resize(bucketCount);
    }
    ~SyncQueue2(){
        Stop();
    }
    int Put(int index,T&& t){
       std::unique_lock<std::mutex> lock(mtx);
       notFull.wait(lock,[this,index](){return !IsFull(index) || m_needStop.load();});
       if(m_needStop.load()) return 1;
       queues[index].emplace_back(std::move(t));
       notEmpty.notify_all();
       return 0;
    }
    int Put(int index,const T& t){
       std::unique_lock<std::mutex> lock(mtx);
       notFull.wait(lock,[this,index](){return !IsFull(index) || m_needStop.load();});
       if(m_needStop.load()) return 1;
       queues[index].push_back(t);
       notEmpty.notify_all();
       return 0;
    }
    int Take(int index,T& t){
        unique_lock<mutex> lock(mtx);
        if(!notEmpty.wait_for(lock,chrono::seconds(m_waitTime),[this,index](){return !IsEmpty(index) || m_needStop.load();})){
            return 1;
        }
        if(m_needStop.load()){
            std::cout<<"taking task is stopped!"<<std::endl;
            return 2;
        }
        t=std::move(queues[index].front());
        queues[index].pop_front();
        notFull.notify_all();
        return 0;
    }
    int Take(int index,std::list<T>& outList){
        unique_lock<mutex> lock(mtx);
        if(!notEmpty.wait_for(lock,chrono::seconds(m_waitTime),[this,index](){return !IsEmpty(index) || m_needStop.load();})){
            return 1;
        }
        if(m_needStop.load()){
            std::cout<<"taking task is stopped!"<<std::endl;
            return 2;
        }
        outList.splice(outList.end(),queues[index]);
        notFull.notify_all();
        return 0;
    }
    void Stop(){
        std::unique_lock<std::mutex> lock(mtx);
        size_t sum=0;
        for(size_t i=0;i<m_bucketCount;++i){
            sum+=queues[i].size();
        }
        m_needStop.store(true);
        notEmpty.notify_all();
        notFull.notify_all();
    }
    size_t Size(){
        std::unique_lock<std::mutex> lock(mtx);
        size_t total=0;
       for(auto& q:queues){
           total+=q.size();
       }
       return total;
    }
};
#endif
