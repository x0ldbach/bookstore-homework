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
    while(1){
        try{
            getline(std::cin,input);
            Command com;
            if(stk.size()!=0) com.user=stk.top();
            parser(input,com.token);
            std::vector<std::string> &token=com.token;
            if(token.size()==0) continue;
            if(input=="quit"||input=="exit") return 0;
            if(token[0]=="su") su(com);
            if(token[0]=="logout") logout(com);
            if(token[0]=="register") regis(com);
            if(token[0]=="passwd")  passwd(com);
            if(token[0]=="useradd") passwd(com);
            if(token[0]=="delete") del_user(com);
            if(token[0]=="show"){
                if(token.size()>=2&&token[1]=="finance"){
                    show_finance(com);
                    continue;
                }
                show_book(com);
            }
            if(token[0]=="buy") buy(com);
            if(token[0]=="select") select(com);
            if(token[0]=="modify") modify(com);
            if(token[0]=="import") import(com);
            throw Invalid();
        }catch(const Invalid &ec){
            std::cout<<ec.what();
        }
    }
}