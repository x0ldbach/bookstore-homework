#ifndef COMMAND_CHECK_HPP
#define COMMAND_CHECK_HPP
#include<string>
#include<stack>
#include<vector>
#include<set>
#include<regex>
#include<algorithm>
#include<cmath>
#include<iostream>
#include "data_base.hpp"
#include "user_data.hpp"
#include "book_data.hpp"
#include "exception.hpp"
#include "book.hpp"
#include "user.hpp"
#include "log.hpp"
struct Command{
    User user=User();
    std::vector<std::string> token;
};
const std::regex userid_rule("[a-zA-Z0-9_]{1,30}");
const std::regex password_rule("[a-zA-Z0-9_]{1,30}");
const std::regex username_rule("[!-~]{1,30}");
const std::regex raw_ISBN_rule("[!-~]{1,20}");
bool check_userid(std::string str){
    return std::regex_match(str,userid_rule);
}
bool check_password(std::string str){
    return std::regex_match(str,password_rule);
}
bool check_username(std::string str){
    return std::regex_match(str,username_rule);
}
bool check_ISBN(std::string str){
    return std::regex_match(str,raw_ISBN_rule);
}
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
int transform_to_int(std::string str){
    if(str.empty()||str.size()>10) throw Invalid();
    long long rt=0;
    for(auto ch:str){
        if(ch<'0'||ch>'9') throw Invalid();
        rt=rt*10+ch-'0';
        if(rt>2147483647) throw Invalid();
    }
    return rt;
}
double transform_to_double(std::string str){
    if(str.empty()||str=="."||str.size()>13) throw Invalid();
    double rt=0;int cnt=0,vst=0;
    for(auto ch:str){
        if((ch<'0'||ch>'9')&&ch!='.') throw Invalid();
        if(ch=='.'){
            if(vst) throw Invalid();
            vst=1;
            continue;
        }
        rt=rt*10+double(ch-'0');
        if(vst) cnt++;
    }
    if(vst&&cnt==0) throw Invalid();
    return rt/pow(10.0,cnt);
}
struct stk_node{
    User user;
    int idx;
};
std::stack<stk_node> stk;
std::multiset<int> online;
Book present_book;
Book get_now_book(stk_node &node){
    if(node.idx==0) return Book();
    std::vector<int> ask;
    ask.push_back(node.idx);
    std::vector<Book> ans;
    book_data.query(ask,ans);
    return ans[0];
}
void su(Command &input){
    std::vector<std::string> &token=input.token;
    if(input.user.pri<0) throw Invalid();
    if(token.size()<2) throw Invalid();
    if(check_userid(token[1])==0) throw Invalid();
    if(input.token.size()==3){
        User get_user=query_user(token[1]);
        if(check_password(token[2])==0) throw Invalid();
        if(strcmp(get_user.password,token[2].c_str())) throw Invalid();
        stk.push((stk_node){get_user,0});
        online.insert(get_user.idx);
        return;
    }
    if(token.size()==2){
        User get_user=query_user(token[1]);
        if(get_user.pri>=input.user.pri) throw Invalid();
        stk.push((stk_node){get_user,0});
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
    online.erase(online.find(stk.top().user.idx));
    stk.pop();
}
void regis(Command &input){
    if(input.user.pri<0) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(input.token.size()!=4) throw Invalid();
    User new_user;
    new_user.pri=1;
    if(!check_userid(token[1])) throw Invalid();
    if(!check_password(token[2])) throw Invalid();
    if(!check_username(token[3])) throw Invalid();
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
            if(!check_userid(token[1])) throw Invalid();
            User get_user=query_user(token[1]);
            if(!check_password(token[2])) throw Invalid();
            strcpy(get_user.password,token[2].c_str());
            update_user(get_user);
            return;
        }
    }
    if(token.size()!=4) throw Invalid();
    User get_user=query_user(token[1]);
    if(!check_password(token[2])) throw Invalid();
    if(strcmp(token[2].c_str(),get_user.password)) throw Invalid();
    if(!check_password(token[3])) throw Invalid();
    strcpy(get_user.password,token[3].c_str());
    update_user(get_user);
}
void useradd(Command &input){
    if(input.user.pri<3) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=5) throw Invalid();
    User new_user;
    if(!check_userid(token[1])) throw Invalid();
    strcpy(new_user.userid,token[1].c_str());
    if(!check_password(token[2])) throw Invalid();
    strcpy(new_user.password,token[2].c_str());
    if(token[3].size()!=1) throw Invalid();
    int pri=token[3][0]-'0';
    if(pri!=1&&pri!=3&&pri!=7) throw Invalid();
    if(pri>=input.user.pri) throw Invalid();
    new_user.pri=pri;
    if(!check_username(token[4])) throw Invalid();
    strcpy(new_user.name,token[4].c_str());
    add_user(new_user);
}
void del_user(Command &input){
    if(input.user.pri<7) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=2) throw Invalid(); 
    if(!check_userid(token[1])) throw Invalid();
    User get_user=query_user(token[1]);
    if(online.find(get_user.idx)!=online.end()) throw Invalid();
    delete_user(token[1]);
}
const std::regex ISBN_rule(
    "-ISBN=([!-~]{1,20})"
);
const std::regex name_rule(
    R"rmk(-name="([!#-~]{1,60})")rmk"
);
const std::regex author_rule(
    R"rmk(-author="([!#-~]{1,60})")rmk"
);
const std::regex keyword_rule(
    R"rmk(-keyword="([!#-~]{1,60})")rmk"
);
const std::regex price_rule(
    R"rmk(-price=([0-9.]{1,13}))rmk"
);
void show_book(Command &input){
    if(input.user.pri<1) throw Invalid();
    std::vector<std::string> &token=input.token;
    std::vector<Book> ans;
    std::vector<int> get_id;
    auto print_ans=[&](){
        if(ans.empty()){
            std::cout<<"\n";
            return;
        }
        std::sort(ans.begin(),ans.end(),
        [](const Book &a,const Book &b){
            return std::strcmp(a.ISBN,b.ISBN)<0;
        });
        
        for(auto &b:ans){
            std::cout<<b.ISBN<<"\t"<<b.bookname<<"\t"<<b.author<<"\t"
            <<b.keyword<<"\t"<<b.price<<"\t"<<b.quantity<<"\n";
        }
    };
    if(token.size()==1){
        ISBNfind.Query_All(get_id);
        book_data.query(get_id,ans);
        print_ans();
        return;
    }
    if(token.size()!=2) throw Invalid();
    std::string &ask=input.token[1];
    std::smatch result;
    if(std::regex_match(ask,result,ISBN_rule)){
        std::string ISBN=result[1].str();
        query_book_ISBN(ISBN,ans);
        print_ans();
        return;
    }
    if(std::regex_match(ask,result,name_rule)){
        std::string name=result[1].str();
        query_book_name(name,ans);
        print_ans();
        return;
    }
    if(std::regex_match(ask,result,author_rule)){
        std::string author=result[1].str();
        query_book_author(author,ans);
        print_ans();
        return;
    }
    if(std::regex_match(ask,result,keyword_rule)){
        std::string keyword=result[1].str();
        if(keyword.find('|')!=std::string::npos) throw Invalid();
        query_book_keyword(keyword,ans);
        print_ans();
        return;
    }
    throw Invalid();
}
void buy(Command &input,double &sumin,double &sumout){
    if(input.user.pri<1) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=3) throw Invalid();
    std::string ISBN=token[1];
    if(!check_ISBN(ISBN)) throw Invalid();
    std::vector<Book> ans;
    query_book_ISBN(ISBN,ans);
    if(ans.size()!=1) throw Invalid();
    int buy_number=transform_to_int(token[2]);
    if(ans[0].quantity<buy_number||buy_number==0) throw Invalid();
    ans[0].quantity-=transform_to_int(token[2]);
    update_book_quantity(ans[0]);
    if(ans[0].idx==present_book.idx) present_book=ans[0];
    fin_del add;
    add.sumin=double(ans[0].price*buy_number);
    finance.add(add);
    sumin+=ans[0].price*buy_number;
    std::cout<<ans[0].price*buy_number<<"\n";
}
void select(Command &input){
    if(input.user.pri<3) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=2) throw Invalid();
    if(!check_ISBN(token[1])) throw Invalid();
    present_book=select(token[1]);
    stk.top().idx=present_book.idx;
}
void import(Command &input,double &sumin,double &sumout){
    if(input.user.pri<3) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()!=3) throw Invalid();
    int quantity=transform_to_int(token[1]);
    if(quantity<=0) throw Invalid();
    double totalcost=transform_to_double(token[2]);
    if(totalcost<=0) throw Invalid();
    if(present_book.idx==0) throw Invalid();
    present_book.quantity+=quantity;
    update_book_quantity(present_book);
    fin_del add;
    sumout+=totalcost;
    finance.add(add);
    add.sumout=totalcost;
}
void modify(Command &input){
    if(input.user.pri<3) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(present_book.idx==0) throw Invalid();
    if(token.size()<=1||token.size()>6) throw Invalid();
    bool change_name=0,change_ISBN=0,change_author=0,change_keyword=0,change_price=0;
    int isone=1;
    std::string new_name,new_ISBN,new_author,new_keyword,new_price;
    for(auto now:token){
        if(isone){
            isone=0;
            continue;
        }
        std::smatch result;
        if(std::regex_match(now,result,ISBN_rule)){
            if(change_ISBN) throw Invalid();
            change_ISBN=1;
            new_ISBN=result[1].str();
            continue;
        }
        if(std::regex_match(now,result,name_rule)){
            if(change_name) throw Invalid();
            change_name=1;
            new_name=result[1].str();
            continue;
        }
        if(std::regex_match(now,result,author_rule)){
            if(change_author) throw Invalid();
            change_author=1;
            new_author=result[1].str();
            continue;
        }
        if(std::regex_match(now,result,keyword_rule)){
            if(change_keyword) throw Invalid();
            change_keyword=1;
            new_keyword=result[1].str();
            continue;
        }
        if(std::regex_match(now,result,price_rule)){
            if(change_price) throw Invalid();
            change_price=1;
            new_price=result[1].str();
            continue;
        }
        throw Invalid();
    }
    double final_price;
    Book tmp_book=present_book,pre_book=present_book;
    if(change_price){
        final_price=transform_to_double(new_price);
    }
    if(change_ISBN){
        strcpy(tmp_book.ISBN,new_ISBN.c_str());
        check_update_ISBN(pre_book,tmp_book);
    }
    if(change_keyword){
        strcpy(tmp_book.keyword,new_keyword.c_str());
        update_book_keyword(present_book,tmp_book);
    }
    if(change_ISBN){
        update_book_ISBN(present_book,tmp_book);
    }
    if(change_author){
        strcpy(tmp_book.author,new_author.c_str());
        update_book_author(present_book,tmp_book);
    }
    if(change_name){
        strcpy(tmp_book.bookname,new_name.c_str());
        update_book_name(present_book,tmp_book);
    }
    if(change_price){
        tmp_book.price=final_price;
    }
    book_data.update(tmp_book);
    present_book=tmp_book;
}
void show_finance(Command &input){
    if(input.user.pri<7) throw Invalid();
    std::vector<std::string> &token=input.token;
    if(token.size()<0) throw Invalid();
    if(token[0]!="show"||token[1]!="finance") throw Invalid();
    if(token.size()==2){
        fin_del ans=finance.query_all();
        if(ans.cnt==0){
            std::cout<<"+ 0.00 - 0.00\n";
            return;
        }
        std::cout<<"+ "<<ans.sumin<<" - "<<ans.sumout<<"\n";
        return;
    }
    if(token.size()==3){
        int num=transform_to_int(token[2]);
        if(num==0){
            std::cout<<"\n";
            return;
        }
        fin_del ans=finance.query(num);
        std::cout<<"+ "<<ans.sumin<<" - "<<ans.sumout<<"\n";
        return;
    }
    throw Invalid();
}
void report_log(Command &input){
    if(input.user.pri<7) throw Invalid();
    if(input.token.size()!=1) throw Invalid();
    sys_log.print_sys_log();
}
void report_finance(Command &input){
    if(input.user.pri<7) throw Invalid();
    if(input.token.size()!=2) throw Invalid();
    sys_log.print_finance_log();
}
void report_employee(Command &input){
    if(input.user.pri<7) throw Invalid();
    if(input.token.size()!=2) throw Invalid();
    sys_log.print_employee_log();
}
#endif