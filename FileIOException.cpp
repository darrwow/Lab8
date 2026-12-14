#include "FileIOException.h"

FileIOException::FileIOException(const std::string& message)
    : LibraryException("Ошибка ввода-вывода: " + message) {}
