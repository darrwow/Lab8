#include "DataStorage.h"
#include "Book.h"
#include "Newspaper.h"
#include "Magazine.h"
#include "InvalidDataException.h"
#include "DuplicateException.h"
#include "LimitExceededException.h"
#include "FileOpenException.h"
#include "FileIOException.h"
#include "FileFormatException.h"
#include <charconv> 
#include <fstream>
#include <sstream> 
#include <format> 

using namespace std;

namespace {
    const char SEPARATOR = ';';
    const string FILE_HEADER = "LIBRARY_DATA";
    const int FORMAT_VERSION = 1;


    void checkText(const string& text, const string& fieldName) {
        const string forbidden = string(1, SEPARATOR) + "\n\r";
        bool bad = text.find_first_of(forbidden) != string::npos;
        if (bad) {
            throw InvalidDataException(format(R"(в поле "{}" нельзя использовать ';' и перевод строки: "{}")", fieldName, text));
        }
    }

    void checkBook(const Book& book) {
        checkText(book.getTitle(), "название");
        checkText(book.getAuthor(), "автор");
        checkText(book.getGenre(), "жанр");
    }

    void checkNewspaper(const Newspaper& paper) {
        checkText(paper.getTitle(), "название");
        checkText(paper.getPublisher(), "издатель");
    }

    void checkMagazine(const Magazine& magazine) {
        checkText(magazine.getTitle(), "название");
        checkText(magazine.getTopic(), "тематика");
        checkText(magazine.getTargetAudience(), "аудитория");
    }

    void checkBranch(const Branch& branch) {
        checkText(branch.getName(), "название филиала");
        for (int i = 0; i < branch.getBooks().getCount(); ++i) checkBook(*branch.getBooks().get(i));
        for (int i = 0; i < branch.getNewspapers().getCount(); ++i) checkNewspaper(*branch.getNewspapers().get(i));
        for (int i = 0; i < branch.getMagazines().getCount(); ++i) checkMagazine(*branch.getMagazines().get(i));
    }

    void checkAllText(const Collection<Branch>& branches) {
        for (int i = 0; i < branches.getCount(); ++i) checkBranch(*branches.get(i));
    }

    void writeHeader(ostream& out) {
        out << FILE_HEADER << ';' << FORMAT_VERSION << '\n';
    }

    void writeBranches(ostream& out, const Collection<Branch>& branches) {
        out << "BRANCHES;" << branches.getCount() << '\n';
        for (int i = 0; i < branches.getCount(); ++i) {
            const Branch& branch = *branches.get(i);
            out << branch.getId() << ';' << branch.getName() << ';' << branch.getCapacity() << '\n';
        }
    }

    void writeBook(ostream& out, int branchId, const Book& book) {
        out << "BOOK;" << branchId << ';' << book.getId() << ';' << book.getTitle() << ';'
            << book.getYear() << ';' << book.getAuthor() << ';' << book.getGenre() << ';'
            << book.getPageCount() << '\n';
    }

    void writeNewspaper(ostream& out, int branchId, const Newspaper& paper) {
        out << "NEWSPAPER;" << branchId << ';' << paper.getId() << ';' << paper.getTitle() << ';'
            << paper.getYear() << ';' << paper.getIssueNumber() << ';' << paper.getCirculation() << ';'
            << paper.getPublisher() << '\n';
    }

    void writeMagazine(ostream& out, int branchId, const Magazine& magazine) {
        out << "MAGAZINE;" << branchId << ';' << magazine.getId() << ';' << magazine.getTitle() << ';'
            << magazine.getYear() << ';' << magazine.getTopic() << ';' << magazine.getIssueNumber() << ';'
            << magazine.getTargetAudience() << '\n';
    }

    void writeBranchItems(ostream& out, const Branch& branch) {
        for (int i = 0; i < branch.getBooks().getCount(); ++i)
            writeBook(out, branch.getId(), *branch.getBooks().get(i));
        for (int i = 0; i < branch.getNewspapers().getCount(); ++i)
            writeNewspaper(out, branch.getId(), *branch.getNewspapers().get(i));
        for (int i = 0; i < branch.getMagazines().getCount(); ++i)
            writeMagazine(out, branch.getId(), *branch.getMagazines().get(i));
    }

    int countItems(const Collection<Branch>& branches) {
        int total = 0;
        for (int i = 0; i < branches.getCount(); ++i) total += branches.get(i)->getItemsCount();
        return total;
    }

    void writeItems(ostream& out, const Collection<Branch>& branches) {
        out << "ITEMS;" << countItems(branches) << '\n';
        for (int i = 0; i < branches.getCount(); ++i) writeBranchItems(out, *branches.get(i));
    }

    struct Reader {
        ifstream& file;
        int lineNumber = 0;
    };

    string readLine(Reader& reader) {
        string line;
        if (!getline(reader.file, line)) {
            if (reader.file.eof()) {
                throw FileFormatException(reader.lineNumber + 1, "неожиданный конец файла");
            }
            throw FileIOException(format("сбой при чтении файла (строка {})", reader.lineNumber + 1));
        }
        ++reader.lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    }

