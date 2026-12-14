#include <iomanip>
#include <format>
#include <iostream>
#include <string>
#include "Book.h"
#include "Branch.h"
#include "Collection.h"
#include "LibraryItem.h"
#include "Magazine.h"
#include "Newspaper.h"
#include "LibraryException.h"
#include "InvalidDataException.h"
#include "LimitExceededException.h"
#include "DuplicateException.h"
#include "ObjectNotFoundException.h"
#include "OutOfRangeException.h"
#include "InvalidOperationException.h"
#include "RelationException.h"
#include "FileOpenException.h"
#include "FileIOException.h"
#include "FileFormatException.h"
#include "DataStorage.h"
#include "Logger.h"
#include "ReportWriter.h"
#include "LibraryAnalytics.h"
#include <fstream>
#include <algorithm>
#include <map>
#include <set>
#include <vector>

using namespace std;
const int CURRENT_YEAR = 2026;
const string DATA_FILE = "library_data.txt";
const string LOG_FILE = "library.log";
const string REPORT_FILE = "library_report.txt";

int readInt(const string& prompt) {
    cout << prompt;
    return readNumber(cin);
}

void printBranches(const Collection<Branch>& branches) {
    branches.print(cout);
}

void showBranches(const Collection<Branch>& branches) {
    for (int i = 0; i < branches.getCount(); ++i) {
        branches.get(i)->printCatalog();
    }
}

LibraryItem* findItem(const Collection<Branch>& branches, int id) {
    for (int i = 0; i < branches.getCount(); ++i) {
        LibraryItem* item = branches.get(i)->findItemById(id);
        if (item != nullptr) return item;
    }
    return nullptr;
}

Book* findBook(const Collection<Branch>& branches, int id) {
    return dynamic_cast<Book*>(findItem(branches, id));
}

Newspaper* findNewspaper(const Collection<Branch>& branches, int id) {
    return dynamic_cast<Newspaper*>(findItem(branches, id));
}

Magazine* findMagazine(const Collection<Branch>& branches, int id) {
    return dynamic_cast<Magazine*>(findItem(branches, id));
}

void printFullInfo(const Collection<Branch>& branches, int id) {
    const LibraryItem* item = findItem(branches, id);
    if (item == nullptr) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено", id));
    }
    cout << "Тип: " << item->getType() << "\n" << *item;
}

void showItemInfo(const Collection<Branch>& branches) {
    showBranches(branches);
    int id = readInt("Введите ID издания: ");
    printFullInfo(branches, id);
}

void reportAdded(const LibraryItem& item, const Branch& branch, Logger& logger) {
    cout << "Добавлено: [" << item.getType() << "] \"" << item.getTitle()
        << "\" в филиал \"" << branch.getName() << "\".\n";
    logger.write("ADD_ITEM", format("{} ID {} «{}» в филиал «{}»",
        item.getType(), item.getId(), item.getTitle(), branch.getName()));
}

void addItem(const Collection<Branch>& branches, Logger& logger) {
    cout << "Что добавить? 1 - книга, 2 - газета, 3 - журнал: ";
    int type = readNumber(cin);
    if (type < 1 || type > 3) {
        throw OutOfRangeException(format("тип издания {} вне диапазона 1..3", type));
    }
    cout << "В какой филиал добавить?\n";
    printBranches(branches);
    int choice = readInt("Номер филиала: ");
    if (choice < 1 || choice > branches.getCount()) {
        throw OutOfRangeException(format("номер филиала {} вне диапазона 1..{}", choice, branches.getCount()));
    }
    Branch& branch = *branches.get(choice - 1);

    int id = readInt("Инвентарный номер (ID): ");
    if (id <= 0) {
        throw InvalidDataException("ID должен быть больше 0");
    }
    if (findItem(branches, id) != nullptr) {
        throw DuplicateException(format("издание с ID {} уже есть в сети", id));
    }

    if (type == 1) {
        Book book(id, "", 0, "", "", 0);
        cin >> book;
        branch += book;
        reportAdded(book, branch, logger);
    }
    else if (type == 2) {
        Newspaper paper(id, "", 0, 0, 0, "");
        cin >> paper;
        branch += paper;
        reportAdded(paper, branch, logger);
    }
    else {
        Magazine magazine(id, "", 0, "", 0, "");
        cin >> magazine;
        branch += magazine;
        reportAdded(magazine, branch, logger);
    }
}

