#ifndef DATA_BASE
#define DATA_BASE
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#include "exception.hpp"
const int N=1e5+9,D=700;
struct Index{
    char ch[70];
    int idx;
    bool operator<(const Index &a) const{
        int cmp=std::strcmp(ch,a.ch);
        return cmp<0||(cmp==0&&idx<a.idx);
    }
    bool operator<=(const Index &a) const{
        int cmp=std::strcmp(ch,a.ch);
        return cmp<0||(cmp==0&&idx<=a.idx);
    }
    bool operator!=(const Index &a) const{
        return idx!=a.idx||std::strcmp(ch,a.ch)!=0;
    }
    bool operator==(const Index &a) const {
        return idx==a.idx&&std::strcmp(ch,a.ch)==0;
    }
};

using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;
template<class T>
class MemoryRiver {
private:
    const int SZ=3*sizeof(int)+(D+50)*sizeof(T);//第1个是sz，第2个是pre，第3个是nxt
    fstream file;
    string file_name;
    int sizeofT = sizeof(T);
    int first=0,last=0,cnt=0;
public:
    MemoryRiver() = default;
    MemoryRiver(const string& file_name){
        initialise(file_name);
    }
    void initialise(string FN = "") {
        file_name=FN;
        string backup="backup_"+file_name;
        if(std::filesystem::exists(backup)==0){
            file.open(backup,std::ios::in|std::ios::out|std::ios::binary|std::ios::trunc);
            file.close();
        }
        else{
            file.open(backup,std::ios::in|std::ios::out|std::ios::binary);
            std::vector<int> input;
            for(int i=1;i<=3;i++){
                int tmp=0;
                file.read(reinterpret_cast<char *>(&tmp),sizeof(int));
                input.push_back(tmp);
            }
            first=input[0];
            last=input[1];
            cnt=input[2];
            file.close();
        }
        if(std::filesystem::exists(file_name)==0)
            file.open(file_name,std::ios::in|std::ios::out|std::ios::binary|std::ios::trunc);
        else{
            file.open(file_name,std::ios::in|std::ios::out|std::ios::binary);
            return;
        }
        first=last=cnt=1;
        //加一个哨兵
        int tmp=0,len=1;
        T board={"",-1};
        file.seekp(SZ);
        file.write(reinterpret_cast<char *>(&len),sizeof(int));
        file.write(reinterpret_cast<char *>(&tmp),sizeof(int));
        file.write(reinterpret_cast<char *>(&tmp),sizeof(int));
        file.write(reinterpret_cast<char *>(&board),sizeofT);
    }
    ~MemoryRiver(){
        if(!file.is_open()) return;
        string str="backup_"+file_name;
        file.close();
        file.open(str,std::ios::in|std::ios::out|std::ios::binary|std::ios::trunc);
        int tmp=1;
        file.write(reinterpret_cast<char *>(&first),sizeof(int));
        file.write(reinterpret_cast<char *>(&last),sizeof(int));
        file.write(reinterpret_cast<char *>(&cnt),sizeof(int));
        file.close();
    }
private:
    T get_T(std::pair<int,int> loc){
        T rt;
        file.seekg(loc.first*SZ+3*sizeof(int)+(loc.second-1)*sizeofT);
        file.read(reinterpret_cast<char *>(&rt),sizeofT);
        return rt;
    }
    bool Split(const int index){
        file.seekg(index*SZ);
        int sz,pre,nxt;
        file.read(reinterpret_cast<char *>(&sz),sizeof(int));
        if(sz<=D){
            return 0;
        }
        file.read(reinterpret_cast<char *>(&pre),sizeof(int));
        file.read(reinterpret_cast<char *>(&nxt),sizeof(int));
        std::vector<T> tmp;
        tmp.resize(sz-sz/2);
        file.seekg((sz/2)*sizeofT,std::ios::cur);
        file.read(reinterpret_cast<char*>(&tmp[0]),tmp.size()*sizeofT);
        cnt++;
        file.seekp(index*SZ);
        int now_sz1=sz/2;
        file.write(reinterpret_cast<const char *>(&now_sz1),sizeof(int));
        file.write(reinterpret_cast<const char *>(&pre),sizeof(int));
        file.write(reinterpret_cast<const char *>(&cnt),sizeof(int));
        file.seekp(cnt*SZ);
        int len=tmp.size();
        file.write(reinterpret_cast<char *>(&len),sizeof(int));
        file.write(reinterpret_cast<const char *>(&index),sizeof(int));
        file.write(reinterpret_cast<char *>(&nxt),sizeof(int));
        file.write(reinterpret_cast<char*>(&tmp[0]),len*sizeofT);
        if(nxt!=0){
            file.seekp(nxt*SZ+sizeof(int));
            file.write(reinterpret_cast<char *>(&cnt),sizeof(int));
        }
        else last=cnt;
        return 1;
    }
    bool Merge(const int index){
        int sz1,nxt1,sz2,nxt2,pre1,pre2;
        file.seekg(index*SZ);
        file.read(reinterpret_cast<char *>(&sz1),sizeof(int));
        file.read(reinterpret_cast<char *>(&pre1),sizeof(int));
        file.read(reinterpret_cast<char *>(&nxt1),sizeof(int));
        if(nxt1==0){
            return 0;
        }
        file.seekg(nxt1*SZ);
        file.read(reinterpret_cast<char *>(&sz2),sizeof(int));
        file.read(reinterpret_cast<char *>(&pre2),sizeof(int));
        file.read(reinterpret_cast<char *>(&nxt2),sizeof(int));
        if(sz1>0&&sz2>0&&sz1+sz2>D*4/5){
            return 0;
        }
        std::vector<T> tmp;
        tmp.resize(sz2);
        if(sz2>0)file.read(reinterpret_cast<char *>(&tmp[0]),sizeofT*sz2);
        file.seekp(index*SZ);
        int new_sz=sz2+sz1;
        file.write(reinterpret_cast<char *>(&new_sz),sizeof(int));
        file.write(reinterpret_cast<char *>(&pre1),sizeof(int));
        file.write(reinterpret_cast<char *>(&nxt2),sizeof(int));
        file.seekp(sizeofT*sz1,std::ios::cur);
        if(sz2>0) file.write(reinterpret_cast<char *>(&tmp[0]),sizeofT*sz2);
        if(nxt2!=0){
            file.seekp(nxt2*SZ+sizeof(int));
            file.write(reinterpret_cast<const char *>(&index),sizeof(int));
        }
        else last=index;
        return 1;
    }
    std::pair<int,int> Find(T target,std::vector<T> &tmp){//第一个<=T的地方
        std::pair<int,int> rt;
        int now=first,pre,nxt,sz;
        T nowT,nxtT;
        while(now){
            file.seekg(now*SZ);
            file.read(reinterpret_cast<char *>(&sz),sizeof(int));
            file.read(reinterpret_cast<char *>(&pre),sizeof(int));
            file.read(reinterpret_cast<char *>(&nxt),sizeof(int));
            file.read(reinterpret_cast<char *>(&nowT),sizeofT);
            if(target<nowT){
                break;
            }
            now=nxt;
        }
        if(now!=0) now=pre;
        else now=last;
        int loc=1;
        file.seekg(now*SZ);
        file.read(reinterpret_cast<char *>(&sz),sizeof(int));
        file.read(reinterpret_cast<char *>(&pre),sizeof(int));
        file.read(reinterpret_cast<char *>(&nxt),sizeof(int));
        tmp.resize(sz);
        file.read(reinterpret_cast<char*>(tmp.data()),sz*sizeofT);
        loc=std::upper_bound(tmp.begin(),tmp.end(),target)-tmp.begin();
        return {now,loc};
    }
public:
    void Add(T target){
        std::vector<T> new_add;
        auto loc=Find(target,new_add);
        if(loc.second>0&&new_add[loc.second-1]==target){
            return;
        }
        else{
            new_add.insert(new_add.begin()+loc.second,target);
        }
        int sz=new_add.size();
        file.seekp(loc.first*SZ);
        file.write(reinterpret_cast<char*>(&sz),sizeof(int));
        file.seekp(2*sizeof(int),std::ios::cur);
        file.write(reinterpret_cast<char*>(&new_add[0]),sz*sizeofT);
        if(sz>D) Split(loc.first);
    }
    bool Delete(T target){
        std::vector<T> tmp;
        std::pair<int,int> loc=Find(target,tmp);
        if(loc.second==0) return 0;
        if(target!=tmp[loc.second-1]){
            return 0;
        }
        tmp.erase(tmp.begin()+loc.second-1);
        int sz=tmp.size();
        file.seekp(loc.first*SZ);
        file.write(reinterpret_cast<char *>(&sz),sizeof(int));
        file.seekp(2*sizeof(int),std::ios::cur);
        if(sz>0)file.write(reinterpret_cast<char*>(&tmp[0]),sizeofT*sz);
        if(sz<D/3){
            file.seekg(loc.first*SZ+sizeof(int));
            int pre;
            file.read(reinterpret_cast<char *>(&pre),sizeof(int));
            Merge(loc.first);
            if(pre) Merge(pre);
        }
        return 1;
    }
    void Query(string str,std::vector<int> &rt){
        rt.clear();
        int cnt=0;
        int now=first,pre,nxt,sz;
        while(now!=0){
            file.seekg(now*SZ);
            file.read(reinterpret_cast<char*>(&sz),sizeof(int));
            file.read(reinterpret_cast<char*>(&pre),sizeof(int));
            file.read(reinterpret_cast<char*>(&nxt),sizeof(int));
            if(std::strcmp(get_T({now,sz}).ch,str.c_str())<0) now=nxt;
            else break;
        }
        std::pair<int,int> loc={now,1};
        std::vector<T> reg;
        while(now!=0){
            T tmp;
            reg.clear();
            file.seekg(now*SZ);
            int sz,brk=0;
            file.read(reinterpret_cast<char *>(&sz),sizeof(int));
            file.read(reinterpret_cast<char *>(&pre),sizeof(int));
            file.read(reinterpret_cast<char *>(&nxt),sizeof(int));
            reg.resize(sz);
            file.read(reinterpret_cast<char*>(reg.data()),sz*sizeofT);
            for(auto &now:reg){
                int cmp=std::strcmp(now.ch,str.c_str());
                if(cmp>0){
                    brk=1;
                    break;   
                }
                if(cmp==0){
                    rt.push_back(now.idx);
                    cnt++;
                }
            }
            if(brk) break;
            now=nxt;
        }
    }
    void Query_All(std::vector<int> &rt){
        rt.clear();
        int now=first;
        while(now){
            file.seekg(now*SZ);
            int sz,pre,nxt;
            file.read(reinterpret_cast<char *>(&sz),sizeof(int));
            file.read(reinterpret_cast<char *>(&pre),sizeof(int));
            file.read(reinterpret_cast<char *>(&nxt),sizeof(int));
            std::vector<T> tmp;
            tmp.resize(sz);
            if(sz>0) file.read(reinterpret_cast<char *>(&tmp[0]),sz*sizeofT);
            for(const auto &add:tmp){
                if(add.idx!=-1){
                    rt.push_back(add.idx);
                }
            }
            now=nxt;
        }
    }
};
MemoryRiver<Index> ISBNfind("ISBNindex.dat"),
authorfind("authorindex.dat"),
booknamefind("booknameindex.dat"),
keywordfind("keywordindex.dat"),
userfind("userindex.dat");
#endif