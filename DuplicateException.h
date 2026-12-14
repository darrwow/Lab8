#pragma once                 //Попытка создать объект с уже занятым ID
#include <string>
#include "LibraryException.h"

class DuplicateException : public LibraryException {
public:
    explicit DuplicateException(const std::string& message);
};
