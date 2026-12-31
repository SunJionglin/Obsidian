// 读者证办理管理系统（单文件版）
// 编译：g++ -std=c++17 -O2 -static 读者证办理管理系统.cpp -o reader_pass.exe
// 默认读取程序当前目录下 data 子目录中的三个 UTF-8 文本文件。

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace readerpass {
// 读者表里实际保存的状态；是否过期不写入文件，而是按业务日期计算。
enum class CardStatus { Normal = 0, Lost = 1, Cancelled = 2 };

// 办证记录表中的业务类型。
enum class BusinessType { Issue = 0, Lost = 1, Restore = 2, Cancel = 3 };

// 界面上显示的最终状态，比文件里多一个推算出来的“已过期”。
enum class EffectiveStatus { Normal = 0, Expired = 1, Lost = 2, Cancelled = 3 };

struct Department {
    std::string id;    // 院系号（主键）
    std::string name;  // 院系名
};

struct Reader {
    std::string cardNo;      // 证号（主键）
    std::string name;        // 姓名
    std::string deptId;      // 院系号（外键，指向院系表）
    std::string issueDate;   // 办证日期，YYYY-MM-DD
    std::string validUntil;  // 有效期截止日，YYYY-MM-DD，当天仍然有效
    CardStatus status;       // 保存的状态
};

struct Record {
    std::string recordNo;    // 记录号（主键）
    std::string cardNo;      // 证号（外键，指向读者表）
    BusinessType type;       // 业务类型
    std::string date;        // 业务日期，YYYY-MM-DD
    std::string operatorName;// 经办人
};

struct DepartmentCount {
    std::string deptId;
    std::string deptName;
    int activeCount;         // 状态正常且未过期的持证人数
};

std::string trim(const std::string& text);
std::string toText(CardStatus status);
std::string toText(BusinessType type);
std::string toText(EffectiveStatus status);
bool parseCardStatus(const std::string& text, CardStatus& out);
bool parseBusinessType(const std::string& text, BusinessType& out);

// 日期函数只接受规范的 YYYY-MM-DD，避免 2026-2-3 这类格式混进数据文件。
bool isValidDate(const std::string& text);
std::string currentDate();
std::string addYears(const std::string& date, int years);

class LibrarySystem {
public:
    LibrarySystem() = default;

    // 三个文本文件全部读成功并校验通过后，才替换内存中的数据。
    bool loadFrom(const std::string& dataDir, std::string& message);
    bool saveTo(const std::string& dataDir, std::string& message);

    const std::vector<Department>& departments() const { return departments_; }
    const std::vector<Reader>& readers() const { return readers_; }
    const std::vector<Record>& records() const { return records_; }

    const Department* findDepartment(const std::string& id) const;
    const Reader* findReader(const std::string& cardNo) const;
    const Record* findRecord(const std::string& recordNo) const;

    // ---------- 院系表：增、删、改、查 ----------
    bool addDepartment(const std::string& id, const std::string& name, std::string& message);
    bool updateDepartment(const std::string& id, const std::string& newName, std::string& message);
    bool deleteDepartment(const std::string& id, std::string& message);
    std::vector<Department> searchDepartments(const std::string& keyword) const;

    // ---------- 读者表：基础维护；新增由办证完成，状态由业务操作改变 ----------
    bool addReader(const Reader& reader, std::string& message);
    bool updateReader(const std::string& cardNo, const std::string& newName,
                      const std::string& newDeptId, const std::string& newIssueDate,
                      const std::string& newValidUntil, std::string& message);
    bool deleteReader(const std::string& cardNo, std::string& message);
    std::vector<Reader> searchReaders(const std::string& keyword) const;

    // ---------- 办证记录表：增、删、改、查 ----------
    // 记录维护是更正历史数据，不改变读者表当前的证件状态。
    bool addRecord(const std::string& recordNo, const std::string& cardNo,
                   BusinessType type, const std::string& date,
                   const std::string& operatorName, std::string& message);
    bool updateRecord(const std::string& recordNo, const std::string& newCardNo,
                      BusinessType newType, const std::string& newDate,
                      const std::string& newOperator, std::string& message);
    bool deleteRecord(const std::string& recordNo, std::string& message);
    std::vector<Record> searchRecords(const std::string& keyword) const;

    // ---------- 证件业务 ----------
    bool issueCard(const std::string& cardNo, const std::string& name,
                   const std::string& deptId, int validYears,
                   const std::string& today, const std::string& operatorName,
                   std::string& outRecordNo, std::string& message);
    bool reportLost(const std::string& cardNo, const std::string& today,
                    const std::string& operatorName,
                    std::string& outRecordNo, std::string& message);
    bool restoreCard(const std::string& cardNo, const std::string& today,
                     const std::string& operatorName,
                     std::string& outRecordNo, std::string& message);
    bool cancelCard(const std::string& cardNo, const std::string& today,
                    const std::string& operatorName,
                    std::string& outRecordNo, std::string& message);

    // ---------- 有效期与统计 ----------
    static bool isExpired(const Reader& reader, const std::string& today);
    static EffectiveStatus effectiveStatus(const Reader& reader, const std::string& today);
    std::vector<Reader> readersByStatus(EffectiveStatus status, const std::string& today) const;
    // 每个院系都参与统计，没有有效证时人数为 0。
    std::vector<DepartmentCount> countActiveByDepartment(const std::string& today) const;
    std::string nextRecordNo(const std::string& today) const;

private:
    std::vector<Department> departments_;
    std::vector<Reader> readers_;
    std::vector<Record> records_;
};

namespace {

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

bool isLeapYear(int year) {
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

int daysInMonth(int year, int month) {
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month];
}

bool parseDate(const std::string& text, Date& out) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    Date d;
    d.year = std::stoi(text.substr(0, 4));
    d.month = std::stoi(text.substr(5, 2));
    d.day = std::stoi(text.substr(8, 2));
    if (d.year < 1900 || d.year > 2200 || d.month < 1 || d.month > 12) {
        return false;
    }
    if (d.day < 1 || d.day > daysInMonth(d.year, d.month)) {
        return false;
    }
    out = d;
    return true;
}

std::string formatDate(const Date& d) {
    std::string year = std::to_string(d.year);
    std::string month = (d.month < 10 ? "0" : "") + std::to_string(d.month);
    std::string day = (d.day < 10 ? "0" : "") + std::to_string(d.day);
    return year + "-" + month + "-" + day;
}

bool dateLess(const Date& a, const Date& b) {
    if (a.year != b.year) {
        return a.year < b.year;
    }
    if (a.month != b.month) {
        return a.month < b.month;
    }
    return a.day < b.day;
}

// 所有字段都以 | 分列，因此文本里不能出现分隔符、换行或控制字符。
bool hasForbiddenChar(const std::string& text) {
    for (unsigned char ch : text) {
        if (ch == '|' || ch == '\r' || ch == '\n' || ch == '\t' || ch < 32) {
            return true;
        }
    }
    return false;
}

bool validIdentifier(const std::string& text) {
    if (text.empty() || text.size() > 20) {
        return false;
    }
    for (unsigned char ch : text) {
        if (!(std::isalnum(ch) || ch == '_' || ch == '-')) {
            return false;
        }
    }
    return true;
}

bool validDisplayText(const std::string& text, std::size_t maxBytes) {
    if (text.empty() || text.size() > maxBytes || hasForbiddenChar(text)) {
        return false;
    }
    // 全部是空格的字段也不允许。
    return !trim(text).empty();
}

bool isValidCardStatus(CardStatus status) {
    return status == CardStatus::Normal || status == CardStatus::Lost ||
           status == CardStatus::Cancelled;
}

bool isValidBusinessType(BusinessType type) {
    return type == BusinessType::Issue || type == BusinessType::Lost ||
           type == BusinessType::Restore || type == BusinessType::Cancel;
}

std::vector<std::string> splitByPipe(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    std::istringstream input(line);
    while (std::getline(input, field, '|')) {
        fields.push_back(trim(field));
    }
    // 输入以 | 结尾时，最后一个空字段不会被 getline 读到，这里补回来。
    if (!line.empty() && line.back() == '|') {
        fields.push_back("");
    }
    return fields;
}

std::string lowerAscii(std::string text) {
    for (char& ch : text) {
        unsigned char uch = static_cast<unsigned char>(ch);
        if (uch >= 'A' && uch <= 'Z') {
            ch = static_cast<char>(uch - 'A' + 'a');
        }
    }
    return text;
}

bool containsKeyword(const std::string& value, const std::string& keywordLower) {
    if (keywordLower.empty()) {
        return true;
    }
    return lowerAscii(value).find(keywordLower) != std::string::npos;
}

// 读入一个文本表，跳过空行和以 # 开头的说明行，同时保留原始行号。
bool readTableLines(const std::filesystem::path& path, const std::string& tableName,
                    std::vector<std::pair<int, std::vector<std::string>>>& rows,
                    std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        error = "无法打开" + tableName + "数据文件：" + path.string();
        return false;
    }
    std::string line;
    int lineNo = 0;
    while (std::getline(input, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::string trimmedLine = trim(line);
        if (trimmedLine.empty() || trimmedLine[0] == '#') {
            continue;
        }
        rows.push_back({lineNo, splitByPipe(line)});
    }
    if (input.bad()) {
        error = "读取" + tableName + "数据文件时发生错误：" + path.string();
        return false;
    }
    return true;
}

bool writeTable(const std::filesystem::path& path, const std::string& header,
                const std::vector<std::string>& rows, std::string& error) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        error = "无法写入数据文件：" + path.string();
        return false;
    }
    output << "# " << header << "\n";
    for (const std::string& row : rows) {
        output << row << "\n";
    }
    output.flush();
    if (!output.good()) {
        error = "写入数据文件时发生错误：" + path.string();
        return false;
    }
    return true;
}

