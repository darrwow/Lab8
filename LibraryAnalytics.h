#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Book.h"
#include "Branch.h"
#include "Collection.h"
#include "LibraryItem.h"
#include "Newspaper.h"

// Издание вместе с названием филиала, в котором оно лежит
struct ItemEntry {
    const LibraryItem* item;
    std::string branchName;
};

// Обработка данных сети библиотек стандартными контейнерами и алгоритмами STL.
// Класс ничего не выводит на экран: он только считает и возвращает результат.
class LibraryAnalytics {
public:
    // vector: собрать все издания сети в один список
    static std::vector<ItemEntry> collectAll(const Collection<Branch>& branches);
    static std::vector<const Book*> collectBooks(const Collection<Branch>& branches);
    static std::vector<const Newspaper*> collectNewspapers(const Collection<Branch>& branches);

    // поиск по нескольким критериям; typeName пустой = любой тип, titlePart пустой = любое название
    static std::vector<ItemEntry> search(const std::vector<ItemEntry>& all, const std::string& typeName,
        int yearFrom, int yearTo, const std::string& titlePart);

    // сортировка (возвращается отсортированная копия, исходный список не меняется)
    static std::vector<ItemEntry> sortedByYear(std::vector<ItemEntry> entries);
    static std::vector<ItemEntry> sortedByTitle(std::vector<ItemEntry> entries);

    // минимумы и максимумы (nullptr, если список пуст)
    static const ItemEntry* oldest(const std::vector<ItemEntry>& all);
    static const ItemEntry* newest(const std::vector<ItemEntry>& all);
    static const Book* thickestBook(const std::vector<const Book*>& books);
    static const Newspaper* biggestCirculation(const std::vector<const Newspaper*>& papers);

    // подсчёт по условию
    static int countUpToYear(const std::vector<ItemEntry>& all, int year);
    static int countLongBooks(const std::vector<const Book*>& books, int pages);

    // map: группировка (ключ - название группы, значение - сколько изданий)
    static std::map<std::string, int> groupByType(const std::vector<ItemEntry>& all);
    static std::map<std::string, int> groupByGenre(const std::vector<const Book*>& books);
    static std::map<int, int> groupByDecade(const std::vector<ItemEntry>& all);

    // статистика
    static double averageYear(const std::vector<ItemEntry>& all);
    static double averagePages(const std::vector<const Book*>& books);
    static const Branch* mostFilledBranch(const Collection<Branch>& branches);

    // set: уникальные значения (без повторов, по алфавиту)
    static std::set<std::string> uniqueGenres(const std::vector<const Book*>& books);
    static std::set<std::string> uniquePublishers(const std::vector<const Newspaper*>& papers);
    static std::set<std::string> uniqueTopics(const Collection<Branch>& branches);
};
