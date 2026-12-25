#ifndef COMMAND_CHECK_HPP
#define COMMAND_CHECK_HPP
#include<string>
#include<stack>
#include<vector>
#include "data_base.hpp"
#include "user_data.hpp"
#include "book_data.hpp"
#include "exception.hpp"
struct Command{
    User user;
    std::vector<std::string> str;
};
std::stack<User> stk;
class Vistor{
public:
    void initialize();
    void su(Command &input){
    }
    void logout(Command &input){
        if(input.str.size()!=1){
            throw Invalid();
        }
        if(input.user.pri<1){
            throw Invalid();
        }
        stk.pop();
    }
    void regis(Command &input){
        if(input.str.size()!=4) throw Invalid();
        
    }
};
#endif