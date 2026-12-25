#ifndef EXCEPTION_HPP
#define EXCEPTION_HPP
#include <exception>
class Invalid: public std::exception{
public:
    const char* what() const noexcept override{
        return "Invalid\n";
    }
};
#endif