    void splitFields(const string& line, Collection<string>& fields) {
        istringstream stream(line);
        string field;
        while (getline(stream, field, SEPARATOR)) {
            fields.add(make_unique<string>(field));
        }
        if (!line.empty() && line.back() == SEPARATOR) {
            fields.add(make_unique<string>(""));
        }
    }

    void readFields(Reader& reader, Collection<string>& fields) {
        splitFields(readLine(reader), fields);
    }

    void expectFieldCount(const Reader& reader, const Collection<string>& fields, int expected, const string& what) {
        if (fields.getCount() != expected) {
            throw FileFormatException(reader.lineNumber,
                format("запись {}: ожидалось полей {}, найдено {}", what, expected, fields.getCount()));
        }
    }

    int toInt(const Reader& reader, const string& text, const string& fieldName) {
        int value = 0;
        const char* begin = text.data();
        const char* end = begin + text.size();
        auto [pos, error] = from_chars(begin, end, value);
        if (error != errc() || pos != end) {
            throw FileFormatException(reader.lineNumber,
                format(R"(поле "{}" должно быть числом, а не "{}")", fieldName, text));
        }
        return value;
    }

    int toPositive(const Reader& reader, const string& text, const string& fieldName) {
        int value = toInt(reader, text, fieldName);
        if (value <= 0) {
            throw FileFormatException(reader.lineNumber, format("поле \"{}\" должно быть больше 0", fieldName));
        }
        return value;
    }

    string toText(const Reader& reader, const string& text, const string& fieldName) {
        if (text.empty()) {
            throw FileFormatException(reader.lineNumber, format("поле \"{}\" не может быть пустым", fieldName));
        }
        return text;
    }

    string toAudience(const Reader& reader, const string& text) {
        if (text != "дети" && text != "подростки" && text != "взрослые" && text != "пенсионеры") {
            throw FileFormatException(reader.lineNumber,
                format("целевая аудитория \"{}\" недопустима (дети, подростки, взрослые, пенсионеры)", text));
        }
        return text;
    }

    int readSectionCount(Reader& reader, const string& sectionName) {
        Collection<string> fields;
        readFields(reader, fields);
        if (fields.getCount() != 2 || *fields.get(0) != sectionName) {
            throw FileFormatException(reader.lineNumber, format("ожидалась строка вида \"{};N\"", sectionName));
        }
        int count = toInt(reader, *fields.get(1), "количество записей");
        if (count < 0) {
            throw FileFormatException(reader.lineNumber, "количество записей не может быть отрицательным");
        }
        return count;
    }

    void readHeader(Reader& reader) {
        Collection<string> fields;
        readFields(reader, fields);
        if (fields.getCount() != 2 || *fields.get(0) != FILE_HEADER) {
            throw FileFormatException(reader.lineNumber, "это не файл данных библиотеки (нет заголовка LIBRARY_DATA)");
        }
        int version = toInt(reader, *fields.get(1), "версия формата");
        if (version != FORMAT_VERSION) {
            throw FileFormatException(reader.lineNumber, format("неподдерживаемая версия формата: {}", version));
        }
    }

    Branch* findBranch(const Collection<Branch>& branches, int id) {
        for (int i = 0; i < branches.getCount(); ++i) {
            if (branches.get(i)->getId() == id) return branches.get(i);
        }
        return nullptr;
    }

    bool itemIdExists(const Collection<Branch>& branches, int id) {
        for (int i = 0; i < branches.getCount(); ++i) {
            if (branches.get(i)->findItemById(id) != nullptr) return true;
        }
        return false;
    }

    void readBranch(Reader& reader, Collection<Branch>& loaded) {
        Collection<string> fields;
        readFields(reader, fields);
        expectFieldCount(reader, fields, 3, "филиала");
        int id = toPositive(reader, *fields.get(0), "ID филиала");
        string name = toText(reader, *fields.get(1), "название филиала");
        int capacity = toPositive(reader, *fields.get(2), "вместимость");
        if (findBranch(loaded, id) != nullptr) {
            throw FileFormatException(reader.lineNumber, format("филиал с ID {} уже есть в файле", id));
        }
        loaded.add(make_unique<Branch>(id, name, capacity));
    }

    void readBranches(Reader& reader, Collection<Branch>& loaded) {
        int count = readSectionCount(reader, "BRANCHES");
        for (int i = 0; i < count; ++i) readBranch(reader, loaded);
    }

    Branch& readTargetBranch(const Reader& reader, Collection<Branch>& loaded, const Collection<string>& fields) {
        int branchId = toPositive(reader, *fields.get(1), "ID филиала");
        Branch* branch = findBranch(loaded, branchId);
        if (branch == nullptr) {
            throw FileFormatException(reader.lineNumber,
                format("филиал с ID {} не найден, связь издания не восстановить", branchId));
        }
        return *branch;
    }

