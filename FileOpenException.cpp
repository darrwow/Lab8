#include "FileOpenException.h"

FileOpenException::FileOpenException(const std::string& message)
    : LibraryException("Ошибка открытия файла: " + message) {}
