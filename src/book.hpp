#ifndef BOOK_HPP
#define BOOK_HPP
#include<string>
#include<vector>
#include<set>
#include<book_data.hpp>
#include<data_base.hpp>
#include "exception.hpp"
void get_keyword(const std::string &str,std::vector<std::string> &keyword){
    keyword.clear();
    if(str.empty()) throw Invalid();
    std::set<std::string> s;
    int pre=0;
    for(int i=0;i<=str.size();i++){
        if(i==str.size()||str[i]=='|'){
            if(i==pre) throw Invalid();
            std::string tmp=str.substr(pre,i-pre);
            if(s.find(tmp)!=s.end()) throw Invalid();
            s.insert(tmp);
            keyword.push_back(tmp);
            pre=i+1;
        }
    }
}
void query_book_ISBN(std::string &str,std::vector<Book> &ans){
    std::vector<int> bookid;
    ISBNfind.Query(str,bookid);
    book_data.query(bookid,ans);
}
void query_book_author(std::string &str,std::vector<Book> &ans){
    std::vector<int> bookid;
    authorfind.Query(str,bookid);
    book_data.query(bookid,ans);
}
void query_book_keyword(std::string &str,std::vector<Book> &ans){
    std::vector<int> bookid;
    keywordfind.Query(str,bookid);
    book_data.query(bookid,ans);
}
void query_book_bookname(std::string &str,std::vector<Book> &ans){
    std::vector<int> bookid;
    booknamefind.Query(str,bookid);
    book_data.query(bookid,ans);
}
Book select(std::string &str){
    std::vector<Book> ans;
    query_book_ISBN(str,ans);
    if(ans.size()>1) throw Invalid();
    if(ans.size()==1) return ans[0];
    Book tmp{};
    strcpy(tmp.ISBN,str.c_str());
    book_data.add(tmp);
    Index index;
    strcpy(index.ch,tmp.ISBN);
    index.idx=tmp.idx;
    ISBNfind.Add(index);
    return tmp;
}
void check_update_ISBN(Book &a,Book &b){
    if(strcmp(a.ISBN,b.ISBN)==0) throw Invalid();
    std::vector<int> idx;
    ISBNfind.Query(b.ISBN,idx);
    if(idx.size()) throw Invalid();
}
void update_book_ISBN(Book &a,Book &b){
    check_update_ISBN(a,b);
    Index tmp;
    strcpy(tmp.ch,a.ISBN);
    tmp.idx=a.idx;
    ISBNfind.Delete(tmp);
    strcpy(a.ISBN,b.ISBN);
    strcpy(tmp.ch,a.ISBN);
    ISBNfind.Add(tmp);
}
void update_book_author(Book &a,Book &b){
    Index tmp;
    strcpy(tmp.ch,a.author);
    tmp.idx=a.idx;
    if(a.author[0]!='\0') authorfind.Delete(tmp);
    strcpy(a.author,b.author);
    strcpy(tmp.ch,a.author);
    authorfind.Add(tmp);
}
void update_book_keyword(Book &a,Book &b){
    std::vector<std::string> keyworda,keywordb;
    if(a.keyword[0]!='\0') get_keyword(a.keyword,keyworda);
    get_keyword(b.keyword,keywordb);
    Index tmp;
    for(auto keyword:keyworda){
        strcpy(tmp.ch,keyword.c_str());
        tmp.idx=a.idx;
        keywordfind.Delete(tmp);
    }
    for(auto keyword:keywordb){
        strcpy(tmp.ch,keyword.c_str());
        tmp.idx=a.idx;
        keywordfind.Add(tmp);
    }
    strcpy(a.bookname,b.bookname);
}
void update_book_bookname(Book &a,Book &b){
    Index tmp;
    strcpy(tmp.ch,a.bookname);
    tmp.idx=a.idx;
    if(a.bookname[0]!='\0') booknamefind.Delete(tmp);
    strcpy(a.bookname,b.bookname);
    strcpy(tmp.ch,a.bookname);
    booknamefind.Add(tmp);
}
void update_book_quantity(Book &b){
    book_data.update(b);
}
#endif