void deleteItem(const Collection<Branch>& branches, Logger& logger) {
    printBranches(branches);
    int choice = readInt("Из какого филиала удалить издание: ");
    if (choice < 1 || choice > branches.getCount()) {
        throw OutOfRangeException(format("номер филиала {} вне диапазона 1..{}", choice, branches.getCount()));
    }
    Branch& branch = *branches.get(choice - 1);
    branch.printCatalog();
    int id = readInt("Введите ID издания для удаления: ");
    const LibraryItem* item = branch.findItemById(id);
    string description;
    if (item != nullptr) {
        description = format("{} ID {} «{}» из филиала «{}»", item->getType(), id, item->getTitle(), branch.getName());
    }
    branch -= id;
    logger.write("REMOVE_ITEM", description);
}

void showUpToYear(const Collection<Branch>& branches) {
    int year = readInt("Введите год: ");
    Book ref(0, "", year, "", "", 0);
    int total = 0;
    for (int i = 0; i < branches.getCount(); ++i) {
        total += branches.get(i)->printItemsUpToYear(ref);
    }
    if (total == 0) {
        cout << "Таких изданий нет.\n";
    }
}

void showAfterYear(const Collection<Branch>& branches) {
    int year = readInt("Введите год: ");
    Book ref(0, "", year, "", "", 0);
    int total = 0;
    for (int i = 0; i < branches.getCount(); ++i) {
        total += branches.get(i)->printItemsAfterYear(ref);
    }
    if (total == 0) {
        cout << "Таких изданий нет.\n";
    }
}

void showLoanTerms(const Collection<Branch>& branches) {
    for (int i = 0; i < branches.getCount(); ++i) {
        branches.get(i)->printLoanTerms();
    }
}

void useBookMethod(const Collection<Branch>& branches) {
    showBranches(branches);
    int id = readInt("Введите ID книги: ");
    const Book* book = findBook(branches, id);
    if (book == nullptr) {
        throw ObjectNotFoundException(format("книга с ID {} не найдена", id));
    }
    int pages = readInt("Сколько страниц в день читает читатель: ");
    if (book->canFinishInLoanPeriod(pages)) {
        cout << "Читатель успеет дочитать книгу за срок выдачи (" << book->getLoanDays() << " дн.).\n";
    }
    else {
        cout << "Читатель НЕ успеет дочитать книгу за срок выдачи (" << book->getLoanDays() << " дн.).\n";
    }
}

void useNewspaperMethod(const Collection<Branch>& branches) {
    showBranches(branches);
    int id = readInt("Введите ID газеты: ");
    const Newspaper* paper = findNewspaper(branches, id);
    if (paper == nullptr) {
        throw ObjectNotFoundException(format("газета с ID {} не найдена", id));
    }
    if (paper->canTakeHome(CURRENT_YEAR)) {
        cout << "Номер можно взять домой.\n";
    }
    else {
        cout << "Номер домой брать нельзя (маленький тираж и/или старше 15 лет).\n";
    }
}

void useMagazineMethod(const Collection<Branch>& branches) {
    showBranches(branches);
    int id = readInt("Введите ID журнала: ");
    const Magazine* magazine = findMagazine(branches, id);
    if (magazine == nullptr) {
        throw ObjectNotFoundException(format("журнал с ID {} не найден", id));
    }
    string audience = Magazine::chooseAudience(cin); // выбор из 4 вариантов
    if (magazine->suitableFor(audience)) {
        cout << "Журнал подходит для этой аудитории.\n";
    }
    else {
        cout << "Журнал не подходит для этой аудитории.\n";
    }
}

