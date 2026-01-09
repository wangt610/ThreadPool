// #include"WorkStealingPool.hpp"
// #include<iostream>
// using namespace std;








#if 0
// #include"SyncQueue.hpp"
// #include"CacheThreadPool.hpp"
// #include<iostream>

// using namespace std;
// // void func(int index){
//     static int num=0;
//    cout<<"func "<<index<<" is running in thread "<<this_thread::get_id()<<" num: "<<++num<<endl;
// }  
// int add(int a,int b){
//     return a+b;
// }   
// int main(){
//     CachedThreadPool mypool(2);
//     for(int i=0;i<1000;++i){
//        if(i%2==0){
//         mypool.submit(add,i,i+1);
//        }else{
//         mypool.execute(func,i);
//        }
//     }
// }


// FixedThreadPool mypool;
// const int n = 10000;
// const int m = 10000;
// std::vector<std::vector<int>> ivec1, ivec2;
// std::latch myrand(n), mysort(n);
// void RandVec1(std::vector<int> *pvec)
// {
//     assert(pvec != nullptr);
//     for (int i = 0; i < m; ++i)
//     {
//         pvec->push_back(rand() % 10000);
//     }
// }
// void SortVec1(std::vector<int> *pvec)
// {
//     assert(pvec != nullptr);
//     std::sort(pvec->begin(), pvec->end());
// }
// void test1()
// {
//     cout << "单线程" << endl;
//     ivec1.resize(n);
//     tulun::Timestamp begin, end;
//     begin.now();
//     for (int i = 0; i < n; ++i)
//     {
//         ivec1[i].reserve(m);
//         RandVec1(&ivec1[i]);
//     }
//     end.now();
//     cout << "RandInit: " << tulun::diffMicro(end, begin) << endl;
//     begin.now();
//     for (int i = 0; i < n; ++i)
//     {
//         SortVec1(&ivec1[i]);
//     }
//     end.now();
//     cout << "Sort : " << tulun::diffMicro(end, begin) << endl;
//     cout << "\n==========================\n";
// }

// void RandVec2(std::vector<int> *pvec)
// {
//     assert(pvec != nullptr);
//     for (int i = 0; i < m; ++i)
//     {
//         pvec->push_back(i);
//     }
//     myrand.count_down();
// }
// void SortVec2(std::vector<int> *pvec)
// {
//     assert(pvec != nullptr);
//     std::sort(pvec->begin(), pvec->end());
//     mysort.count_down();
// }
// void test2()
// {
//     cout << "多线程" << endl;
//     ivec2.resize(n);
//     tulun::Timestamp begin, end;
//     begin.now();
//     for (int i = 0; i < n; ++i)
//     {
//         ivec2[i].reserve(m);
//         mypool.AddTask(std::bind(RandVec2, &ivec2[i]));
//     }
//     myrand.wait();
//     end.now();
//     cout << "RandInit: " << tulun::diffMicro(end, begin) << endl;
//     begin.now();
//     for (int i = 0; i < n; ++i)
//     {
//         mypool.AddTask(std::bind(SortVec2, &ivec2[i]));
//     }
//     mysort.wait();
//     end.now();
//     cout << "Sort : " << tulun::diffMicro(end, begin) << endl;
//     cout << "\n==========================\n";
// }
// int main()
// {
//     test1();
//     test2();
//     return 0;
// }

int Add(int a, int b)
{
    return a + b;
}
void func(int a, int b)
{
    cout << "a + b" << a + b << endl;
}
int main()
{
    mypool.AddTask(std::bind(func, 1, 2));
    mypool.AddTask(func, 3, 4);
    auto x = mypool.submit(Add, 2, 4);
    cout << x.get() << endl;
}

int main()
{
    for (int i = 0; i < 100; ++i)
    {
        auto x = mypool.submit(Add, i, i);
        cout << x.get() << endl;
    }
    return 0;
}

#include "Timestamp.hpp"
#include "FiexdThreadPool.hpp"
tulun::FiexdThreadPool mypool(5000);
std::atomic_int num(0);

void func(int ch)
{
    cout << "func ch: " << ch << endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(rand() % 100));
    ++num;
}
int main()
{
    for (int i = 0; i < 10000; ++i)
    {
        mypool.AddTask(std::bind(func, i));
    }
    // std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    std::this_thread::yield();
    cout << "num: " << num << endl;
    return 0;
}

const int n = 10000;
const int m = 10000;
tulun::FiexdThreadPool thapool(5000, 16 * 4 + 4);
std::latch myrand(n);
std::latch mysort(n);
void RandVec(vector<int> *pvec)
{
    assert(pvec != nullptr);
    for (int i = 0; i < m; ++i)
    {
        pvec->push_back(rand() % 1000);
    }
    myrand.count_down();
}

