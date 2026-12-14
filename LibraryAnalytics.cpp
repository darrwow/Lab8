#include "LibraryAnalytics.h"
#include <algorithm>
#include <numeric>
using namespace std;

namespace {
    // добавляет в out указатели на все объекты коллекции
    template <typename T>
    void appendPointers(const Collection<T>& list, vector<const T*>& out) {
        for_each(list.begin(), list.end(),
            [&out](const unique_ptr<T>& item) { out.push_back(item.get()); });
    }

    // добавляет в out все объекты коллекции вместе с названием филиала
    template <typename T>
    void appendEntries(const Collection<T>& list, const string& branchName, vector<ItemEntry>& out) {
        for_each(list.begin(), list.end(),
            [&out, &branchName](const unique_ptr<T>& item) { out.push_back({ item.get(), branchName }); });
    }
}

vector<ItemEntry> LibraryAnalytics::collectAll(const Collection<Branch>& branches) {
    vector<ItemEntry> result;
    for_each(branches.begin(), branches.end(), [&result](const unique_ptr<Branch>& branch) {
        appendEntries(branch->getBooks(), branch->getName(), result);
        appendEntries(branch->getNewspapers(), branch->getName(), result);
        appendEntries(branch->getMagazines(), branch->getName(), result);
        });
    return result;
}

vector<const Book*> LibraryAnalytics::collectBooks(const Collection<Branch>& branches) {
    vector<const Book*> result;
    for_each(branches.begin(), branches.end(), [&result](const unique_ptr<Branch>& branch) {
        appendPointers(branch->getBooks(), result);
        });
    return result;
}

vector<const Newspaper*> LibraryAnalytics::collectNewspapers(const Collection<Branch>& branches) {
    vector<const Newspaper*> result;
    for_each(branches.begin(), branches.end(), [&result](const unique_ptr<Branch>& branch) {
        appendPointers(branch->getNewspapers(), result);
        });
    return result;
}

vector<ItemEntry> LibraryAnalytics::search(const vector<ItemEntry>& all, const string& typeName,
    int yearFrom, int yearTo, const string& titlePart) {
    vector<ItemEntry> result;
    // copy_if копирует только те элементы, для которых лямбда вернула true
    copy_if(all.begin(), all.end(), back_inserter(result),
        [&](const ItemEntry& entry) {
            const LibraryItem& item = *entry.item;
            bool typeOk = typeName.empty() || item.getType() == typeName;
            bool yearOk = item.getYear() >= yearFrom && item.getYear() <= yearTo;
            bool titleOk = titlePart.empty() || item.getTitle().find(titlePart) != string::npos;
            return typeOk && yearOk && titleOk;
        });
    return result;
}

vector<ItemEntry> LibraryAnalytics::sortedByYear(vector<ItemEntry> entries) {
    sort(entries.begin(), entries.end(), [](const ItemEntry& a, const ItemEntry& b) {
        if (a.item->getYear() != b.item->getYear()) return a.item->getYear() < b.item->getYear();
        return a.item->getTitle() < b.item->getTitle();   // при равных годах - по названию
        });
    return entries;
}

vector<ItemEntry> LibraryAnalytics::sortedByTitle(vector<ItemEntry> entries) {
    sort(entries.begin(), entries.end(), [](const ItemEntry& a, const ItemEntry& b) {
        return a.item->getTitle() < b.item->getTitle();
        });
    return entries;
}

const ItemEntry* LibraryAnalytics::oldest(const vector<ItemEntry>& all) {
    auto it = min_element(all.begin(), all.end(), [](const ItemEntry& a, const ItemEntry& b) {
        return a.item->getYear() < b.item->getYear();
        });
    return it == all.end() ? nullptr : &*it;
}

const ItemEntry* LibraryAnalytics::newest(const vector<ItemEntry>& all) {
    auto it = max_element(all.begin(), all.end(), [](const ItemEntry& a, const ItemEntry& b) {
        return a.item->getYear() < b.item->getYear();
        });
    return it == all.end() ? nullptr : &*it;
}