void useInheritedSetter(const Collection<Branch>& branches, Logger& logger) {
    cout << "Изменение названия (setTitle() объявлен в LibraryItem и работает для любого издания).\n";
    showBranches(branches);
    int id = readInt("Введите ID издания: ");
    LibraryItem* item = findItem(branches, id);
    if (item == nullptr) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено", id));
    }
    cout << "Новое название: ";
    string title;
    getline(cin, title);
    string oldTitle = item->getTitle();
    item->setTitle(title);
    logger.write("RENAME_ITEM", format("ID {}: «{}» -> «{}»", id, oldTitle, title));
    cout << "\nПосле изменения:\n";
    printFullInfo(branches, id);
}

//расчёт выплаты за утерю
void printLossPayment(const LibraryItem& item) {
    cout << "\n" << item.getType() << " \"" << item.getTitle() << "\":\n";
    double pay = item.calculateLossCost(CURRENT_YEAR, cout);
    cout << ">>> К оплате: " << pay << " руб.\n";
}

void payForLoss(const Collection<Branch>& branches) {
    showBranches(branches);
    int id = readInt("Введите ID издания: ");
    const LibraryItem* item = findItem(branches, id);
    if (item == nullptr) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено", id));
    }
    printLossPayment(*item);
}


void showBooksToFinish(const Collection<Branch>& branches) {
    int pages = readInt("Сколько страниц в день читает читатель: ");
    int total = 0;
    for (int i = 0; i < branches.getCount(); ++i) {
        const Branch& branch = *branches.get(i);
        cout << "--- " << branch.getName() << " ---\n";
        total += printIf(branch.getBooks(),
            [pages](const Book& book) { return book.canFinishInLoanPeriod(pages); }, cout);
    }
    if (total == 0) {
        cout << "Таких книг нет.\n";
    }
}

void showNewspapersToTakeHome(const Collection<Branch>& branches) {
    int total = 0;
    for (int i = 0; i < branches.getCount(); ++i) {
        const Branch& branch = *branches.get(i);
        cout << "--- " << branch.getName() << " ---\n";
        total += printIf(branch.getNewspapers(),
            [](const Newspaper& paper) { return paper.canTakeHome(CURRENT_YEAR); }, cout);
    }
    if (total == 0) {
        cout << "Таких газет нет.\n";
    }
}

void showMagazinesForAudience(const Collection<Branch>& branches) {
    string audience = Magazine::chooseAudience(cin);
    int total = 0;
    for (int i = 0; i < branches.getCount(); ++i) {
        const Branch& branch = *branches.get(i);
        cout << "--- " << branch.getName() << " ---\n";
        total += printIf(branch.getMagazines(),
            [&audience](const Magazine& magazine) { return magazine.suitableFor(audience); }, cout);
    }
    if (total == 0) {
        cout << "Таких журналов нет.\n";
    }
}

void deleteBranch(Collection<Branch>& branches, Logger& logger) {
    printBranches(branches);
    int choice = readInt("Какой филиал удалить: ");
    if (choice < 1 || choice > branches.getCount()) {
        throw OutOfRangeException(format("номер филиала {} вне диапазона 1..{}", choice, branches.getCount()));
    }
    const Branch& branch = *branches.get(choice - 1);
    if (branch.getItemsCount() > 0) {
        throw RelationException(format("нельзя удалить филиал \"{}\", в нём ещё {} изданий", branch.getName(), branch.getItemsCount()));
    }
    string name = branch.getName();
    cout << "Филиал \"" << name << "\" удалён.\n";
    branches.removeAt(choice - 1);
    logger.write("REMOVE_BRANCH", format("Филиал «{}»", name));
}

void saveState(const Collection<Branch>& branches, Logger& logger) {
    DataStorage::save(branches, DATA_FILE);
    cout << "Состояние сохранено в файл " << DATA_FILE << ".\n";
    logger.write("SAVE", "Сохранено в " + DATA_FILE);
}

void loadState(Collection<Branch>& branches, Logger& logger) {
    DataStorage::load(branches, DATA_FILE);
    cout << "Состояние загружено из файла " << DATA_FILE << ".\n";
    logger.write("LOAD", "Загружено из " + DATA_FILE);
}

void makeReport(const Collection<Branch>& branches, Logger& logger) {
    ReportWriter::write(branches, REPORT_FILE);
    cout << "Отчёт сформирован: " << REPORT_FILE << ".\n";
    logger.write("REPORT", "Отчёт записан в " + REPORT_FILE);
}

