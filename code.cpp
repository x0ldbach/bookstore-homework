#include<iostream>
#include<string>
#include "exception.hpp"
#include "book_data.hpp"
#include "user_data.hpp"
#include "data_base.hpp"
#include "command.hpp"
void initialize(){
    std::ios::sync_with_stdio(0);
    std::cin.tie(0);
    std::cout.tie(0);
    std::cout<<std::fixed<<std::setprecision(2);
    if(user_data.size()==0){
        User root{};
        strcpy(root.userid,"root");
        strcpy(root.password,"sjtu");
        strcpy(root.name,"root");
        root.pri=7;
        add_user(root);
    }
};
int main(){
    initialize();
    std::string input;
    while(getline(std::cin,input)){
        if(!stk.empty())present_book=get_now_book(stk.top());
        else present_book=Book();
        try{
            Command com;
            if(stk.size()!=0) com.user=stk.top().user;
            parser(input,com.token);
            std::vector<std::string> &token=com.token;
            command_log add;
            std::string tmp;
            for(auto t:token) tmp+=t+" ";
            if(tmp.size()>=sizeof(add.ch)) throw Invalid();
            strcpy(add.ch,tmp.c_str());
            add.user=com.user;
            if(add.user.pri==0){
                strcpy(add.user.userid,"Guest");
                strcpy(add.user.name,"Guest");
            }
            if(token.size()==0) continue;
            if(token.size()==1&&token[0]=="log"){report_log(com);sys_log.add(add);continue;};
            if(token.size()==2&&token[0]=="report"&&token[1]=="finance"){report_finance(com);sys_log.add(add);continue;};
            if(token.size()==2&&token[0]=="report"&&token[1]=="employee"){report_employee(com);sys_log.add(add);continue;};
            if(token.size()==1&&(token[0]=="quit"||token[0]=="exit")) return 0;
            if(token[0]=="su") {su(com);sys_log.add(add);continue;}
            if(token[0]=="logout") {logout(com);sys_log.add(add);continue;}
            if(token[0]=="register") {regis(com);sys_log.add(add);continue;}
            if(token[0]=="passwd")  {passwd(com);sys_log.add(add);continue;}
            if(token[0]=="useradd") {useradd(com);sys_log.add(add);continue;}
            if(token[0]=="delete") {del_user(com);sys_log.add(add);continue;}
            if(token[0]=="show"){
                if(token.size()>=2&&token[1]=="finance"){
                    show_finance(com);
                    sys_log.add(add);
                    continue;
                }
                show_book(com);
                sys_log.add(add);
                continue;
            }
            if(token[0]=="buy") {buy(com,add.sumin,add.sumout);sys_log.add(add);continue;}//
            if(token[0]=="select") {select(com);sys_log.add(add);continue;}
            if(token[0]=="modify") {modify(com);sys_log.add(add);continue;}//
            if(token[0]=="import") {import(com,add.sumin,add.sumout);sys_log.add(add);continue;}//
            throw Invalid();
        }catch(const Invalid &ec){
            std::cout<<ec.what();
        }
    }
}