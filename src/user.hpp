#ifndef USER_HPP
#define USER_HPP
#include<string>
#include<vector>
#include<user_data.hpp>
#include<data_base.hpp>
#include "exception.hpp"
User query_user(std::string str){
    std::vector<int> userid;
    userfind.Query(str,userid);
    if(userid.size()!=1) throw Invalid();
    std::vector<User> user;
    user_data.query(userid,user);
    return user[0];
}
void add_user(User &user){
    std::vector<int> userid;
    userfind.Query(user.userid,userid);
    if(userid.size()!=0) throw Invalid();
    user_data.add(user);
    Index tmp;
    strcpy(tmp.ch,user.userid);
    tmp.idx=user.idx;
    userfind.Add(tmp);
}
void delete_user(std::string &str){
    User now;
    now=query_user(str);
    Index tmp;
    strcpy(tmp.ch,now.userid);
    tmp.idx=now.idx;
    userfind.Delete(tmp);
}
void update_user(User &user){
    user_data.update(user);
}
#endif