std::string makeRecordNo(const std::string& today, int sequence) {
    std::string compact;
    for (char ch : today) {
        if (ch != '-') {
            compact += ch;
        }
    }
    std::string seq = std::to_string(sequence);
    while (seq.size() < 3) {
        seq = "0" + seq;
    }
    return "J" + compact + seq;
}

}  // namespace

std::string trim(const std::string& text) {
    const std::string spaces = " \t\r\n";
    std::size_t begin = text.find_first_not_of(spaces);
    if (begin == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(spaces);
    return text.substr(begin, end - begin + 1);
}

std::string toText(CardStatus status) {
    switch (status) {
        case CardStatus::Normal: return "正常";
        case CardStatus::Lost: return "挂失";
        case CardStatus::Cancelled: return "注销";
    }
    return "未知";
}

std::string toText(BusinessType type) {
    switch (type) {
        case BusinessType::Issue: return "办证";
        case BusinessType::Lost: return "挂失";
        case BusinessType::Restore: return "解挂";
        case BusinessType::Cancel: return "注销";
    }
    return "未知";
}

std::string toText(EffectiveStatus status) {
    switch (status) {
        case EffectiveStatus::Normal: return "正常";
        case EffectiveStatus::Expired: return "已过期";
        case EffectiveStatus::Lost: return "挂失";
        case EffectiveStatus::Cancelled: return "注销";
    }
    return "未知";
}

bool parseCardStatus(const std::string& text, CardStatus& out) {
    std::string value = trim(text);
    if (value == "正常") {
        out = CardStatus::Normal;
    } else if (value == "挂失") {
        out = CardStatus::Lost;
    } else if (value == "注销") {
        out = CardStatus::Cancelled;
    } else {
        return false;
    }
    return true;
}

bool parseBusinessType(const std::string& text, BusinessType& out) {
    std::string value = trim(text);
    if (value == "办证") {
        out = BusinessType::Issue;
    } else if (value == "挂失") {
        out = BusinessType::Lost;
    } else if (value == "解挂") {
        out = BusinessType::Restore;
    } else if (value == "注销") {
        out = BusinessType::Cancel;
    } else {
        return false;
    }
    return true;
}

bool isValidDate(const std::string& text) {
    Date ignored;
    return parseDate(text, ignored);
}

std::string currentDate() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _MSC_VER
    localtime_s(&local, &now);
#else
    std::tm* ptr = std::localtime(&now);
    if (ptr != nullptr) {
        local = *ptr;
    }
#endif
    Date today;
    today.year = local.tm_year + 1900;
    today.month = local.tm_mon + 1;
    today.day = local.tm_mday;
    return formatDate(today);
}

std::string addYears(const std::string& date, int years) {
    Date d;
    if (!parseDate(date, d)) {
        return "";
    }
    d.year += years;
    if (d.month == 2 && d.day == 29 && !isLeapYear(d.year)) {
        d.day = 28;
    }
    if (d.year < 1900 || d.year > 2200) {
        return "";
    }
    return formatDate(d);
}

const Department* LibrarySystem::findDepartment(const std::string& id) const {
    for (const Department& dept : departments_) {
        if (dept.id == id) {
            return &dept;
        }
    }
    return nullptr;
}

const Reader* LibrarySystem::findReader(const std::string& cardNo) const {
    for (const Reader& reader : readers_) {
        if (reader.cardNo == cardNo) {
            return &reader;
        }
    }
    return nullptr;
}

const Record* LibrarySystem::findRecord(const std::string& recordNo) const {
    for (const Record& record : records_) {
        if (record.recordNo == recordNo) {
            return &record;
        }
    }
    return nullptr;
}

bool LibrarySystem::loadFrom(const std::string& dataDir, std::string& message) {
    std::filesystem::path dir(dataDir);
    std::vector<std::pair<int, std::vector<std::string>>> depRows;
    std::vector<std::pair<int, std::vector<std::string>>> readerRows;
    std::vector<std::pair<int, std::vector<std::string>>> recordRows;
    std::string error;
    if (!readTableLines(dir / "departments.txt", "院系表", depRows, error) ||
        !readTableLines(dir / "readers.txt", "读者表", readerRows, error) ||
        !readTableLines(dir / "records.txt", "办证记录表", recordRows, error)) {
        message = "加载失败：" + error;
        return false;
    }

    // 先在临时对象中完成解析和引用检查，避免读到一半把原数据弄乱。
    LibrarySystem temp;
    for (const auto& item : depRows) {
        const std::vector<std::string>& f = item.second;
        if (f.size() != 2) {
            message = "加载失败：院系表第" + std::to_string(item.first) + "行应有2个字段。";
            return false;
        }
        std::string subMessage;
        if (!temp.addDepartment(f[0], f[1], subMessage)) {
            message = "加载失败：院系表第" + std::to_string(item.first) + "行：" + subMessage;
            return false;
        }
    }
    for (const auto& item : readerRows) {
        const std::vector<std::string>& f = item.second;
        if (f.size() != 6) {
            message = "加载失败：读者表第" + std::to_string(item.first) + "行应有6个字段。";
            return false;
        }
        Reader reader;
        reader.cardNo = f[0];
        reader.name = f[1];
        reader.deptId = f[2];
        reader.issueDate = f[3];
        reader.validUntil = f[4];
        if (!parseCardStatus(f[5], reader.status)) {
            message = "加载失败：读者表第" + std::to_string(item.first) + "行的状态无效。";
            return false;
        }
        std::string subMessage;
        if (!temp.addReader(reader, subMessage)) {
            message = "加载失败：读者表第" + std::to_string(item.first) + "行：" + subMessage;
            return false;
        }
    }
    for (const auto& item : recordRows) {
        const std::vector<std::string>& f = item.second;
        if (f.size() != 5) {
            message = "加载失败：办证记录表第" + std::to_string(item.first) + "行应有5个字段。";
            return false;
        }
        BusinessType type;
        if (!parseBusinessType(f[2], type)) {
            message = "加载失败：办证记录表第" + std::to_string(item.first) + "行的业务类型无效。";
            return false;
        }
        std::string subMessage;
        if (!temp.addRecord(f[0], f[1], type, f[3], f[4], subMessage)) {
            message = "加载失败：办证记录表第" + std::to_string(item.first) + "行：" + subMessage;
            return false;
        }
    }
    *this = temp;
    message = "加载成功：院系 " + std::to_string(departments_.size()) + " 个，读者 " +
              std::to_string(readers_.size()) + " 人，办证记录 " +
              std::to_string(records_.size()) + " 条。";
    return true;
}

