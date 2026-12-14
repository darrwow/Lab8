#pragma once                 //Сбой чтения или записи файла
#include <string>
#include "LibraryException.h"

class FileIOException : public LibraryException {
public:
    explicit FileIOException(const std::string& message);
};
