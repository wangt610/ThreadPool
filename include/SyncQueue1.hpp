#ifndef SYNCQUEUE1_HPP
#define SYNCQUEUE1_HPP
#include<mutex>
#include<condition_variable>
#include<queue>
#include<atomic>
#include<functional>
#include<iostream>
#include<thread>
#include<list>
using namespace std;
template<typename T>
class SyncQueue1{
    public:
    using task=std::function<void()>;
    private:
    std::mutex mtx;
    std::condition_variable notEmpty;
    std::condition_variable notFull;
    std::list<T> queue;
    size_t maxsize;
    size_t m_waitTime;
    std::atomic_bool m_needStop;
    bool IsFull()const{
      bool full = queue.size()>=maxsize;
      if(full){
        cout<<"the queue is full , waiting for consuming..."<<endl;
      }
      return full;
    }
    bool IsEmpty()const{
      bool empty= queue.empty();
      if(empty){
        cout<<"the queue is empty , waiting for producing..."<<endl;
      } 
      return empty;
    }
    template<typename F>
    int add(F&& f){
        unique_lock<mutex> lock(mtx);
        if(!notFull.wait_for(lock,chrono::seconds(m_waitTime),[this](){return !IsFull() || m_needStop.load();})){
            return 1;
        }
        if(m_needStop.load()){
            cout<<"adding task is stopped!"<<endl;  
            return 2;
        }
        queue.push_front(std::forward<F>(f));
        notEmpty.notify_one();
        return 0;
    }
    public:
    SyncQueue1(int size=100 ,int timeout=1):maxsize(size),m_waitTime(timeout),m_needStop(false){}
    int Put(task&& t){
        return add(std::forward<task>(t));
    }
    int Put(const task& t){
        return add(t);
    }
    // void Take(list<T>& tasks){
    //     unique_lock<mutex> lock(mtx);
    //    while(!m_needStop.load()&&IsEmpty()){
    //        notEmpty.wait(lock);
    //    }
    //    if(m_needStop.load()){
    //        cout<<"taking task is stopped!"<<endl;  
    //        return;
    //    }
    //    list=std::move(queue);
    //      while(!queue.empty()){
    //          queue.pop();
    //      }
    //    notFull.notify_one();
    // }
    int Take(task& t){
        unique_lock<mutex> lock(mtx);
        if(!notEmpty.wait_for(lock,chrono::seconds(m_waitTime),[this](){return !IsEmpty() || m_needStop.load();})){
            return 1;
        }
        if(m_needStop.load()){
            cout<<"taking task is stopped!"<<endl;  
            return 2;
        }
        t=queue.front();
        queue.pop_front();
        notFull.notify_one();
        return 0;
    }
    void stop(){
        unique_lock<mutex> lock(mtx);
       while(!queue.empty()){
           notFull.wait(lock);
       }
         m_needStop.store(true);
         notEmpty.notify_all();
         notFull.notify_all();
    }
    bool Empty(){
        unique_lock<mutex> lock(mtx);
        return queue.empty();
    }
    bool Full(){
        unique_lock<mutex> lock(mtx);
        return queue.size()>=maxsize;
    }
    size_t Size(){
        unique_lock<mutex> lock(mtx);
        return queue.size();
    }
    
};  
#endif