void SortVec(vector<int> *pvec)
{
    assert(pvec != nullptr);
    std::sort(pvec->begin(), pvec->end());
    mysort.count_down();
}
int main()
{
    std::vector<std::vector<int>> ivec;
    ivec.resize(n);
    tulun::Timestamp begin, end;
    begin.now();
    for (int i = 0; i < n; ++i)
    {
        ivec[i].reserve(m);
        // RandVec(&ivec[i]);
        thapool.AddTask(std::bind(RandVec, &ivec[i]));
    }
    myrand.wait();
    end.now();
    cout << tulun::diffMicro(end, begin) << endl;
    printf("\n ========================= \n");
    begin.now();
    for (int i = 0; i < n; ++i)
    {
        thapool.AddTask(std::bind(SortVec, &ivec[i]));
    }
    mysort.wait();
    end.now();
    cout << tulun::diffMicro(end, begin) << endl;
    return 0;
}

#include <assert.h>

#include <iostream>
#include <vector>
#include <latch>
#include <algorithm>
using namespace std;

#include "Timestamp.hpp"
#include "FiexdThreadPool.hpp"

const int n = 10000;
const int m = 10000;
// tulun::FiexdThreadPool thapool(5000);
// std::latch myrand(n);
// std::latch mysort(n);
void RandVec(vector<int> *pvec)
{
    assert(pvec != nullptr);
    for (int i = 0; i < m; ++i)
    {
        pvec->push_back(rand() % 1000);
    }
    // myrand.count_down();
}

void SortVec(vector<int> *pvec)
{
    assert(pvec != nullptr);
    std::sort(pvec->begin(), pvec->end());
    // mysort.count_down();
}
int main()
{
    std::vector<std::vector<int>> ivec;
    ivec.resize(n);
    tulun::Timestamp begin, end;
    begin.now();
    for (int i = 0; i < n; ++i)
    {
        ivec[i].reserve(m);
        RandVec(&ivec[i]);
        // thapool.AddTask(std::bind(RandVec, &ivec[i]));
    }
    // myrand.wait();
    end.now();
    cout << tulun::diffMicro(end, begin) << endl;
    printf("\n ========================= \n");
    begin.now();
    for (int i = 0; i < n; ++i)
    {
        // thapool.AddTask(std::bind(SortVec, &ivec[i]));
        SortVec(&ivec[i]);
    }
    // mysort.wait();
    end.now();
    cout << tulun::diffMicro(end, begin) << endl;
    return 0;
}
#endif
// #include "FiexdThreadPool.hpp"
// #include "Timestamp.hpp"

// const int n = 10000;
// const int m = 10000;
// FixedThreadPool thapool(5000);
// std::latch mylat(n);

// void RandVec(vector<int> *pvec)
// {
//     assert(pvec != nullptr);
//     for (int i = 0; i < m; ++i)
//     {
//         pvec->push_back(rand() % 1000);
//     }
//     mylat.count_down();
// }

// int main()
// {
//     std::vector<std::vector<int>> ivec;
//     ivec.resize(n);
//     tulun::Timestamp begin, end;
//     begin.now();
//     for (int i = 0; i < n; ++i)
//     {
//         thapool.AddTask(std::bind(RandVec, &ivec[i]));
//     }

//     mylat.wait();
//     end.now();

//     cout << tulun::diffMicro(end, begin) << endl;
//     return 0;
// }

// const int n = 10000;
// const int m = 10000;
// int main()
// {
//     std::vector<std::vector<int>> ivec;
//     ivec.resize(n);
//     tulun::Timestamp begin, end;
//     begin.now();
//     for (int i = 0; i < n; ++i)
//     {
//         for (int j = 0; j < m; ++j)
//         {
//             ivec[i].push_back(rand() % 1000);
//         }
//     }
//     end.now();

//     cout << tulun::diffMicro(end, begin) << endl;
//     return 0;
// }

// FixedThreadPool thpool(4, 10);
// void func()
// {
//     cout << "func: " << endl;
// }
// int main()
// {
//     thpool.AddTask(func);
//     ///std::this_thread::sleep_for(std::chrono::milliseconds(1000));

//     return 0;
// }


// int main(){
//     FixedThreadPool pool(4,10);
//     for(int i=0;i<20;++i){
//         pool.AddTask([i](){
//             std::cout<<"Task "<<i<<" is running in thread "<<std::this_thread::get_id()<<std::endl;
//             std::this_thread::sleep_for(std::chrono::milliseconds(100));
//         });
//     }
//     while(1);
//     std::this_thread::sleep_for(std::chrono::seconds(3));
//     pool.Stop();
//     return 0;
// }
