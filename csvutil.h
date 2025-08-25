#ifndef CSVUTIL_H
#define CSVUTIL_H

#include <QString>
#include <vector>

namespace CSVUtil {

// Read UTF-8 CSV
bool readCSV(const QString &filePath,
             std::vector<std::vector<QString>> &outRows);

// Write UTF-8 CSV
bool writeCSV(const QString &filePath,
              const std::vector<std::vector<QString>> &rows);

} // namespace CsvUtil

#endif // CSVUTIL_H
