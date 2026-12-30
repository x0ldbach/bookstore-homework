#ifndef LOG_HPP
#define LOG_HPP
#include<fstream>
#include<sstream>
#include<iomanip>
#include<string>
#include "exception.hpp"
struct fin_del{
    double sumout=0,sumin=0;
    int cnt=0;
};
class log_finance{
private:
    std::fstream file;
    int SZ=sizeof(fin_del);
public:
    log_finance(){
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
        add.sumout+=input.sumout;
        file.write(reinterpret_cast<char*>(&add),SZ);
    }
    fin_del query(int num){
        file.seekg(-SZ,std::ios::end);
        fin_del now,pre;
        file.read(reinterpret_cast<char*>(&now),SZ);
        if(now.cnt<num) throw Invalid();
        file.seekg(-1ll*SZ*(num+1ll),std::ios::end);
        file.read(reinterpret_cast<char*>(&pre),SZ);
        now.sumin-=pre.sumin;
        now.sumout-=pre.sumout;
        now.cnt=num;
        return now;
    }
    fin_del query_all(){
        file.seekg(-SZ,std::ios::end);
        fin_del now;
        file.read(reinterpret_cast<char*>(&now),SZ);
        return now;
    }
    ~log_finance(){
        file.close();
    }
} finance;
struct command_log{
    User user=User();
    char ch[300]={};
    double sumin=0, sumout=0;
};
class log_system{
private:
    fstream file;
    const int SZ=sizeof(command_log);
public:
    log_system(){
        file.open("system.dat",std::ios::in|std::ios::out|std::ios::binary|std::ios::trunc);
    }
    ~log_system(){
        file.close();
    }
    void add(command_log comlog){
        file.clear();
        file.seekp(0,std::ios::end);
        file.write(reinterpret_cast<char*>(&comlog),SZ);
    }
    std::string get_str(double x){
        std::ostringstream out;
        out<<std::fixed<<std::setprecision(2)<<x;
        return out.str();
    }
    void print_sys_log(){
        file.clear();
        file.seekg(0,std::ios::beg);
        command_log tmp;
        string fin;
        std::cout<<"\n\n";
        std::cout<<"userid        |username      |finance       |operation\n";
        while(file.read(reinterpret_cast<char *>(&tmp),SZ)){
            fin="+"+get_str(tmp.sumin)+" -"+get_str(tmp.sumout);
            std::cout<<std::left<<
            std::setw(14)<<tmp.user.userid<<"|"<<
            std::setw(14)<<tmp.user.name<<"|"<<
            std::setw(14)<<fin<<"|"<<
            tmp.ch<<"\n";
        }
        std::cout<<"\n\n";
    }
    void print_employee_log(){
        file.clear();
        file.seekg(0,std::ios::beg);
        command_log tmp;
        std::cout<<"\n\n";
        std::cout<<"userid        |username      |operation\n";
        while(file.read(reinterpret_cast<char *>(&tmp),SZ)){
            if(tmp.user.pri!=3) continue;
            std::cout<<std::left<<
            std::setw(14)<<tmp.user.userid<<"|"<<
            std::setw(14)<<tmp.user.name<<"|"<<
            tmp.ch<<"\n";
        }
        std::cout<<"\n\n";
    }
    void print_finance_log(){
        file.clear();
        file.seekg(0,std::ios::beg);
        command_log tmp;
        string fin;
        std::cout<<"\n\n";
        std::cout<<"userid        |username      |finance       \n";
        while(file.read(reinterpret_cast<char *>(&tmp),SZ)){
            std::string cmd=tmp.ch;
            if((cmd.size()>4&&cmd.substr(0,4)=="buy ")||(cmd.size()>7&&cmd.substr(0,7)=="import ")){
                fin="+"+get_str(tmp.sumin)+" -"+get_str(tmp.sumout);
                std::cout<<std::left<<
                std::setw(14)<<tmp.user.userid<<"|"<<
                std::setw(14)<<tmp.user.name<<"|"<<
                std::setw(14)<<fin<<"\n";
            }
        }
        std::cout<<"\n\n";
    }
} sys_log;
#endif