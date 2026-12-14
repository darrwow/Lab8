#include "ReportWriter.h"
#include "DateTime.h"
#include "FileOpenException.h"
#include "FileIOException.h"
#include <fstream>
#include <format>
using namespace std;

namespace {
    void writeTitle(ostream& out) {
        out << "ОТЧЁТ СЕТИ БИБЛИОТЕК\n";
        out << "Дата формирования: " << currentDateTime() << "\n\n";
    }

    void writeSummary(ostream& out, const Collection<Branch>& branches) {
        int books = 0;
        int newspapers = 0;
        int magazines = 0;
        for (int i = 0; i < branches.getCount(); ++i) {
            const Branch& branch = *branches.get(i);
            books += branch.getBooks().getCount();
            newspapers += branch.getNewspapers().getCount();
            magazines += branch.getMagazines().getCount();
        }
        out << "=== СВОДКА ===\n";
        out << "Филиалов: " << branches.getCount() << "\n";
        out << "Изданий всего: " << books + newspapers + magazines
            << " (книг: " << books << ", газет: " << newspapers << ", журналов: " << magazines << ")\n";
    }

    void writeItemLine(ostream& out, int number, const LibraryItem& item) {
        out << number << ". [" << item.getType() << "] ID " << item.getId()
            << ": «" << item.getTitle() << "», " << item.getYear() << "\n";
    }

    template <typename T>
    void writeItems(ostream& out, const Collection<T>& list, int& number) {
        for (int i = 0; i < list.getCount(); ++i) {
            writeItemLine(out, number, *list.get(i));
            ++number;
        }
    }

    void writeBranch(ostream& out, const Branch& branch) {
        out << "\n=== «" << branch.getName() << "» (изданий: " << branch.getItemsCount()
            << " из " << branch.getCapacity() << ") ===\n";
        if (branch.getItemsCount() == 0) {
            out << "В филиале нет изданий.\n";
        }
        int number = 1;
        writeItems(out, branch.getBooks(), number);
        writeItems(out, branch.getNewspapers(), number);
        writeItems(out, branch.getMagazines(), number);
    }
}

void ReportWriter::write(const Collection<Branch>& branches, const string& fileName) {
    ofstream file(fileName);
    if (!file) {
        throw FileOpenException(format("не удалось открыть файл \"{}\" для записи", fileName));
    }
    writeTitle(file);
    writeSummary(file, branches);
    for (int i = 0; i < branches.getCount(); ++i) {
        writeBranch(file, *branches.get(i));
    }

    file.close();
    if (!file) {
        throw FileIOException(format("сбой при записи в файл \"{}\"", fileName));
    }
}