// Загрузка при запуске: если файла нет, остаются пустые филиалы; если файл повреждён, показываем ошибку
void loadOnStart(Collection<Branch>& branches, Logger& logger) {
    ifstream probe(DATA_FILE);
    if (!probe) {
        cout << "Файл данных " << DATA_FILE << " не найден, начинаем с пустых филиалов.\n";
        logger.write("AUTOLOAD", "Файл " + DATA_FILE + " не найден, первый запуск");
        return;
    }
    probe.close();
    try {
        DataStorage::load(branches, DATA_FILE);
        cout << "Данные загружены из файла " << DATA_FILE << ".\n";
        logger.write("AUTOLOAD", "Загружено из " + DATA_FILE);
    }
    catch (const LibraryException& e) {
        cout << "Не удалось загрузить данные. " << e.what() << "\n";
        cout << "Программа запущена с пустыми филиалами.\n";
        logger.write("ERROR", e.what());
    }
}

// ===== Аналитика (STL): вывод результатов, сами расчёты в LibraryAnalytics =====

void printEntry(const ItemEntry& entry) {
    const LibraryItem& item = *entry.item;
    cout << "  [" << item.getType() << "] ID " << item.getId() << ": \"" << item.getTitle()
        << "\", " << item.getYear() << " г., филиал \"" << entry.branchName << "\"\n";
}

void printEntries(const vector<ItemEntry>& entries) {
    if (entries.empty()) {
        cout << "Ничего не найдено.\n";
        return;
    }
    for_each(entries.begin(), entries.end(), printEntry);
    cout << "Всего: " << entries.size() << "\n";
}

void printGroups(const map<string, int>& groups) {
    if (groups.empty()) {
        cout << "  (нет данных)\n";
        return;
    }
    for (const auto& [name, count] : groups) {
        cout << "  " << name << ": " << count << "\n";
    }
}

void printNames(const set<string>& names) {
    if (names.empty()) {
        cout << "  (нет данных)\n";
        return;
    }
    for (const string& name : names) {
        cout << "  " << name << "\n";
    }
}

void analyticsSearch(const Collection<Branch>& branches) {
    cout << "Тип: 0 - любой, 1 - книга, 2 - газета, 3 - журнал: ";
    int type = readNumber(cin);
    if (type < 0 || type > 3) {
        throw OutOfRangeException(format("тип издания {} вне диапазона 0..3", type));
    }
    int yearFrom = readInt("Год издания от: ");
    int yearTo = readInt("Год издания до: ");
    cout << "Часть названия (Enter - любое): ";
    string titlePart;
    getline(cin, titlePart);

    const string typeNames[] = { "", "Книга", "Газета", "Журнал" };
    auto all = LibraryAnalytics::collectAll(branches);
    printEntries(LibraryAnalytics::search(all, typeNames[type], yearFrom, yearTo, titlePart));
}

void analyticsSort(const Collection<Branch>& branches) {
    int mode = readInt("Сортировать: 1 - по году, 2 - по названию: ");
    if (mode < 1 || mode > 2) {
        throw OutOfRangeException(format("вариант {} вне диапазона 1..2", mode));
    }
    auto all = LibraryAnalytics::collectAll(branches);
    printEntries(mode == 1 ? LibraryAnalytics::sortedByYear(all) : LibraryAnalytics::sortedByTitle(all));
}

void analyticsMinMax(const Collection<Branch>& branches) {
    auto all = LibraryAnalytics::collectAll(branches);
    if (all.empty()) {
        cout << "В сети нет изданий.\n";
        return;
    }
    cout << "Самое старое издание:\n";
    printEntry(*LibraryAnalytics::oldest(all));
    cout << "Самое новое издание:\n";
    printEntry(*LibraryAnalytics::newest(all));

    const Book* book = LibraryAnalytics::thickestBook(LibraryAnalytics::collectBooks(branches));
    if (book != nullptr) {
        cout << "Самая большая книга: \"" << book->getTitle() << "\", " << book->getPageCount() << " стр.\n";
    }
    const Newspaper* paper = LibraryAnalytics::biggestCirculation(LibraryAnalytics::collectNewspapers(branches));
    if (paper != nullptr) {
        cout << "Газета с наибольшим тиражом: \"" << paper->getTitle() << "\", " << paper->getCirculation() << " экз.\n";
    }
}