bool LibrarySystem::saveTo(const std::string& dataDir, std::string& message) {
    std::filesystem::path dir(dataDir);
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec) {
        message = "保存失败：无法创建数据目录 " + dir.string() + "（" + ec.message() + "）。";
        return false;
    }
    std::vector<std::string> depLines;
    for (const Department& dept : departments_) {
        depLines.push_back(dept.id + "|" + dept.name);
    }
    std::vector<std::string> readerLines;
    for (const Reader& reader : readers_) {
        readerLines.push_back(reader.cardNo + "|" + reader.name + "|" + reader.deptId + "|" +
                              reader.issueDate + "|" + reader.validUntil + "|" + toText(reader.status));
    }
    std::vector<std::string> recordLines;
    for (const Record& record : records_) {
        recordLines.push_back(record.recordNo + "|" + record.cardNo + "|" + toText(record.type) + "|" +
                              record.date + "|" + record.operatorName);
    }
    std::string error;
    if (!writeTable(dir / "departments.txt", "院系号|院系名", depLines, error) ||
        !writeTable(dir / "readers.txt", "证号|姓名|院系号|办证日期|有效期至|状态", readerLines, error) ||
        !writeTable(dir / "records.txt", "记录号|证号|业务类型|日期|经办人", recordLines, error)) {
        message = "保存失败：" + error;
        return false;
    }
    message = "保存成功：已写入院系表、读者表和办证记录表。";
    return true;
}

bool LibrarySystem::addDepartment(const std::string& id, const std::string& name, std::string& message) {
    std::string newId = trim(id);
    std::string newName = trim(name);
    if (!validIdentifier(newId)) {
        message = "新增失败：院系号须为1-20位字母、数字、下划线或短横线。";
        return false;
    }
    if (!validDisplayText(newName, 60)) {
        message = "新增失败：院系名不能为空，不能含竖线或制表符，且不能过长。";
        return false;
    }
    if (findDepartment(newId) != nullptr) {
        message = "新增失败：院系号 " + newId + " 已存在。";
        return false;
    }
    departments_.push_back({newId, newName});
    message = "院系新增成功：" + newId + " " + newName + "。";
    return true;
}

bool LibrarySystem::updateDepartment(const std::string& id, const std::string& newName, std::string& message) {
    std::string target = trim(id);
    std::string name = trim(newName);
    if (!validDisplayText(name, 60)) {
        message = "修改失败：院系名不能为空，不能含竖线或制表符，且不能过长。";
        return false;
    }
    for (Department& dept : departments_) {
        if (dept.id == target) {
            dept.name = name;
            message = "院系修改成功：" + target + " 已改为“" + name + "”。";
            return true;
        }
    }
    message = "修改失败：未找到院系号 " + target + "。";
    return false;
}

bool LibrarySystem::deleteDepartment(const std::string& id, std::string& message) {
    std::string target = trim(id);
    for (std::size_t i = 0; i < departments_.size(); ++i) {
        if (departments_[i].id != target) {
            continue;
        }
        for (const Reader& reader : readers_) {
            if (reader.deptId == target) {
                message = "删除失败：院系 " + target + " 下还有读者，不能直接删除。";
                return false;
            }
        }
        std::string name = departments_[i].name;
        departments_.erase(departments_.begin() + static_cast<std::ptrdiff_t>(i));
        message = "院系删除成功：" + target + " " + name + "。";
        return true;
    }
    message = "删除失败：未找到院系号 " + target + "。";
    return false;
}

std::vector<Department> LibrarySystem::searchDepartments(const std::string& keyword) const {
    std::string key = lowerAscii(trim(keyword));
    std::vector<Department> result;
    for (const Department& dept : departments_) {
        if (containsKeyword(dept.id, key) || containsKeyword(dept.name, key)) {
            result.push_back(dept);
        }
    }
    return result;
}

bool LibrarySystem::addReader(const Reader& reader, std::string& message) {
    Reader r = reader;
    r.cardNo = trim(r.cardNo);
    r.name = trim(r.name);
    r.deptId = trim(r.deptId);
    r.issueDate = trim(r.issueDate);
    r.validUntil = trim(r.validUntil);
    if (!validIdentifier(r.cardNo)) {
        message = "证号须为1-20位字母、数字、下划线或短横线。";
        return false;
    }
    if (findReader(r.cardNo) != nullptr) {
        message = "证号 " + r.cardNo + " 已存在。";
        return false;
    }
    if (!validDisplayText(r.name, 60)) {
        message = "姓名不能为空，且不能含竖线、制表符等特殊字符。";
        return false;
    }
    if (findDepartment(r.deptId) == nullptr) {
        message = "院系号 " + r.deptId + " 不存在。";
        return false;
    }
    if (!isValidDate(r.issueDate)) {
        message = "办证日期无效，应为 YYYY-MM-DD。";
        return false;
    }
    if (!isValidDate(r.validUntil)) {
        message = "有效期截止日无效，应为 YYYY-MM-DD。";
        return false;
    }
    if (r.validUntil < r.issueDate) {
        message = "有效期截止日不能早于办证日期。";
        return false;
    }
    if (!isValidCardStatus(r.status)) {
        message = "读者状态无效。";
        return false;
    }
    readers_.push_back(r);
    return true;
}

bool LibrarySystem::updateReader(const std::string& cardNo, const std::string& newName,
                                 const std::string& newDeptId, const std::string& newIssueDate,
                                 const std::string& newValidUntil, std::string& message) {
    std::string target = trim(cardNo);
    std::string name = trim(newName);
    std::string deptId = trim(newDeptId);
    std::string issueDate = trim(newIssueDate);
    std::string validUntil = trim(newValidUntil);
    for (Reader& reader : readers_) {
        if (reader.cardNo != target) {
            continue;
        }
        if (!validDisplayText(name, 60)) {
            message = "修改失败：姓名不能为空，且不能含特殊字符。";
            return false;
        }
        if (findDepartment(deptId) == nullptr) {
            message = "修改失败：院系号 " + deptId + " 不存在。";
            return false;
        }
        if (!isValidDate(issueDate) || !isValidDate(validUntil)) {
            message = "修改失败：日期必须符合 YYYY-MM-DD 且为有效日期。";
            return false;
        }
        if (validUntil < issueDate) {
            message = "修改失败：有效期截止日不能早于办证日期。";
            return false;
        }
        reader.name = name;
        reader.deptId = deptId;
        reader.issueDate = issueDate;
        reader.validUntil = validUntil;
        message = "读者信息修改成功：证号 " + target + "（当前状态仍为" + toText(reader.status) + "）。";
        return true;
    }
    message = "修改失败：未找到证号 " + target + "。";
    return false;
}

bool LibrarySystem::deleteReader(const std::string& cardNo, std::string& message) {
    std::string target = trim(cardNo);
    for (std::size_t i = 0; i < readers_.size(); ++i) {
        if (readers_[i].cardNo != target) {
            continue;
        }
        for (const Record& record : records_) {
            if (record.cardNo == target) {
                message = "删除失败：读者 " + target + " 还有办证记录，请先处理相关记录。";
                return false;
            }
        }
        std::string name = readers_[i].name;
        readers_.erase(readers_.begin() + static_cast<std::ptrdiff_t>(i));
        message = "读者删除成功：" + target + " " + name + "。";
        return true;
    }
    message = "删除失败：未找到证号 " + target + "。";
    return false;
}

