#ifndef USER_DATA_HPP
#define USER_DATA_HPP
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
struct User{
    int id,pri;
    char name[30]={};
    char password[30]={};
};

class usermemory{
private:
    fstream file;
    const string filename="user.dat";
    const int SZ=sizeof(User);
public:
    inline int size(){
        file.seekp(0,std::ios::end);
        return file.tellp()/SZ;
    }
    usermemory(){
        file.open(filename,std::ios::binary|std::ios::in|std::ios::out);
        if(!file.is_open()){
            file.open(filename,std::ios::binary|std::ios::in|std::ios::out|std::ios::trunc);
        }
    }
    ~usermemory(){
        file.close();
    }
    void query(std::vector<int> &q,std::vector<User> &rt){
        rt.clear();
        for(auto &loc:q){
            if(loc<=0||loc>size()){
                throw Invalid();
            }
            file.seekg((loc-1)*SZ);
            User tmp;
            file.read(reinterpret_cast<char *>(&tmp),SZ);
            rt.push_back(tmp);
        }
    }
    inline void add(User &t){
        t.id=size()+1;
        file.seekp(0,std::ios::end);
        file.write(reinterpret_cast<char *>(&t),SZ);
    }
    inline void update(User &t){
        if(t.id<=0||t.id>size()){
            throw Invalid();
        }
        file.seekp((t.id-1)*SZ);
        file.write(reinterpret_cast<char *>(&t),SZ);
    }
};
usermemory user_data;
#endif