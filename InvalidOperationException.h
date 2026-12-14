#pragma once                 //Недопустимая операция над объектом
#include <string>
#include "LibraryException.h" 

class InvalidOperationException : public LibraryException {
public:
    explicit InvalidOperationException(const std::string& message);
};
