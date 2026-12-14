#pragma once                 //Неверное содержимое файла данных
#include <string>
#include "LibraryException.h"

class FileFormatException : public LibraryException {
public:
    FileFormatException(int lineNumber, const std::string& message);
};
