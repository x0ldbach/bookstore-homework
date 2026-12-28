#ifndef LOG_HPP
#define LOG_HPP
#include<fstream>
#include "exception.hpp"
struct fin_del{
    double sumout,sumin;
    int cnt;
};
class log_finance{
private:
    std::fstream file;
    int SZ=sizeof(fin_del);
public:
    void init(){
        file.open("finance.dat",std::ios::in|std::ios::out|std::ios::binary);
        if(!file.is_open()){
            file.open("finance.dat",std::ios::in|std::ios::out|std::ios::binary|std::ios::trunc);
            fin_del add={};
            file.seekp(0,std::ios::end);
            file.write(reinterpret_cast<char*>(&add),SZ);
        }
    } 
    void add(fin_del &input){
        file.seekp(0,std::ios::end);
        file.seekg(-SZ,std::ios::end);
        fin_del add;
        file.read(reinterpret_cast<char*>(&add),SZ);
        add.cnt++;
        add.sumin+=input.sumin;
        add.sumout-=input.sumout;
    }
    fin_del query(int num){
        file.seekg(-SZ,std::ios::end);
        fin_del now,pre;
        file.read(reinterpret_cast<char*>(&now),SZ);
        if(now.cnt<num) throw Invalid();
        file.seekg(-SZ*num,std::ios::cur);
        file.read(reinterpret_cast<char*>(&pre),SZ);
        now.sumin-=pre.sumin;
        now.sumout-=pre.sumout;
        return now;
    }
    fin_del query_all(int num){
        file.seekg(-SZ,std::ios::end);
        fin_del now;
        file.read(reinterpret_cast<char*>(&now),SZ);
        return now;
    }
    ~log_finance(){
        file.close();
    }
};
class log_user{

};
class log_system{

};
#endif