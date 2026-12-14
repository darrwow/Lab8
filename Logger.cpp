#include "Logger.h"
#include "DateTime.h"
#include <fstream>
#include <iostream>
using namespace std;

Logger::Logger(const string& logFileName) : fileName(logFileName) {}

// Если журнал не пишется, программа продолжает работу и предупреждает один раз
void Logger::warnOnce() {
    if (warned) return;
    warned = true;
    cout << "Предупреждение: не удаётся записать журнал в файл \"" << fileName << "\".\n";
}

// deque удобен тут: добавление в конец и удаление с начала выполняются за O(1)
void Logger::remember(const string& line) {
    recent.push_back(line);
    if (recent.size() > MAX_RECENT) {
        recent.pop_front();
    }
}

void Logger::printRecent(ostream& out) const {
    if (recent.empty()) {
        out << "Событий пока нет.\n";
        return;
    }
    out << "Последние события (не более " << MAX_RECENT << "):\n";
    for (const string& line : recent) {
        out << "  " << line << "\n";
    }
}

void Logger::write(const string& event, const string& details) {
    string line = details;
    for (char& c : line) {
        if (c == '\n' || c == '\r') c = ' ';   // одно событие = одна строка
    }

    string record = currentDateTime() + " | " + event + " | " + line;
    remember(record);

    ofstream file(fileName, ios::app);         // дописываем в конец, старое не стираем
    if (!file) {
        warnOnce();
        return;
    }
    file << record << "\n";
    file.close();
    if (!file) warnOnce();
}