const Book* LibraryAnalytics::thickestBook(const vector<const Book*>& books) {
    auto it = max_element(books.begin(), books.end(), [](const Book* a, const Book* b) {
        return a->getPageCount() < b->getPageCount();
        });
    return it == books.end() ? nullptr : *it;
}

const Newspaper* LibraryAnalytics::biggestCirculation(const vector<const Newspaper*>& papers) {
    auto it = max_element(papers.begin(), papers.end(), [](const Newspaper* a, const Newspaper* b) {
        return a->getCirculation() < b->getCirculation();
        });
    return it == papers.end() ? nullptr : *it;
}

int LibraryAnalytics::countUpToYear(const vector<ItemEntry>& all, int year) {
    return static_cast<int>(count_if(all.begin(), all.end(), [year](const ItemEntry& entry) {
        return entry.item->getYear() <= year;
        }));
}

int LibraryAnalytics::countLongBooks(const vector<const Book*>& books, int pages) {
    return static_cast<int>(count_if(books.begin(), books.end(), [pages](const Book* book) {
        return book->getPageCount() > pages;
        }));
}

map<string, int> LibraryAnalytics::groupByType(const vector<ItemEntry>& all) {
    map<string, int> groups;
    // для нового ключа map сам создаёт значение 0, поэтому достаточно ++
    for_each(all.begin(), all.end(), [&groups](const ItemEntry& entry) {
        ++groups[entry.item->getType()];
        });
    return groups;
}

map<string, int> LibraryAnalytics::groupByGenre(const vector<const Book*>& books) {
    map<string, int> groups;
    for_each(books.begin(), books.end(), [&groups](const Book* book) {
        ++groups[book->getGenre()];
        });
    return groups;
}

map<int, int> LibraryAnalytics::groupByDecade(const vector<ItemEntry>& all) {
    map<int, int> groups;
    for_each(all.begin(), all.end(), [&groups](const ItemEntry& entry) {
        int decade = entry.item->getYear() / 10 * 10;   // 1987 -> 1980
        ++groups[decade];
        });
    return groups;
}

double LibraryAnalytics::averageYear(const vector<ItemEntry>& all) {
    if (all.empty()) return 0;
    // accumulate складывает значения; лямбда говорит, что именно прибавлять
    double sum = accumulate(all.begin(), all.end(), 0.0, [](double total, const ItemEntry& entry) {
        return total + entry.item->getYear();
        });
    return sum / all.size();
}

double LibraryAnalytics::averagePages(const vector<const Book*>& books) {
    if (books.empty()) return 0;
    double sum = accumulate(books.begin(), books.end(), 0.0, [](double total, const Book* book) {
        return total + book->getPageCount();
        });
    return sum / books.size();
}

const Branch* LibraryAnalytics::mostFilledBranch(const Collection<Branch>& branches) {
    auto it = max_element(branches.begin(), branches.end(),
        [](const unique_ptr<Branch>& a, const unique_ptr<Branch>& b) {
            return a->getItemsCount() < b->getItemsCount();
        });
    return it == branches.end() ? nullptr : it->get();
}

set<string> LibraryAnalytics::uniqueGenres(const vector<const Book*>& books) {
    set<string> genres;
    for_each(books.begin(), books.end(), [&genres](const Book* book) {
        genres.insert(book->getGenre());   // повтор set просто игнорирует
        });
    return genres;
}

set<string> LibraryAnalytics::uniquePublishers(const vector<const Newspaper*>& papers) {
    set<string> publishers;
    for_each(papers.begin(), papers.end(), [&publishers](const Newspaper* paper) {
        publishers.insert(paper->getPublisher());
        });
    return publishers;
}

set<string> LibraryAnalytics::uniqueTopics(const Collection<Branch>& branches) {
    set<string> topics;
    for_each(branches.begin(), branches.end(), [&topics](const unique_ptr<Branch>& branch) {
        const Collection<Magazine>& magazines = branch->getMagazines();
        for_each(magazines.begin(), magazines.end(), [&topics](const unique_ptr<Magazine>& magazine) {
            topics.insert(magazine->getTopic());
            });
        });
    return topics;
}
