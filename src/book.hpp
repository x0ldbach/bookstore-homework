#ifndef BOOK_HPP
#define BOOK_HPP
#include<string>
#include<vector>
#include<book_data.hpp>
#include<data_base.hpp>
#include "exception.hpp"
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
    if(ans.size()>=1) throw Invalid();
    return ans[0];
}
void update_book_ISBN(Book &a,std::string str){
    if(strcmp(a.ISBN,str.c_str())==0) throw Invalid();
    std::vector<int> idx;
    ISBNfind.Query(str,idx);
    if(idx.size()) throw Invalid();
    Index tmp;
    strcpy(tmp.ch,a.ISBN);
    tmp.idx=a.idx;
    ISBNfind.Delete(tmp);
    strcpy(a.ISBN,str.c_str());
    strcpy(tmp.ch,a.ISBN);
    ISBNfind.Add(tmp);
    book_data.update(a);
}
#endif