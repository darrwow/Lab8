#pragma once                 //Не удалось открыть файл
#include <string>
#include "LibraryException.h"

class FileOpenException : public LibraryException {
public:
    explicit FileOpenException(const std::string& message);
};