void analyticsCount(const Collection<Branch>& branches) {
    int year = readInt("Сколько изданий выпущено в указанном году и раньше. Год: ");
    int pages = readInt("Сколько книг толще указанного числа страниц. Страниц: ");
    auto all = LibraryAnalytics::collectAll(branches);
    cout << "Изданий до " << year << " г. включительно: " << LibraryAnalytics::countUpToYear(all, year) << "\n";
    cout << "Книг больше " << pages << " стр.: "
        << LibraryAnalytics::countLongBooks(LibraryAnalytics::collectBooks(branches), pages) << "\n";
}

void analyticsGroups(const Collection<Branch>& branches) {
    auto all = LibraryAnalytics::collectAll(branches);
    cout << "По типам:\n";
    printGroups(LibraryAnalytics::groupByType(all));
    cout << "Книги по жанрам:\n";
    printGroups(LibraryAnalytics::groupByGenre(LibraryAnalytics::collectBooks(branches)));
    cout << "По десятилетиям:\n";
    auto decades = LibraryAnalytics::groupByDecade(all);
    if (decades.empty()) cout << "  (нет данных)\n";
    for (const auto& [decade, count] : decades) {
        cout << "  " << decade << "-е: " << count << "\n";
    }
}

void analyticsStatistics(const Collection<Branch>& branches) {
    auto all = LibraryAnalytics::collectAll(branches);
    cout << "Всего изданий в сети: " << all.size() << "\n";
    if (all.empty()) return;
    cout << "Средний год издания: " << LibraryAnalytics::averageYear(all) << "\n";
    auto books = LibraryAnalytics::collectBooks(branches);
    if (!books.empty()) {
        cout << "Среднее число страниц в книге: " << LibraryAnalytics::averagePages(books) << "\n";
    }
    const Branch* branch = LibraryAnalytics::mostFilledBranch(branches);
    cout << "Больше всего изданий в филиале: " << *branch << "\n";
}

void analyticsUnique(const Collection<Branch>& branches) {
    cout << "Жанры книг:\n";
    printNames(LibraryAnalytics::uniqueGenres(LibraryAnalytics::collectBooks(branches)));
    cout << "Издатели газет:\n";
    printNames(LibraryAnalytics::uniquePublishers(LibraryAnalytics::collectNewspapers(branches)));
    cout << "Тематики журналов:\n";
    printNames(LibraryAnalytics::uniqueTopics(branches));
}

void printAnalyticsMenu() {
    cout << "\n--- Аналитика (STL) ---\n";
    cout << "1. Поиск по типу, годам и части названия\n";
    cout << "2. Сортировка изданий\n";
    cout << "3. Самое старое/новое издание, самая большая книга, самый большой тираж\n";
    cout << "4. Подсчёт изданий по условию\n";
    cout << "5. Группировка (типы, жанры, десятилетия)\n";
    cout << "6. Статистика\n";
    cout << "7. Уникальные жанры, издатели, тематики\n";
    cout << "8. Последние события\n";
    cout << "0. Назад\n";
}

void analyticsMenu(const Collection<Branch>& branches, Logger& logger) {
    printAnalyticsMenu();
    int choice = readInt("Выберите пункт аналитики: ");
    switch (choice) {
    case 1: analyticsSearch(branches); break;
    case 2: analyticsSort(branches); break;
    case 3: analyticsMinMax(branches); break;
    case 4: analyticsCount(branches); break;
    case 5: analyticsGroups(branches); break;
    case 6: analyticsStatistics(branches); break;
    case 7: analyticsUnique(branches); break;
    case 8: logger.printRecent(cout); break;
    case 0: return;
    default: cout << "Такого пункта нет.\n";
    }
}