std::vector<Reader> LibrarySystem::searchReaders(const std::string& keyword) const {
    std::string key = lowerAscii(trim(keyword));
    std::vector<Reader> result;
    for (const Reader& reader : readers_) {
        const Department* dept = findDepartment(reader.deptId);
        std::string deptName = dept ? dept->name : "";
        if (containsKeyword(reader.cardNo, key) || containsKeyword(reader.name, key) ||
            containsKeyword(reader.deptId, key) || containsKeyword(deptName, key)) {
            result.push_back(reader);
        }
    }
    return result;
}

bool LibrarySystem::addRecord(const std::string& recordNo, const std::string& cardNo,
                              BusinessType type, const std::string& date,
                              const std::string& operatorName, std::string& message) {
    std::string no = trim(recordNo);
    std::string card = trim(cardNo);
    std::string bizDate = trim(date);
    std::string handler = trim(operatorName);
    if (!validIdentifier(no)) {
        message = "记录号须为1-20位字母、数字、下划线或短横线。";
        return false;
    }
    if (findRecord(no) != nullptr) {
        message = "记录号 " + no + " 已存在。";
        return false;
    }
    if (findReader(card) == nullptr) {
        message = "证号 " + card + " 不存在，不能添加办证记录。";
        return false;
    }
    if (!isValidBusinessType(type)) {
        message = "业务类型无效，只能是办证、挂失、解挂或注销。";
        return false;
    }
    if (!isValidDate(bizDate)) {
        message = "业务日期无效，应为 YYYY-MM-DD。";
        return false;
    }
    if (!validDisplayText(handler, 60)) {
        message = "经办人不能为空，且不能含竖线、制表符等特殊字符。";
        return false;
    }
    records_.push_back({no, card, type, bizDate, handler});
    return true;
}

bool LibrarySystem::updateRecord(const std::string& recordNo, const std::string& newCardNo,
                                 BusinessType newType, const std::string& newDate,
                                 const std::string& newOperator, std::string& message) {
    std::string target = trim(recordNo);
    std::string card = trim(newCardNo);
    std::string bizDate = trim(newDate);
    std::string handler = trim(newOperator);
    for (Record& record : records_) {
        if (record.recordNo != target) {
            continue;
        }
        if (findReader(card) == nullptr) {
            message = "修改失败：证号 " + card + " 不存在。";
            return false;
        }
        if (!isValidBusinessType(newType)) {
            message = "修改失败：业务类型无效。";
            return false;
        }
        if (!isValidDate(bizDate)) {
            message = "修改失败：业务日期无效，应为 YYYY-MM-DD。";
            return false;
        }
        if (!validDisplayText(handler, 60)) {
            message = "修改失败：经办人不能为空，且不能含特殊字符。";
            return false;
        }
        record.cardNo = card;
        record.type = newType;
        record.date = bizDate;
        record.operatorName = handler;
        message = "办证记录修改成功：" + target + "（这里的修改只更正记录表，不改变读者当前状态）。";
        return true;
    }
    message = "修改失败：未找到记录号 " + target + "。";
    return false;
}

bool LibrarySystem::deleteRecord(const std::string& recordNo, std::string& message) {
    std::string target = trim(recordNo);
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].recordNo == target) {
            records_.erase(records_.begin() + static_cast<std::ptrdiff_t>(i));
            message = "办证记录删除成功：" + target + "（只删除记录表内容，不改变读者当前状态）。";
            return true;
        }
    }
    message = "删除失败：未找到记录号 " + target + "。";
    return false;
}

std::vector<Record> LibrarySystem::searchRecords(const std::string& keyword) const {
    std::string key = lowerAscii(trim(keyword));
    std::vector<Record> result;
    for (const Record& record : records_) {
        if (containsKeyword(record.recordNo, key) || containsKeyword(record.cardNo, key) ||
            containsKeyword(toText(record.type), key) || containsKeyword(record.operatorName, key) ||
            containsKeyword(record.date, key)) {
            result.push_back(record);
        }
    }
    return result;
}

std::string LibrarySystem::nextRecordNo(const std::string& today) const {
    Date date;
    if (!parseDate(today, date)) {
        return "";
    }
    std::string compact;
    for (char ch : today) {
        if (ch != '-') {
            compact += ch;
        }
    }
    std::string prefix = "J" + compact;
    for (int sequence = 1; sequence <= 9999; ++sequence) {
        std::string candidate = makeRecordNo(today, sequence);
        bool used = false;
        for (const Record& record : records_) {
            if (record.recordNo == candidate) {
                used = true;
                break;
            }
        }
        if (!used) {
            return candidate;
        }
    }
    return "";
}

bool LibrarySystem::isExpired(const Reader& reader, const std::string& today) {
    Date untilDate;
    Date todayDate;
    if (!parseDate(reader.validUntil, untilDate) || !parseDate(today, todayDate)) {
        return false;
    }
    return dateLess(untilDate, todayDate);
}

EffectiveStatus LibrarySystem::effectiveStatus(const Reader& reader, const std::string& today) {
    if (reader.status == CardStatus::Cancelled) {
        return EffectiveStatus::Cancelled;
    }
    if (reader.status == CardStatus::Lost) {
        return EffectiveStatus::Lost;
    }
    if (isExpired(reader, today)) {
        return EffectiveStatus::Expired;
    }
    return EffectiveStatus::Normal;
}

bool LibrarySystem::issueCard(const std::string& cardNo, const std::string& name,
                              const std::string& deptId, int validYears,
                              const std::string& today, const std::string& operatorName,
                              std::string& outRecordNo, std::string& message) {
    outRecordNo.clear();
    std::string card = trim(cardNo);
    std::string readerName = trim(name);
    std::string dept = trim(deptId);
    std::string bizDate = trim(today);
    std::string handler = trim(operatorName);
    if (!isValidDate(bizDate)) {
        message = "办证失败：业务日期无效，应为 YYYY-MM-DD。";
        return false;
    }
    if (validYears < 1 || validYears > 10) {
        message = "办证失败：有效期年限须为1到10年的整数。";
        return false;
    }
    if (!validDisplayText(handler, 60)) {
        message = "办证失败：经办人不能为空。";
        return false;
    }
    std::string recordNo = nextRecordNo(bizDate);
    if (recordNo.empty()) {
        message = "办证失败：当天记录号已用完，或业务日期无效。";
        return false;
    }
    std::string validUntil = addYears(bizDate, validYears);
    Reader reader{card, readerName, dept, bizDate, validUntil, CardStatus::Normal};
    std::string reason;
    if (!addReader(reader, reason)) {
        message = "办证失败：" + reason;
        return false;
    }
    if (!addRecord(recordNo, card, BusinessType::Issue, bizDate, handler, reason)) {
        readers_.pop_back();  // 记录没写成功，就把刚加入的读者也撤回。
        message = "办证失败：" + reason;
        return false;
    }
    outRecordNo = recordNo;
    message = "办证成功：证号 " + card + "，有效期至 " + validUntil + "，记录号 " + recordNo + "。";
    return true;
}

