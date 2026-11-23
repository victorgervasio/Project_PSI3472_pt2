#ifndef MY_HEADER_H
#define MY_HEADER_H

#include <iostream>

class  MyHeader {
public:
    MyHeader() { 
        std::cout << "\nNew MyHeader instance created." << std::endl; 
        attr = 1;
    }
    ~MyHeader() { std::cout << "MyHeader instance destroyed." << std::endl; }
    int get_attr();
    void set_attr(int attr); 
private:
    int attr = 0;
};

#endif
