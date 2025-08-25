#include "csvutil.h"
#include <QFile>
#include <QTextStream>

namespace {

// Resolve CSV
static std::vector<QString> parseCSVLine(const QString &line) {
    std::vector<QString> fields;
    QString cur;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        QChar ch = line.at(i);
        if (inQuotes) {
            if (ch == '"') {
                // Quote mark
                if (i + 1 < line.size() && line.at(i + 1) == '"') {
                    cur.append('"');
                    ++i; // Skip the second quote mark
                } else {
                    inQuotes = false;
                }
            } else {
                cur.append(ch);
            }
        } else {
            if (ch == ',') {
                fields.push_back(cur);
                cur.clear();
            } else if (ch == '"') {
                inQuotes = true;
            } else {
                cur.append(ch);
            }
        }
    }
    fields.push_back(cur);
    return fields;
}

static QString escapeCSVField(const QString &s) {
    bool needQuotes = s.contains(',') || s.contains('"') || s.contains('\n') || s.contains('\r');
    if (!needQuotes) return s;
    QString out = s;
    out.replace("\"", "\"\""); // Quote mark
    return "\"" + out + "\"";
}

} // namespace

namespace CSVUtil {

bool readCSV(const QString &filePath, std::vector<std::vector<QString>> &outRows) {
    outRows.clear();
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) return false;

    // UTF-8 (Allow BOM)
    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);

    while (!in.atEnd()) {
        QString raw = in.readLine();
        auto fields = parseCSVLine(raw);
        outRows.emplace_back(std::move(fields));
    }
    return true;
}

bool writeCSV(const QString &filePath, const std::vector<std::vector<QString>> &rows) {
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;

    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    // No write BOM; If need, un-comment the following line.
    // out << QChar(0xFEFF);

    for (const auto &row : rows) {
        QStringList escaped;
        escaped.reserve(static_cast<int>(row.size()));
        for (const auto &cell : row) {
            escaped << escapeCSVField(cell);
        }
        out << escaped.join(',') << '\n';
    }
    out.flush();
    return true;
}

} // namespace CsvUtil