bool LibrarySystem::reportLost(const std::string& cardNo, const std::string& today,
                               const std::string& operatorName,
                               std::string& outRecordNo, std::string& message) {
    outRecordNo.clear();
    std::string card = trim(cardNo);
    std::string bizDate = trim(today);
    std::string handler = trim(operatorName);
    if (!isValidDate(bizDate)) {
        message = "挂失失败：业务日期无效。";
        return false;
    }
    if (!validDisplayText(handler, 60)) {
        message = "挂失失败：经办人不能为空。";
        return false;
    }
    const Reader* reader = findReader(card);
    if (reader == nullptr) {
        message = "挂失失败：未找到证号 " + card + "。";
        return false;
    }
    if (reader->status == CardStatus::Cancelled) {
        message = "挂失失败：该证已经注销。";
        return false;
    }
    if (reader->status == CardStatus::Lost) {
        message = "挂失失败：该证已经处于挂失状态，不用重复办理。";
        return false;
    }
    if (isExpired(*reader, bizDate)) {
        message = "挂失失败：该证已过有效期（有效期至 " + reader->validUntil + "）。";
        return false;
    }
    std::string recordNo = nextRecordNo(bizDate);
    if (recordNo.empty()) {
        message = "挂失失败：当天记录号已用完。";
        return false;
    }
    std::string reason;
    if (!addRecord(recordNo, card, BusinessType::Lost, bizDate, handler, reason)) {
        message = "挂失失败：" + reason;
        return false;
    }
    for (Reader& item : readers_) {
        if (item.cardNo == card) {
            item.status = CardStatus::Lost;
            break;
        }
    }
    outRecordNo = recordNo;
    message = "挂失成功：证号 " + card + " 当前状态为挂失，记录号 " + recordNo + "。";
    return true;
}

bool LibrarySystem::restoreCard(const std::string& cardNo, const std::string& today,
                                const std::string& operatorName,
                                std::string& outRecordNo, std::string& message) {
    outRecordNo.clear();
    std::string card = trim(cardNo);
    std::string bizDate = trim(today);
    std::string handler = trim(operatorName);
    if (!isValidDate(bizDate)) {
        message = "解挂失败：业务日期无效。";
        return false;
    }
    if (!validDisplayText(handler, 60)) {
        message = "解挂失败：经办人不能为空。";
        return false;
    }
    const Reader* reader = findReader(card);
    if (reader == nullptr) {
        message = "解挂失败：未找到证号 " + card + "。";
        return false;
    }
    if (reader->status == CardStatus::Cancelled) {
        message = "解挂失败：该证已经注销，不能解挂。";
        return false;
    }
    if (reader->status != CardStatus::Lost) {
        message = "解挂失败：该证当前不是挂失状态。";
        return false;
    }
    std::string recordNo = nextRecordNo(bizDate);
    if (recordNo.empty()) {
        message = "解挂失败：当天记录号已用完。";
        return false;
    }
    std::string reason;
    if (!addRecord(recordNo, card, BusinessType::Restore, bizDate, handler, reason)) {
        message = "解挂失败：" + reason;
        return false;
    }
    for (Reader& item : readers_) {
        if (item.cardNo == card) {
            item.status = CardStatus::Normal;
            break;
        }
    }
    outRecordNo = recordNo;
    if (isExpired(*reader, bizDate)) {
        message = "解挂成功：证号 " + card + " 已恢复为正常状态，但证件已超过有效期，不能作为有效证使用。记录号 " + recordNo + "。";
    } else {
        message = "解挂成功：证号 " + card + " 已恢复正常，记录号 " + recordNo + "。";
    }
    return true;
}

bool LibrarySystem::cancelCard(const std::string& cardNo, const std::string& today,
                               const std::string& operatorName,
                               std::string& outRecordNo, std::string& message) {
    outRecordNo.clear();
    std::string card = trim(cardNo);
    std::string bizDate = trim(today);
    std::string handler = trim(operatorName);
    if (!isValidDate(bizDate)) {
        message = "注销失败：业务日期无效。";
        return false;
    }
    if (!validDisplayText(handler, 60)) {
        message = "注销失败：经办人不能为空。";
        return false;
    }
    const Reader* reader = findReader(card);
    if (reader == nullptr) {
        message = "注销失败：未找到证号 " + card + "。";
        return false;
    }
    if (reader->status == CardStatus::Cancelled) {
        message = "注销失败：该证已经注销，不能重复注销。";
        return false;
    }
    std::string recordNo = nextRecordNo(bizDate);
    if (recordNo.empty()) {
        message = "注销失败：当天记录号已用完。";
        return false;
    }
    std::string reason;
    if (!addRecord(recordNo, card, BusinessType::Cancel, bizDate, handler, reason)) {
        message = "注销失败：" + reason;
        return false;
    }
    for (Reader& item : readers_) {
        if (item.cardNo == card) {
            item.status = CardStatus::Cancelled;
            break;
        }
    }
    outRecordNo = recordNo;
    message = "注销成功：证号 " + card + " 当前状态为注销，记录号 " + recordNo + "。";
    return true;
}

std::vector<Reader> LibrarySystem::readersByStatus(EffectiveStatus status, const std::string& today) const {
    std::vector<Reader> result;
    for (const Reader& reader : readers_) {
        if (effectiveStatus(reader, today) == status) {
            result.push_back(reader);
        }
    }
    return result;
}

std::vector<DepartmentCount> LibrarySystem::countActiveByDepartment(const std::string& today) const {
    std::vector<DepartmentCount> result;
    for (const Department& dept : departments_) {
        int count = 0;
        for (const Reader& reader : readers_) {
            if (reader.deptId == dept.id && effectiveStatus(reader, today) == EffectiveStatus::Normal) {
                ++count;
            }
        }
        result.push_back({dept.id, dept.name, count});
    }
    return result;
}


#ifndef READER_PASS_LIBRARY_ONLY

// ==================== 控制台界面、菜单与自动保存 ====================

namespace {
class ConsoleInput {
public:
    ConsoleInput() {
        const char* flag = std::getenv("READER_ECHO_INPUT");
        echoInput_ = flag != nullptr && std::string(flag) == "1";
    }

    std::string readLine(const std::string& prompt) {
        if (ended_) {
            return "";
        }
        std::cout << prompt << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            ended_ = true;
            std::cout << "\n";
            return "";
        }
        line = trim(line);
        if (echoInput_) {
            std::cout << line << "\n";
        }
        return line;
    }

    bool ended() const { return ended_; }

private:
    bool ended_ = false;
    bool echoInput_ = false;
};

ConsoleInput g_input;

int textWidth(const std::string& text) {
    int width = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) == 0x80) {
            continue;
        }
        width += (ch < 0x80) ? 1 : 2;
    }
    return width;
}

std::string padRight(const std::string& text, int width) {
    int spaces = width - textWidth(text);
    return text + std::string(spaces > 0 ? static_cast<std::size_t>(spaces) : 0, ' ');
}

void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string>>& rows) {
    const std::size_t columnCount = headers.size();
    std::vector<int> widths(columnCount, 0);
    for (std::size_t c = 0; c < columnCount; ++c) {
        widths[c] = textWidth(headers[c]);
    }
    for (const auto& row : rows) {
        for (std::size_t c = 0; c < columnCount && c < row.size(); ++c) {
            if (textWidth(row[c]) > widths[c]) {
                widths[c] = textWidth(row[c]);
            }
        }
    }
    std::string border = "+";
    for (int w : widths) {
        border += std::string(static_cast<std::size_t>(w + 2), '-') + "+";
    }
    std::cout << border << "\n|";
    for (std::size_t c = 0; c < columnCount; ++c) {
        std::cout << " " << padRight(headers[c], widths[c]) << " |";
    }
    std::cout << "\n" << border << "\n";
    for (const auto& row : rows) {
        std::cout << "|";
        for (std::size_t c = 0; c < columnCount; ++c) {
            std::cout << " " << padRight(c < row.size() ? row[c] : "", widths[c]) << " |";
        }
        std::cout << "\n";
    }
    std::cout << border << "\n";
}

bool confirm(const std::string& prompt) {
    std::string answer = g_input.readLine(prompt);
    return answer == "y" || answer == "Y";
}

