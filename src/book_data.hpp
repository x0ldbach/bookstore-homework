#ifndef BOOK_DATA_HPP
#define BOOK_DATA_HPP
#include <exception>
#include <fstream>
#include <string>
#include <vector>
using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;
class Invalid: public std::exception{
public:
    const char* what() const noexcept override{
        return "Invalid\n";
    }
};
struct Book{
    int id=0;
    char ISBN[30]={};
    char author[70]={},bookname[70]={};
    char keyword[70]={};
    int quantity=0;
    double price=0,totalcost=0;
};

class bookmemory{
private:
    fstream file;
    const string filename="book.dat";
    const int SZ=sizeof(Book);
public:
    inline int size(){
        file.seekp(0,std::ios::end);
        return file.tellp()/SZ;
    }
    bookmemory(){
        file.open(filename,std::ios::binary|std::ios::in|std::ios::out);
        if(!file.is_open()){
            file.open(filename,std::ios::binary|std::ios::in|std::ios::out|std::ios::trunc);
        }
    }
    ~bookmemory(){
        file.close();
    }
    void query(std::vector<int> &q,std::vector<Book> &rt){
        rt.clear();
        for(auto &loc:q){
            if(loc<=0||loc>size()){
                throw Invalid();
            }
            file.seekg((loc-1)*SZ);
            Book tmp;
            file.read(reinterpret_cast<char *>(&tmp),SZ);
            rt.push_back(tmp);
        }
    }
    inline void add(Book &t){
        t.id=size()+1;
        file.seekp(0,std::ios::end);
        file.write(reinterpret_cast<char *>(&t),SZ);
    }
    inline void update(Book &t){
        if(t.id<=0||t.id>size()){
            throw Invalid();
        }
        file.seekp((t.id-1)*SZ);
        file.write(reinterpret_cast<char *>(&t),SZ);
    }
};
bookmemory book_data;
#endif