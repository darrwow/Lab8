#pragma once
#include <deque>
#include <iostream>
#include <string>

// Журнал событий (.log): одна строка на событие, записи только добавляются в конец файла.
// Дополнительно Logger помнит несколько последних событий в памяти (deque) для показа в меню.
class Logger {
private:
    static constexpr std::size_t MAX_RECENT = 5;

    std::string fileName;
    bool warned = false;
    std::deque<std::string> recent;   // последние события: новое в конец, старое убирается с начала

    void warnOnce();
    void remember(const std::string& line);

public:
    explicit Logger(const std::string& logFileName);

    void write(const std::string& event, const std::string& details);
    void printRecent(std::ostream& out) const;
};