bool parseInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    std::size_t start = (text[0] == '-' || text[0] == '+') ? 1 : 0;
    if (start == text.size()) {
        return false;
    }
    for (std::size_t i = start; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    try {
        std::size_t used = 0;
        value = std::stoi(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

// 每次写操作成功后立即写回三份文件；写失败时保留内存数据并明确告知，菜单12可重试。
void autoSave(LibrarySystem& system, const std::string& dataDir) {
    std::string message;
    system.saveTo(dataDir, message);
    std::cout << "【自动保存】" << message << "\n";
}

std::string departmentLabel(const LibrarySystem& system, const std::string& deptId) {
    const Department* dept = system.findDepartment(deptId);
    return dept == nullptr ? deptId : dept->id + " " + dept->name;
}

void printDepartmentTable(const std::vector<Department>& list) {
    if (list.empty()) {
        std::cout << "暂无院系数据。\n";
        return;
    }
    std::vector<std::vector<std::string>> rows;
    for (const Department& d : list) {
        rows.push_back({d.id, d.name});
    }
    printTable({"院系号", "院系名"}, rows);
}

void printReaderTable(const LibrarySystem& system, const std::vector<Reader>& list,
                      const std::string& today) {
    if (list.empty()) {
        std::cout << "暂无符合条件的读者。\n";
        return;
    }
    std::vector<std::vector<std::string>> rows;
    for (const Reader& r : list) {
        rows.push_back({r.cardNo, r.name, departmentLabel(system, r.deptId), r.issueDate,
                        r.validUntil, toText(LibrarySystem::effectiveStatus(r, today))});
    }
    printTable({"证号", "姓名", "院系", "办证日期", "有效期至", "当前状态"}, rows);
}

void printRecordTable(const std::vector<Record>& list) {
    if (list.empty()) {
        std::cout << "暂无符合条件的办证记录。\n";
        return;
    }
    std::vector<std::vector<std::string>> rows;
    for (const Record& r : list) {
        rows.push_back({r.recordNo, r.cardNo, toText(r.type), r.date, r.operatorName});
    }
    printTable({"记录号", "证号", "业务类型", "日期", "经办人"}, rows);
}

void printMenu() {
    std::cout << "\n---------------------------- 功能菜单 ----------------------------\n"
              << " 1. 办证                  2. 挂失\n"
              << " 3. 解挂                  4. 注销\n"
              << " 5. 按状态查询读者名单    6. 按院系统计持证人数\n"
              << " 7. 有效期校验（查询单个读者证）\n"
              << " 8. 院系表管理            9. 读者表管理\n"
              << "10. 办证记录表管理       11. 浏览三个数据表\n"
              << "12. 保存并退出            0. 重新显示菜单\n"
              << "------------------------------------------------------------------\n";
}

void echoKeep(const Reader& r) {
    std::cout << "原记录：证号 " << r.cardNo << "，姓名 " << r.name << "，院系 " << r.deptId
              << "，办证日期 " << r.issueDate << "，有效期至 " << r.validUntil
              << "，状态 " << toText(r.status) << "。\n";
}

void doIssue(LibrarySystem& system, const std::string& today, const std::string& dataDir) {
    std::cout << "\n【办证】办证日期取业务日期 " << today << "，新证初始状态为正常。\n";
    if (system.departments().empty()) {
        std::cout << "当前没有院系，请先到“院系表管理”添加院系。\n";
        return;
    }
    std::cout << "可选院系：";
    for (std::size_t i = 0; i < system.departments().size(); ++i) {
        if (i > 0) {
            std::cout << "；";
        }
        std::cout << system.departments()[i].id << " " << system.departments()[i].name;
    }
    std::cout << "\n";
    std::string card = g_input.readLine("证号：");
    if (g_input.ended()) return;
    std::string name = g_input.readLine("姓名：");
    if (g_input.ended()) return;
    std::string dept = g_input.readLine("院系号：");
    if (g_input.ended()) return;
    std::string yearText = g_input.readLine("有效期年限（1-10年，直接回车默认4年）：");
    if (g_input.ended()) return;
    int years = 4;
    if (!yearText.empty() && !parseInt(yearText, years)) {
        std::cout << "办证失败：年限请输入1到10的整数。\n";
        return;
    }
    std::string handler = g_input.readLine("经办人：");
    if (g_input.ended()) return;
    std::string recordNo, message;
    bool ok = system.issueCard(card, name, dept, years, today, handler, recordNo, message);
    std::cout << message << "\n";
    if (ok) {
        const Reader* r = system.findReader(trim(card));
        std::cout << "读者表已同步新增，记录表新增一条“办证”记录。\n";
        if (r != nullptr) {
            echoKeep(*r);
        }
        autoSave(system, dataDir);
    }
}

void doLost(LibrarySystem& system, const std::string& today, const std::string& dataDir) {
    std::cout << "\n【挂失】只有状态正常且未过期的读者证可以挂失。\n";
    std::string card = g_input.readLine("证号：");
    if (g_input.ended()) return;
    std::string handler = g_input.readLine("经办人：");
    if (g_input.ended()) return;
    std::string recordNo, message;
    bool ok = system.reportLost(card, today, handler, recordNo, message);
    std::cout << message << "\n";
    if (ok) autoSave(system, dataDir);
}

void doRestore(LibrarySystem& system, const std::string& today, const std::string& dataDir) {
    std::cout << "\n【解挂】挂失的读者证找回后可以恢复为正常状态。\n";
    std::string card = g_input.readLine("证号：");
    if (g_input.ended()) return;
    std::string handler = g_input.readLine("经办人：");
    if (g_input.ended()) return;
    std::string recordNo, message;
    bool ok = system.restoreCard(card, today, handler, recordNo, message);
    std::cout << message << "\n";
    if (ok) autoSave(system, dataDir);
}

void doCancel(LibrarySystem& system, const std::string& today, const std::string& dataDir) {
    std::cout << "\n【注销】注销后不能恢复，也不能再办挂失或解挂。\n";
    std::string card = g_input.readLine("证号：");
    if (g_input.ended()) return;
    std::string handler = g_input.readLine("经办人：");
    if (g_input.ended()) return;
    if (!confirm("确认注销读者证 " + card + " 吗？(y/N)：")) {
        std::cout << "已取消注销。\n";
        return;
    }
    std::string recordNo, message;
    bool ok = system.cancelCard(card, today, handler, recordNo, message);
    std::cout << message << "\n";
    if (ok) autoSave(system, dataDir);
}

void doQueryByStatus(const LibrarySystem& system, const std::string& today) {
    std::cout << "\n【按状态查询读者名单】（业务日期：" << today << "）\n";
    std::string choice = g_input.readLine("选择状态：1正常有效  2已过期  3挂失  4注销  0取消：");
    if (g_input.ended() || choice == "0") return;
    EffectiveStatus status;
    if (choice == "1") {
        status = EffectiveStatus::Normal;
    } else if (choice == "2") {
        status = EffectiveStatus::Expired;
    } else if (choice == "3") {
        status = EffectiveStatus::Lost;
    } else if (choice == "4") {
        status = EffectiveStatus::Cancelled;
    } else {
        std::cout << "无效的状态编号。\n";
        return;
    }
    std::vector<Reader> list = system.readersByStatus(status, today);
    std::cout << "状态“" << toText(status) << "”共 " << list.size() << " 人。\n";
    printReaderTable(system, list, today);
}

void doStatistics(const LibrarySystem& system, const std::string& today) {
    std::cout << "\n【按院系统计持证人数】统计口径：状态正常且未过期（业务日期：" << today << "）\n";
    std::vector<DepartmentCount> counts = system.countActiveByDepartment(today);
    if (counts.empty()) {
        std::cout << "暂无院系数据，无法统计。\n";
        return;
    }
    std::vector<std::vector<std::string>> rows;
    int total = 0;
    for (const DepartmentCount& item : counts) {
        rows.push_back({item.deptId, item.deptName, std::to_string(item.activeCount)});
        total += item.activeCount;
    }
    printTable({"院系号", "院系名", "有效持证人数"}, rows);
    std::cout << "各院系有效持证人数合计：" << total << " 人。\n";
}

void doCheckValidity(const LibrarySystem& system, const std::string& today) {
    std::cout << "\n【有效期校验】（业务日期：" << today << "）\n";
    std::string card = g_input.readLine("请输入要校验的证号：");
    if (g_input.ended()) return;
    const Reader* r = system.findReader(card);
    if (r == nullptr) {
        std::cout << "未找到证号 " << card << "。\n";
        return;
    }
    EffectiveStatus state = LibrarySystem::effectiveStatus(*r, today);
    std::cout << "证号：" << r->cardNo << "    姓名：" << r->name << "\n";
    std::cout << "院系：" << departmentLabel(system, r->deptId) << "\n";
    std::cout << "办证日期：" << r->issueDate << "    有效期至：" << r->validUntil
              << "    保存状态：" << toText(r->status) << "\n";
    if (state == EffectiveStatus::Normal) {
        std::cout << "校验结果：当前状态正常，读者证在有效期内。\n";
    } else if (state == EffectiveStatus::Expired) {
        std::cout << "校验结果：已过期（业务日期晚于有效期截止日），不能作为有效证使用。\n";
    } else if (state == EffectiveStatus::Lost) {
        std::cout << "校验结果：已挂失，不能作为有效证使用。\n";
    } else {
        std::cout << "校验结果：已注销，不能作为有效证使用。\n";
    }
}

void showDepartments(const LibrarySystem& system) {
    std::cout << "\n【院系表】共 " << system.departments().size() << " 条\n";
    printDepartmentTable(system.departments());
}

void showReaders(const LibrarySystem& system, const std::vector<Reader>& list, const std::string& today) {
    std::cout << "\n【读者表】共 " << list.size() << " 条（当前状态按 " << today << " 计算）\n";
    printReaderTable(system, list, today);
}

void showRecords(const std::vector<Record>& list) {
    std::cout << "\n【办证记录表】共 " << list.size() << " 条\n";
    printRecordTable(list);
}

void manageDepartments(LibrarySystem& system, const std::string& dataDir) {
    while (!g_input.ended()) {
        std::cout << "\n--- 院系表管理 ---\n"
                  << "1.新增院系  2.查询院系  3.修改院系名  4.删除院系  5.显示全部  0.返回主菜单\n";
        std::string choice = g_input.readLine("请选择：");
        if (g_input.ended() || choice == "0") return;
        if (choice == "1") {
            std::string id = g_input.readLine("新院系号（如 D04）：");
            if (g_input.ended()) return;
            std::string name = g_input.readLine("院系名：");
            if (g_input.ended()) return;
            std::string message;
            bool ok = system.addDepartment(id, name, message);
            std::cout << message << "\n";
            if (ok) autoSave(system, dataDir);
        } else if (choice == "2") {
            std::string keyword = g_input.readLine("关键字（院系号或院系名，直接回车查全部）：");
            if (g_input.ended()) return;
            std::vector<Department> list = system.searchDepartments(keyword);
            std::cout << "查询到 " << list.size() << " 条院系记录。\n";
            printDepartmentTable(list);
        } else if (choice == "3") {
            std::string id = g_input.readLine("要修改的院系号：");
            if (g_input.ended()) return;
            const Department* d = system.findDepartment(id);
            if (d == nullptr) {
                std::cout << "修改失败：未找到院系号 " << id << "。\n";
                continue;
            }
            std::cout << "原院系名：" << d->name << "\n";
            std::string name = g_input.readLine("新院系名：");
            if (g_input.ended()) return;
            std::string message;
            bool ok = system.updateDepartment(id, name, message);
            std::cout << message << "\n";
            if (ok) autoSave(system, dataDir);
        } else if (choice == "4") {
            std::string id = g_input.readLine("要删除的院系号：");
            if (g_input.ended()) return;
            if (system.findDepartment(id) == nullptr) {
                std::cout << "删除失败：未找到院系号 " << id << "。\n";
                continue;
            }
            if (!confirm("确认删除院系 " + id + " 吗？(y/N)：")) {
                std::cout << "已取消删除。\n";
                continue;
            }
            std::string message;
            bool ok = system.deleteDepartment(id, message);
            std::cout << message << "\n";
            if (ok) autoSave(system, dataDir);
        } else if (choice == "5") {
            showDepartments(system);
        } else {
            std::cout << "无效的选择，请重新输入。\n";
        }
    }
}

void manageReaders(LibrarySystem& system, const std::string& today, const std::string& dataDir) {
    while (!g_input.ended()) {
        std::cout << "\n--- 读者表管理（新增读者会同步生成一条“办证”记录）---\n"
                  << "1.按关键字查询  2.修改读者信息  3.删除读者  4.显示全部读者  5.新增读者（同时办证）  0.返回主菜单\n";
        std::string choice = g_input.readLine("请选择：");
        if (g_input.ended() || choice == "0") return;
        if (choice == "1") {
            std::string keyword = g_input.readLine("关键字（证号、姓名、院系号或院系名，直接回车查全部）：");
            if (g_input.ended()) return;
            std::vector<Reader> list = system.searchReaders(keyword);
            std::cout << "查询到 " << list.size() << " 条读者记录。\n";
            printReaderTable(system, list, today);
        } else if (choice == "2") {
            std::string card = g_input.readLine("要修改的证号：");
            if (g_input.ended()) return;
            const Reader* r = system.findReader(card);
            if (r == nullptr) {
                std::cout << "修改失败：未找到证号 " << card << "。\n";
                continue;
            }
            echoKeep(*r);
            std::cout << "提示：以下每项直接回车表示保持原值；证件状态请用挂失、解挂、注销办理。\n";
            std::string name = g_input.readLine("新姓名（回车不变）：");
            if (g_input.ended()) return;
            std::string dept = g_input.readLine("新院系号（回车不变）：");
            if (g_input.ended()) return;
            std::string issue = g_input.readLine("新办证日期 YYYY-MM-DD（回车不变）：");
            if (g_input.ended()) return;
            std::string until = g_input.readLine("新有效期截止日 YYYY-MM-DD（回车不变）：");
            if (g_input.ended()) return;
            if (name.empty()) name = r->name;
            if (dept.empty()) dept = r->deptId;
            if (issue.empty()) issue = r->issueDate;
            if (until.empty()) until = r->validUntil;
            std::string message;
            bool ok = system.updateReader(card, name, dept, issue, until, message);
            std::cout << message << "\n";
            if (ok && system.findReader(card) != nullptr) {
                echoKeep(*system.findReader(card));
                std::cout << "该证当前显示状态：" << toText(system.effectiveStatus(*system.findReader(card), today)) << "。\n";
                autoSave(system, dataDir);
            }
        } else if (choice == "3") {
            std::string card = g_input.readLine("要删除的证号：");
            if (g_input.ended()) return;
            if (system.findReader(card) == nullptr) {
                std::cout << "删除失败：未找到证号 " << card << "。\n";
                continue;
            }
            if (!confirm("确认删除读者 " + card + " 吗？(y/N)：")) {
                std::cout << "已取消删除。\n";
                continue;
            }
            std::string message;
            bool ok = system.deleteReader(card, message);
            std::cout << message << "\n";
            if (ok) autoSave(system, dataDir);
        } else if (choice == "4") {
            showReaders(system, system.readers(), today);
        } else if (choice == "5") {
            doIssue(system, today, dataDir);
        } else {
            std::cout << "无效的选择，请重新输入。\n";
        }
    }
}

void manageRecords(LibrarySystem& system, const std::string& today, const std::string& dataDir) {
    while (!g_input.ended()) {
        std::cout << "\n--- 办证记录表管理（仅更正历史记录，不改变读者当前状态）---\n"
                  << "1.按关键字查询  2.手工新增记录  3.修改记录  4.删除记录  5.显示全部记录  0.返回主菜单\n";
        std::string choice = g_input.readLine("请选择：");
        if (g_input.ended() || choice == "0") return;
        if (choice == "1") {
            std::string keyword = g_input.readLine("关键字（记录号、证号、业务类型、日期、经办人，直接回车查全部）：");
            if (g_input.ended()) return;
            std::vector<Record> list = system.searchRecords(keyword);
            std::cout << "查询到 " << list.size() << " 条办证记录。\n";
            printRecordTable(list);
        } else if (choice == "2") {
            std::cout << "提示：日常办证、挂失、解挂、注销会自动生成记录；这里只用于补录或更正历史数据。\n";
            std::string no = g_input.readLine("记录号（直接回车自动生成）：");
            if (g_input.ended()) return;
            if (no.empty()) no = system.nextRecordNo(today);
            std::string card = g_input.readLine("证号：");
            if (g_input.ended()) return;
            std::string typeText = g_input.readLine("业务类型（1办证 2挂失 3解挂 4注销）：");
            if (g_input.ended()) return;
            BusinessType type;
            if (typeText == "1") type = BusinessType::Issue;
            else if (typeText == "2") type = BusinessType::Lost;
            else if (typeText == "3") type = BusinessType::Restore;
            else if (typeText == "4") type = BusinessType::Cancel;
            else {
                std::cout << "新增失败：业务类型编号无效。\n";
                continue;
            }
            std::string date = g_input.readLine("业务日期 YYYY-MM-DD（直接回车取 " + today + "）：");
            if (g_input.ended()) return;
            if (date.empty()) date = today;
            std::string handler = g_input.readLine("经办人：");
            if (g_input.ended()) return;
            std::string message;
            if (system.addRecord(no, card, type, date, handler, message)) {
                std::cout << "记录新增成功：" << no << "（只写入办证记录表，读者当前状态不变）。\n";
                autoSave(system, dataDir);
            } else {
                std::cout << "新增失败：" << message << "\n";
            }
        } else if (choice == "3") {
            std::string no = g_input.readLine("要修改的记录号：");
            if (g_input.ended()) return;
            const Record* rec = system.findRecord(no);
            if (rec == nullptr) {
                std::cout << "修改失败：未找到记录号 " << no << "。\n";
                continue;
            }
            std::cout << "原记录：证号 " << rec->cardNo << "，类型 " << toText(rec->type)
                      << "，日期 " << rec->date << "，经办人 " << rec->operatorName << "。\n";
            std::cout << "提示：每项直接回车表示保持原值；此修改不会改变读者当前状态。\n";
            std::string card = g_input.readLine("新证号（回车不变）：");
            if (g_input.ended()) return;
            std::string typeText = g_input.readLine("新业务类型（1办证 2挂失 3解挂 4注销，回车不变）：");
            if (g_input.ended()) return;
            std::string date = g_input.readLine("新业务日期 YYYY-MM-DD（回车不变）：");
            if (g_input.ended()) return;
            std::string handler = g_input.readLine("新经办人（回车不变）：");
            if (g_input.ended()) return;
            BusinessType type = rec->type;
            if (!typeText.empty()) {
                if (typeText == "1") type = BusinessType::Issue;
                else if (typeText == "2") type = BusinessType::Lost;
                else if (typeText == "3") type = BusinessType::Restore;
                else if (typeText == "4") type = BusinessType::Cancel;
                else {
                    std::cout << "修改失败：业务类型编号无效。\n";
                    continue;
                }
            }
            if (card.empty()) card = rec->cardNo;
            if (date.empty()) date = rec->date;
            if (handler.empty()) handler = rec->operatorName;
            std::string message;
            bool ok = system.updateRecord(no, card, type, date, handler, message);
            std::cout << message << "\n";
            if (ok && system.findRecord(no) != nullptr) {
                const Record* now = system.findRecord(no);
                std::cout << "修改后记录：" << now->recordNo << " " << now->cardNo << " " << toText(now->type)
                          << " " << now->date << " " << now->operatorName << "。\n";
                autoSave(system, dataDir);
            }
        } else if (choice == "4") {
            std::string no = g_input.readLine("要删除的记录号：");
            if (g_input.ended()) return;
            if (system.findRecord(no) == nullptr) {
                std::cout << "删除失败：未找到记录号 " << no << "。\n";
                continue;
            }
            if (!confirm("确认删除办证记录 " + no + " 吗？(y/N)：")) {
                std::cout << "已取消删除。\n";
                continue;
            }
            std::string message;
            bool ok = system.deleteRecord(no, message);
            std::cout << message << "\n";
            if (ok) autoSave(system, dataDir);
        } else if (choice == "5") {
            showRecords(system.records());
        } else {
            std::cout << "无效的选择，请重新输入。\n";
        }
    }
}

void browseAll(const LibrarySystem& system, const std::string& today) {
    showDepartments(system);
    showReaders(system, system.readers(), today);
    showRecords(system.records());
}

void printUsage(const char* program) {
    std::cout << "读者证办理管理系统（C++17 控制台程序）\n"
              << "用法：" << program << " [--data 数据目录] [--today YYYY-MM-DD]\n"
              << "默认数据目录为 data，里面存放 departments.txt、readers.txt、records.txt。\n"
              << "默认业务日期取系统日期；--today 仅用于测试和固定日期的演示。\n";
}

}  // namespace

#endif

}  // namespace readerpass

#ifndef READER_PASS_LIBRARY_ONLY

using namespace readerpass;

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::string dataDir = "data";
    std::string businessDateOverride;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        }
        if (arg == "--data" && i + 1 < argc) {
            dataDir = argv[++i];
        } else if (arg == "--today" && i + 1 < argc) {
            businessDateOverride = argv[++i];
            if (!isValidDate(businessDateOverride)) {
                std::cout << "参数错误：--today 必须是有效的 YYYY-MM-DD 日期。\n";
                return 1;
            }
        } else {
            std::cout << "参数错误：" << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    const std::string today = businessDateOverride.empty() ? currentDate() : businessDateOverride;
    LibrarySystem system;
    std::string message;
    std::cout << "\n";
    if (!system.loadFrom(dataDir, message)) {
        std::cout << message << "\n请检查数据目录，或先放入三个数据文件再启动。\n";
        return 1;
    }
    std::cout << "============================================================\n"
              << "                 读者证办理管理系统\n"
              << "============================================================\n"
              << "业务日期（系统日期）：" << today << "\n"
              << message << "\n";
    printMenu();

    bool running = true;
    while (running && !g_input.ended()) {
        std::string choice = g_input.readLine("\n请选择功能（0显示菜单）：");
        if (g_input.ended()) break;
        if (choice == "0") {
            printMenu();
        } else if (choice == "1") {
            doIssue(system, today, dataDir);
        } else if (choice == "2") {
            doLost(system, today, dataDir);
        } else if (choice == "3") {
            doRestore(system, today, dataDir);
        } else if (choice == "4") {
            doCancel(system, today, dataDir);
        } else if (choice == "5") {
            doQueryByStatus(system, today);
        } else if (choice == "6") {
            doStatistics(system, today);
        } else if (choice == "7") {
            doCheckValidity(system, today);
        } else if (choice == "8") {
            manageDepartments(system, dataDir);
        } else if (choice == "9") {
            manageReaders(system, today, dataDir);
        } else if (choice == "10") {
            manageRecords(system, today, dataDir);
        } else if (choice == "11") {
            browseAll(system, today);
        } else if (choice == "12") {
            std::string saveMessage;
            if (system.saveTo(dataDir, saveMessage)) {
                std::cout << saveMessage << "\n";
                running = false;
            } else {
                std::cout << saveMessage << "\n";
            }
        } else {
            std::cout << "无效的选择，请输入菜单中的编号。\n";
        }
    }
    if (g_input.ended() && running) {
        std::cout << "\n输入已结束，自动保存数据……\n";
        std::string saveMessage;
        if (!system.saveTo(dataDir, saveMessage)) {
            std::cout << saveMessage << "\n";
            return 1;
        }
        std::cout << saveMessage << "\n";
    }
    std::cout << "感谢使用，再见。\n";
    return 0;
}

#endif
