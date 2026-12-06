#include "Core/Csv/CsvFile.h"

#include <fstream>

namespace KujataEngine {

/// <summary>
/// 1行をセルに分ける。"で囲んだセルの中のコンマは区切りにせず、""は"1文字にする。
/// </summary>
static std::vector<std::string> SplitCsvLine(const std::string& line) {
	std::vector<std::string> cells(1);
	bool isQuoted = false;
	for (size_t i = 0; i < line.size(); i++) {
		const char c = line[i];
		if (c == '"') {
			if (isQuoted && i + 1 < line.size() && line[i + 1] == '"') {
				cells.back() += '"';
				i++;
			} else {
				isQuoted = !isQuoted;
			}
		} else if (c == ',' && !isQuoted) {
			cells.emplace_back();
		} else {
			cells.back() += c;
		}
	}
	return cells;
}

bool LoadCsvFile(const std::filesystem::path& filePath, std::vector<std::vector<std::string>>* rows, std::string* errorMessage) {
	std::ifstream stream(filePath, std::ios::binary);
	if (!stream) {
		*errorMessage = "ファイルを開けません。";
		return false;
	}

	rows->clear();
	std::string line;
	while (std::getline(stream, line)) {
		if (rows->empty() && line.starts_with("\xEF\xBB\xBF")) {
			line.erase(0, 3);
		}
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		rows->push_back(SplitCsvLine(line));
	}
	return true;
}

} // namespace KujataEngine
