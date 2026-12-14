#include "FileFormatException.h"

FileFormatException::FileFormatException(int lineNumber, const std::string& message)
    : LibraryException("Ошибка формата данных в строке " + std::to_string(lineNumber) + ": " + message) {}