void printMenu() {
    cout << "\n========== Сеть библиотек ==========\n";
    cout << "1. Показать филиалы и издания в них\n";
    cout << "2. Информация об издании\n";
    cout << "3. Добавить издание\n";
    cout << "4. Удалить издание\n";
    cout << "5. Издания, выпущенные в указанном году и раньше\n";
    cout << "6. Издания, выпущенные после указанного года\n";
    cout << "7. Сроки выдачи изданий\n";
    cout << "8. Книга: успеет ли читатель дочитать\n";
    cout << "9. Газета: можно ли взять домой\n";
    cout << "10. Журнал: подходит ли аудитории\n";
    cout << "11. Изменить название издания\n";
    cout << "12. Выплата за утерю издания\n";
    cout << "13. Все книги, которые читатель успеет дочитать\n";
    cout << "14. Все газеты, которые можно взять домой\n";
    cout << "15. Все журналы для выбранной аудитории\n";
    cout << "16. Удалить филиал\n";
    cout << "17. Сохранить состояние в файл\n";
    cout << "18. Загрузить состояние из файла\n";
    cout << "19. Сформировать отчёт\n";
    cout << "20. Аналитика (STL)\n";
    cout << "0. Выход\n";
    cout << "=====================================\n";
}

int main() {
    cout << fixed << setprecision(2);

    Collection<Branch> branches;
    branches.add(make_unique<Branch>(1, "Филиал №1", 10));
    branches.add(make_unique<Branch>(2, "Филиал №2", 10));
    branches.add(make_unique<Branch>(3, "Филиал №3", 10));

    Logger logger(LOG_FILE);
    logger.write("START", "Программа запущена");
    loadOnStart(branches, logger);

    int choice = -1;
    do {
        try {
            printMenu();
            choice = readInt("Выберите пункт меню: ");
            switch (choice) {
            case 1: showBranches(branches); break;
            case 2: showItemInfo(branches); break;
            case 3: addItem(branches, logger); break;
            case 4: deleteItem(branches, logger); break;
            case 5: showUpToYear(branches); break;
            case 6: showAfterYear(branches); break;
            case 7: showLoanTerms(branches); break;
            case 8: useBookMethod(branches); break;
            case 9: useNewspaperMethod(branches); break;
            case 10: useMagazineMethod(branches); break;
            case 11: useInheritedSetter(branches, logger); break;
            case 12: payForLoss(branches); break;
            case 13: showBooksToFinish(branches); break;
            case 14: showNewspapersToTakeHome(branches); break;
            case 15: showMagazinesForAudience(branches); break;
            case 16: deleteBranch(branches, logger); break;
            case 17: saveState(branches, logger); break;
            case 18: loadState(branches, logger); break;
            case 19: makeReport(branches, logger); break;
            case 20: analyticsMenu(branches, logger); break;
            case 0: cout << "Завершение работы.\n"; break;
            default: cout << "Такого пункта меню нет.\n";
            }
        }
        catch (const InvalidDataException& e) {
            cout << "Проверьте введённые данные. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const LimitExceededException& e) {
            cout << "Лимит исчерпан, освободите место или выберите другой филиал. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const DuplicateException& e) {
            cout << "Укажите другой ID. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const ObjectNotFoundException& e) {
            cout << "Посмотрите список изданий (пункт 1) и проверьте ID. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const OutOfRangeException& e) {
            cout << "Выберите значение из допустимого диапазона. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const InvalidOperationException& e) {
            cout << "Эту операцию сейчас выполнить нельзя. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const RelationException& e) {
            cout << "Сначала уберите связанные объекты. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const FileOpenException& e) {
            cout << "Проверьте имя файла и права доступа. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const FileIOException& e) {
            cout << "Проверьте свободное место на диске и права доступа. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const FileFormatException& e) {
            cout << "Файл повреждён или изменён вручную, исправьте его. " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const LibraryException& e) {
            cout << "Ошибка библиотеки: " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (const exception& e) {
            cout << "Непредвиденная ошибка: " << e.what() << "\n";
            logger.write("ERROR", e.what());
        }
        catch (...) {
            cout << "Неизвестная ошибка.\n";
            logger.write("ERROR", "Неизвестная ошибка");
        }
    } while (choice != 0);

    logger.write("EXIT", "Программа завершена");

    return 0;
}
