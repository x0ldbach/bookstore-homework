#ifndef COMMAND_CHECK_HPP
#define COMMAND_CHECK_HPP
#include<string>
#include<stack>
#include<vector>
#include<set>
#include "data_base.hpp"
#include "user_data.hpp"
#include "book_data.hpp"
#include "exception.hpp"
#include "book.hpp"
#include "user.hpp"
struct Command{
    User user;
    std::vector<std::string> token;
};
void parser(std::string &str,std::vector<std::string> &command){
    str+=" ";
    command.clear();
    int pre=0;
    for(int i=0;i<str.size();i++){
        if(str[i]==' '){
            if(i>pre) command.push_back(str.substr(pre,i-pre));
            pre=i+1;
        }
    }
}
std::stack<User> stk;
std::multiset<int> online;
void initialize();
void su(Command &input){
    std::vector<std::string> &token=input.token;
    if(input.user.pri<0) throw Invalid();
    if(input.token.size()==3){
        User get_user=query_user(token[1]);
        if(strcmp(get_user.password,token[2].c_str())) throw Invalid();
        stk.push(get_user);
        online.insert(get_user.idx);
        return;
    }
    if(token.size()==2){
        User get_user=query_user(token[1]);
        if(get_user.pri>=input.user.pri) throw Invalid();
        stk.push(get_user);
        online.insert(get_user.idx);
        return;
    }
    throw Invalid();
}
void logout(Command &input){
    if(input.token.size()!=1||stk.empty()){
        throw Invalid();
    }
    if(input.user.pri<1){
        throw Invalid();
    }
    online.erase(online.find(stk.top().idx));
    stk.pop();
}
void regis(Command &input){
    if(input.user.pri<0) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(input.token.size()!=4) throw Invalid();
    User new_user;
    new_user.pri=1;
    strcpy(new_user.userid,token[1].c_str());
    strcpy(new_user.password,token[2].c_str());
    strcpy(new_user.name,token[3].c_str());
    add_user(new_user);
}
void passwd(Command &input){
    std::vector<std::string> &token=input.token;
    if(input.user.pri<1) throw Invalid();
    if(input.user.pri==7){
        if(token.size()==3){
            User get_user=query_user(token[1]);
            strcpy(get_user.password,token[2].c_str());
            update_user(get_user);
            return;
        }
    }
    if(token.size()!=4) throw Invalid();
    User get_user=query_user(token[1]);
    if(strcmp(token[2].c_str(),get_user.password)) throw Invalid();
    strcpy(get_user.password,token[3].c_str());
    update_user(get_user);
}
void useradd(Command &input){
    if(input.user.pri<3) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=5) throw Invalid();
    User new_user;
    strcpy(new_user.userid,token[1].c_str());
    strcpy(new_user.password,token[2].c_str());
    if(token[3].size()!=1) throw Invalid();
    int pri=token[3][0]-'0';
    if(pri!=1&&pri!=3&&pri!=7) throw Invalid();
    if(pri>=input.user.pri) throw Invalid();
    new_user.pri=pri;
    strcpy(new_user.name,token[4].c_str());
    add_user(new_user);
}
void del_user(Command &input){
    if(input.user.pri<7) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=2) throw Invalid(); 
    User get_user=query_user(token[1]);
    if(online.find(get_user.idx)!=online.end()) throw Invalid();
    delete_user(token[1]);
}
#endif