    int readItemId(const Reader& reader, const Collection<Branch>& loaded, const Collection<string>& fields) {
        int id = toPositive(reader, *fields.get(2), "ID издания");
        if (itemIdExists(loaded, id)) {
            throw FileFormatException(reader.lineNumber, format("издание с ID {} уже есть в сети", id));
        }
        return id;
    }

    void parseBook(const Reader& reader, const Collection<string>& fields, Collection<Branch>& loaded) {
        expectFieldCount(reader, fields, 8, "книги");
        Branch& branch = readTargetBranch(reader, loaded, fields);
        int id = readItemId(reader, loaded, fields);
        string title = toText(reader, *fields.get(3), "название");
        int year = toPositive(reader, *fields.get(4), "год издания");
        string author = toText(reader, *fields.get(5), "автор");
        string genre = toText(reader, *fields.get(6), "жанр");
        int pages = toPositive(reader, *fields.get(7), "количество страниц");
        branch += Book(id, title, year, author, genre, pages);
    }

    void parseNewspaper(const Reader& reader, const Collection<string>& fields, Collection<Branch>& loaded) {
        expectFieldCount(reader, fields, 8, "газеты");
        Branch& branch = readTargetBranch(reader, loaded, fields);
        int id = readItemId(reader, loaded, fields);
        string title = toText(reader, *fields.get(3), "название");
        int year = toPositive(reader, *fields.get(4), "год издания");
        int issue = toPositive(reader, *fields.get(5), "номер выпуска");
        int circulation = toPositive(reader, *fields.get(6), "тираж");
        string publisher = toText(reader, *fields.get(7), "издатель");
        branch += Newspaper(id, title, year, issue, circulation, publisher);
    }

    void parseMagazine(const Reader& reader, const Collection<string>& fields, Collection<Branch>& loaded) {
        expectFieldCount(reader, fields, 8, "журнала");
        Branch& branch = readTargetBranch(reader, loaded, fields);
        int id = readItemId(reader, loaded, fields);
        string title = toText(reader, *fields.get(3), "название");
        int year = toPositive(reader, *fields.get(4), "год издания");
        string topic = toText(reader, *fields.get(5), "тематика");
        int issue = toPositive(reader, *fields.get(6), "номер выпуска");
        string audience = toAudience(reader, *fields.get(7));
        branch += Magazine(id, title, year, topic, issue, audience);
    }

    void readItem(Reader& reader, Collection<Branch>& loaded) {
        Collection<string> fields;
        readFields(reader, fields);
        if (fields.getCount() == 0) {
            throw FileFormatException(reader.lineNumber, "пустая строка вместо записи об издании");
        }
        const string& type = *fields.get(0);
        if (type == "BOOK") parseBook(reader, fields, loaded);
        else if (type == "NEWSPAPER") parseNewspaper(reader, fields, loaded);
        else if (type == "MAGAZINE") parseMagazine(reader, fields, loaded);
        else throw FileFormatException(reader.lineNumber, format("неизвестный тип записи \"{}\"", type));
    }

    void readItems(Reader& reader, Collection<Branch>& loaded) {
        int count = readSectionCount(reader, "ITEMS");
        for (int i = 0; i < count; ++i) readItem(reader, loaded);
    }

    void checkNoExtraData(Reader& reader) {
        string line;
        while (getline(reader.file, line)) {
            ++reader.lineNumber;
            if (!line.empty() && line != "\r") {
                throw FileFormatException(reader.lineNumber, "лишние данные после последней записи");
            }
        }
        if (reader.file.bad()) {
            throw FileIOException("сбой при чтении файла");
        }
    }
}

void DataStorage::save(const Collection<Branch>& branches, const string& fileName) {
    checkAllText(branches);

    ofstream file(fileName);
    if (!file) {
        throw FileOpenException(format("не удалось открыть файл \"{}\" для записи", fileName));
    }
    writeHeader(file);
    writeBranches(file, branches);
    writeItems(file, branches);

    file.close();
    if (!file) {
        throw FileIOException(format("сбой при записи в файл \"{}\"", fileName));
    }
}

void DataStorage::load(Collection<Branch>& branches, const string& fileName) {
    ifstream file(fileName);
    if (!file) {
        throw FileOpenException(format("не удалось открыть файл \"{}\" для чтения", fileName));
    }

    Reader reader{ file };
    Collection<Branch> loaded;
    try {
        readHeader(reader);
        readBranches(reader, loaded);
        readItems(reader, loaded);
        checkNoExtraData(reader);
    }
    catch (const DuplicateException& e) {
        throw FileFormatException(reader.lineNumber, e.what());
    }
    catch (const LimitExceededException& e) {
        throw FileFormatException(reader.lineNumber, e.what());
    }
    catch (const InvalidDataException& e) {
        throw FileFormatException(reader.lineNumber, e.what());
    }

    branches.swap(loaded);
}