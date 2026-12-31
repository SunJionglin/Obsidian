#define _WIN32_WINNT 0x0601
#include <cctype>
#include <charconv>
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
#include <windows.h>
#endif
namespace readerpass {
using namespace std;
enum class CardStatus { Normal = 0, Lost = 1, Cancelled = 2 };
enum class BusinessType { Issue = 0, Lost = 1, Restore = 2, Cancel = 3 };
enum class EffectiveStatus { Normal = 0, Expired = 1, Lost = 2, Cancelled = 3 };
struct Department { string id, name; };
struct Reader {
    string cardNo, name, deptId, issueDate, validUntil;
    CardStatus status;
};
struct Record {
    string recordNo, cardNo;
    BusinessType type;
    string date, operatorName;
};
struct DepartmentCount { string deptId, deptName; int activeCount = 0; };
class LibrarySystem {
public:
    bool loadFrom(const string& dataDir, string& message);
    bool saveTo(const string& dataDir, string& message);
    const vector<Department>& departments() const { return departments_; }
    const vector<Reader>& readers() const { return readers_; }
    const vector<Record>& records() const { return records_; }
    const Department* findDepartment(const string& id) const;
    const Reader* findReader(const string& cardNo) const;
    const Record* findRecord(const string& recordNo) const;
    bool addDepartment(const string& id, const string& name, string& message);
    bool updateDepartment(const string& id, const string& newName, string& message);
    bool deleteDepartment(const string& id, string& message);
    vector<Department> searchDepartments(const string& keyword) const;
    // 新增读者统一走办证；这里保留底层校验，供加载和办证复用。
    bool addReader(const Reader& reader, string& message);
    bool updateReader(const string& cardNo, const string& newName, const string& newDeptId,
                      const string& newIssueDate, const string& newValidUntil, string& message);
    bool deleteReader(const string& cardNo, string& message);
    vector<Reader> searchReaders(const string& keyword) const;
    bool addRecord(const string& recordNo, const string& cardNo, BusinessType type,
                   const string& date, const string& operatorName, string& message);
    bool updateRecord(const string& recordNo, const string& newCardNo, BusinessType newType,
                      const string& newDate, const string& newOperator, string& message);
    bool deleteRecord(const string& recordNo, string& message);
    vector<Record> searchRecords(const string& keyword) const;
    bool issueCard(const string& cardNo, const string& name, const string& deptId, int validYears,
                   const string& today, const string& operatorName,
                   string& outRecordNo, string& message);
    bool reportLost(const string& cardNo, const string& today, const string& operatorName,
                    string& outRecordNo, string& message);
    bool restoreCard(const string& cardNo, const string& today, const string& operatorName,
                     string& outRecordNo, string& message);
    bool cancelCard(const string& cardNo, const string& today, const string& operatorName,
                    string& outRecordNo, string& message);
    static bool isExpired(const Reader& reader, const string& today);
    static EffectiveStatus effectiveStatus(const Reader& reader, const string& today);
    vector<Reader> readersByStatus(EffectiveStatus status, const string& today) const;
    vector<DepartmentCount> countActiveByDepartment(const string& today) const;
    string nextRecordNo(const string& today) const;
private:
    Reader* mutableReader(const string& cardNo);
    bool validReaderFields(const Reader& reader, string& reason) const;
    bool validRecordFields(const string& recordNo, const string& cardNo, BusinessType type,
                           const string& date, const string& operatorName, string& reason) const;
    bool changeCard(BusinessType type, const string& cardNo, const string& today,
                    const string& operatorName, string& outRecordNo, string& message);
    vector<Department> departments_;
    vector<Reader> readers_;
    vector<Record> records_;
};
namespace {
string trim(const string& text) {
    const string spaces = " \t\r\n";
    size_t begin = text.find_first_not_of(spaces);
    if (begin == string::npos) return "";
    return text.substr(begin, text.find_last_not_of(spaces) - begin + 1);
}
bool fail(string& message, const string& reason) {
    message = reason;
    return false;
}
bool done(string& message, const string& result) {
    message = result;
    return true;
}
struct Date {
    int year = 0; int month = 0; int day = 0;
};
bool isLeapYear(int year) {
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}
bool parseDate(const string& text, Date& out) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
    for (size_t i = 0; i < text.size(); ++i) {
        if (i != 4 && i != 7 && !isdigit(static_cast<unsigned char>(text[i]))) return false;
    }
    Date d{stoi(text.substr(0, 4)), stoi(text.substr(5, 2)), stoi(text.substr(8, 2))};
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (d.year < 1900 || d.year > 2200 || d.month < 1 || d.month > 12) return false;
    int limit = d.month == 2 && isLeapYear(d.year) ? 29 : days[d.month];
    if (d.day < 1 || d.day > limit) return false;
    out = d;
    return true;
}
string formatDate(const Date& d) {
    auto two = [](int value) { return (value < 10 ? "0" : "") + to_string(value); };
    return to_string(d.year) + "-" + two(d.month) + "-" + two(d.day);
}
bool validIdentifier(const string& text) {
    if (text.empty() || text.size() > 20) return false;
    for (unsigned char ch : text) {
        if (!(isalnum(ch) || ch == '_' || ch == '-')) return false;
    }
    return true;
}
// 入参已去除首尾空白；字段不能含分隔符和控制字符。
bool validDisplayText(const string& text, size_t maxBytes) {
    if (text.empty() || text.size() > maxBytes) return false;
    for (unsigned char ch : text) {
        if (ch == '|' || ch == '\r' || ch == '\n' || ch == '\t' || ch < 32) return false;
    }
    return true;
}
vector<string> splitFields(const string& line) {
    vector<string> fields; size_t begin = 0;
    while (true) {
        size_t end = line.find('|', begin); fields.push_back(trim(line.substr(begin, end - begin)));
        if (end == string::npos) break;
        begin = end + 1;
    }
    return fields;
}
auto toLowerAscii(string text) {
    static const string upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"; static const string lower = "abcdefghijklmnopqrstuvwxyz";
    for (char& ch : text) {
        size_t at = upper.find(ch);
        if (at != string::npos) ch = lower[at];
    }
    return text;
}
bool containsKeyword(const string& value, const string& key) {
    return key.empty() || toLowerAscii(value).find(key) != string::npos;
}
bool readTableLines(const filesystem::path& path, const string& tableName,
                    vector<pair<int, vector<string>>>& rows, string& error) {
    ifstream input(path, ios::binary);
    if (!input.is_open()) return fail(error, "无法打开" + tableName + "数据文件：" + path.string());
    string line; int lineNo = 0;
    while (getline(input, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        string cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') continue;
        rows.push_back({lineNo, splitFields(line)});
    }
    if (input.bad()) return fail(error, "读取" + tableName + "数据文件时发生错误：" + path.string());
    return true;
}
bool writeTable(const filesystem::path& path, const string& header,
                const vector<string>& rows, string& error) {
    ofstream output(path, ios::binary | ios::trunc);
    if (!output.is_open()) return fail(error, "无法写入数据文件：" + path.string());
    output << "# " << header << "\n";
    for (const string& row : rows) output << row << "\n";
    output.close();
    if (!output) return fail(error, "写入数据文件时发生错误：" + path.string());
    return true;
}
}  // namespace
string toText(CardStatus status) {
    static const char* names[] = {"正常", "挂失", "注销"}; int index = static_cast<int>(status);
    return index >= 0 && index < 3 ? names[index] : "未知";
}
string toText(BusinessType type) {
    static const char* names[] = {"办证", "挂失", "解挂", "注销"}; int index = static_cast<int>(type);
    return index >= 0 && index < 4 ? names[index] : "未知";
}
string toText(EffectiveStatus status) {
    static const char* names[] = {"正常", "已过期", "挂失", "注销"}; int index = static_cast<int>(status);
    return index >= 0 && index < 4 ? names[index] : "未知";
}
bool parseCardStatus(const string& text, CardStatus& out) {
    string value = trim(text);
    if (value == "正常") out = CardStatus::Normal;
    else if (value == "挂失") out = CardStatus::Lost;
    else if (value == "注销") out = CardStatus::Cancelled;
    else return false;
    return true;
}
bool parseBusinessType(const string& text, BusinessType& out) {
    string value = trim(text);
    if (value == "办证") out = BusinessType::Issue;
    else if (value == "挂失") out = BusinessType::Lost;
    else if (value == "解挂") out = BusinessType::Restore;
    else if (value == "注销") out = BusinessType::Cancel;
    else return false;
    return true;
}
bool isValidDate(const string& text) {
    Date value;
    return parseDate(text, value);
}
string currentDate() {
    time_t now = time(nullptr); tm local{};
#ifdef _MSC_VER
    localtime_s(&local, &now);
#else
    tm* ptr = localtime(&now);
    if (ptr != nullptr) local = *ptr;
#endif
    return formatDate({local.tm_year + 1900, local.tm_mon + 1, local.tm_mday});
}
string addYears(const string& date, int years) {
    Date d;
    if (!parseDate(date, d)) return "";
    d.year += years;
    if (d.month == 2 && d.day == 29 && !isLeapYear(d.year)) d.day = 28;
    if (d.year < 1900 || d.year > 2200) return "";
    return formatDate(d);
}
const Department* LibrarySystem::findDepartment(const string& id) const {
    for (const Department& dept : departments_) {
        if (dept.id == id) return &dept;
    }
    return nullptr;
}
const Reader* LibrarySystem::findReader(const string& cardNo) const {
    for (const Reader& reader : readers_) {
        if (reader.cardNo == cardNo) return &reader;
    }
    return nullptr;
}
Reader* LibrarySystem::mutableReader(const string& cardNo) {
    for (Reader& reader : readers_) {
        if (reader.cardNo == cardNo) return &reader;
    }
    return nullptr;
}
const Record* LibrarySystem::findRecord(const string& recordNo) const {
    for (const Record& record : records_) {
        if (record.recordNo == recordNo) return &record;
    }
    return nullptr;
}
bool LibrarySystem::loadFrom(const string& dataDir, string& message) {
    filesystem::path dir(dataDir); vector<pair<int, vector<string>>> depRows, readerRows, recordRows; string error;
    if (!readTableLines(dir / "departments.txt", "院系表", depRows, error) ||
        !readTableLines(dir / "readers.txt", "读者表", readerRows, error) ||
        !readTableLines(dir / "records.txt", "办证记录表", recordRows, error)) {
        return fail(message, "加载失败：" + error);
    }
    LibrarySystem temp;
    for (const auto& item : depRows) {
        const auto& f = item.second; string why;
        if (f.size() != 2) why = "应有2个字段。";
        else if (!temp.addDepartment(f[0], f[1], why)) {
            return fail(message, "加载失败：院系表第" + to_string(item.first) + "行：" + why);
        } else continue;
        return fail(message, "加载失败：院系表第" + to_string(item.first) + "行" + why);
    }
    for (const auto& item : readerRows) {
        const auto& f = item.second;
        if (f.size() != 6) return fail(message, "加载失败：读者表第" + to_string(item.first) + "行应有6个字段。");
        Reader reader{f[0], f[1], f[2], f[3], f[4], CardStatus::Normal}; string why;
        if (!parseCardStatus(f[5], reader.status)) why = "的状态无效。";
        else if (!temp.addReader(reader, why)) {
            return fail(message, "加载失败：读者表第" + to_string(item.first) + "行：" + why);
        } else continue;
        return fail(message, "加载失败：读者表第" + to_string(item.first) + "行" + why);
    }
    for (const auto& item : recordRows) {
        const auto& f = item.second;
        if (f.size() != 5) return fail(message, "加载失败：办证记录表第" + to_string(item.first) + "行应有5个字段。");
        BusinessType type; string why;
        if (!parseBusinessType(f[2], type)) why = "的业务类型无效。";
        else if (!temp.addRecord(f[0], f[1], type, f[3], f[4], why)) {
            return fail(message, "加载失败：办证记录表第" + to_string(item.first) + "行：" + why);
        } else continue;
        return fail(message, "加载失败：办证记录表第" + to_string(item.first) + "行" + why);
    }
    *this = temp;
    return done(message, "加载成功：院系 " + to_string(departments_.size()) + " 个，读者 " +
                            to_string(readers_.size()) + " 人，办证记录 " +
                            to_string(records_.size()) + " 条。");
}
bool LibrarySystem::saveTo(const string& dataDir, string& message) {
    filesystem::path dir(dataDir); error_code ec; filesystem::create_directories(dir, ec);
    if (ec) return fail(message, "保存失败：无法创建数据目录 " + dir.string() + "（" + ec.message() + "）。");
    vector<string> depRows, readerRows, recordRows;
    for (const auto& d : departments_) depRows.push_back(d.id + "|" + d.name);
    for (const auto& r : readers_) {
        readerRows.push_back(r.cardNo + "|" + r.name + "|" + r.deptId + "|" + r.issueDate +
                             "|" + r.validUntil + "|" + toText(r.status));
    }
    for (const auto& r : records_) {
        recordRows.push_back(r.recordNo + "|" + r.cardNo + "|" + toText(r.type) + "|" +
                             r.date + "|" + r.operatorName);
    }
    string error;
    if (!writeTable(dir / "departments.txt", "院系号|院系名", depRows, error) ||
        !writeTable(dir / "readers.txt", "证号|姓名|院系号|办证日期|有效期至|状态", readerRows, error) ||
        !writeTable(dir / "records.txt", "记录号|证号|业务类型|日期|经办人", recordRows, error)) {
        return fail(message, "保存失败：" + error);
    }
    return done(message, "保存成功：已写入院系表、读者表和办证记录表。");
}
bool LibrarySystem::addDepartment(const string& id, const string& name, string& message) {
    string newId = trim(id), newName = trim(name);
    if (!validIdentifier(newId)) return fail(message, "新增失败：院系号须为1-20位字母、数字、下划线或短横线。");
    if (!validDisplayText(newName, 60)) return fail(message, "新增失败：院系名不能为空，不能含竖线或制表符，且不能过长。");
    if (findDepartment(newId) != nullptr) return fail(message, "新增失败：院系号 " + newId + " 已存在。");
    departments_.push_back({newId, newName});
    return done(message, "院系新增成功：" + newId + " " + newName + "。");
}
bool LibrarySystem::updateDepartment(const string& id, const string& newName, string& message) {
    string target = trim(id), name = trim(newName);
    if (!validDisplayText(name, 60)) return fail(message, "修改失败：院系名不能为空，不能含竖线或制表符，且不能过长。");
    for (Department& dept : departments_) {
        if (dept.id == target) {
            dept.name = name;
            return done(message, "院系修改成功：" + target + " 已改为“" + name + "”。");
        }
    }
    return fail(message, "修改失败：未找到院系号 " + target + "。");
}
bool LibrarySystem::deleteDepartment(const string& id, string& message) {
    string target = trim(id);
    for (size_t i = 0; i < departments_.size(); ++i) {
        if (departments_[i].id != target) continue;
        for (const Reader& reader : readers_) {
            if (reader.deptId == target) return fail(message, "删除失败：院系 " + target + " 下还有读者，不能直接删除。");
        }
        string name = departments_[i].name; departments_.erase(departments_.begin() + static_cast<ptrdiff_t>(i));
        return done(message, "院系删除成功：" + target + " " + name + "。");
    }
    return fail(message, "删除失败：未找到院系号 " + target + "。");
}
vector<Department> LibrarySystem::searchDepartments(const string& keyword) const {
    string key = toLowerAscii(trim(keyword)); vector<Department> result;
    for (const Department& dept : departments_) {
        if (containsKeyword(dept.id, key) || containsKeyword(dept.name, key)) result.push_back(dept);
    }
    return result;
}
bool LibrarySystem::validReaderFields(const Reader& r, string& reason) const {
    if (!validIdentifier(r.cardNo)) return fail(reason, "证号须为1-20位字母、数字、下划线或短横线。");
    if (!validDisplayText(r.name, 60)) return fail(reason, "姓名不能为空，且不能含竖线、制表符等特殊字符。");
    if (findDepartment(r.deptId) == nullptr) return fail(reason, "院系号 " + r.deptId + " 不存在。");
    if (!isValidDate(r.issueDate)) return fail(reason, "办证日期无效，应为 YYYY-MM-DD。");
    if (!isValidDate(r.validUntil)) return fail(reason, "有效期截止日无效，应为 YYYY-MM-DD。");
    if (r.validUntil < r.issueDate) return fail(reason, "有效期截止日不能早于办证日期。");
    int s = static_cast<int>(r.status);
    if (s < 0 || s > 2) return fail(reason, "读者状态无效。");
    return true;
}
bool LibrarySystem::addReader(const Reader& reader, string& message) {
    Reader r = reader; r.cardNo = trim(r.cardNo); r.name = trim(r.name); r.deptId = trim(r.deptId);
    r.issueDate = trim(r.issueDate); r.validUntil = trim(r.validUntil);
    if (findReader(r.cardNo) != nullptr) return fail(message, "证号 " + r.cardNo + " 已存在。");
    string reason;
    if (!validReaderFields(r, reason)) return fail(message, reason);
    readers_.push_back(r);
    return true;
}
bool LibrarySystem::updateReader(const string& cardNo, const string& newName,
                                 const string& newDeptId, const string& newIssueDate,
                                 const string& newValidUntil, string& message) {
    Reader* reader = mutableReader(trim(cardNo));
    if (reader == nullptr) return fail(message, "修改失败：未找到证号 " + trim(cardNo) + "。");
    Reader next = *reader; next.name = trim(newName); next.deptId = trim(newDeptId); next.issueDate = trim(newIssueDate);
    next.validUntil = trim(newValidUntil); string reason;
    if (!validReaderFields(next, reason)) return fail(message, "修改失败：" + reason);
    *reader = next;
    return done(message, "读者信息修改成功：证号 " + reader->cardNo + "（当前状态仍为" + toText(reader->status) + "）。");
}
bool LibrarySystem::deleteReader(const string& cardNo, string& message) {
    string target = trim(cardNo);
    for (size_t i = 0; i < readers_.size(); ++i) {
        if (readers_[i].cardNo != target) continue;
        for (const Record& record : records_) {
            if (record.cardNo == target) return fail(message, "删除失败：读者 " + target + " 还有办证记录，请先处理相关记录。");
        }
        string name = readers_[i].name; readers_.erase(readers_.begin() + static_cast<ptrdiff_t>(i));
        return done(message, "读者删除成功：" + target + " " + name + "。");
    }
    return fail(message, "删除失败：未找到证号 " + target + "。");
}
vector<Reader> LibrarySystem::searchReaders(const string& keyword) const {
    string key = toLowerAscii(trim(keyword)); vector<Reader> result;
    for (const Reader& reader : readers_) {
        const Department* dept = findDepartment(reader.deptId); string deptName = dept == nullptr ? "" : dept->name;
        if (containsKeyword(reader.cardNo, key) || containsKeyword(reader.name, key) ||
            containsKeyword(reader.deptId, key) || containsKeyword(deptName, key)) result.push_back(reader);
    }
    return result;
}
bool LibrarySystem::validRecordFields(const string& recordNo, const string& cardNo, BusinessType type,
                                      const string& date, const string& operatorName, string& reason) const {
    if (!validIdentifier(recordNo)) return fail(reason, "记录号须为1-20位字母、数字、下划线或短横线。");
    if (findReader(cardNo) == nullptr) return fail(reason, "证号 " + cardNo + " 不存在，不能添加办证记录。");
    int t = static_cast<int>(type);
    if (t < 0 || t > 3) return fail(reason, "业务类型无效，只能是办证、挂失、解挂或注销。");
    if (!isValidDate(date)) return fail(reason, "业务日期无效，应为 YYYY-MM-DD。");
    if (!validDisplayText(operatorName, 60)) return fail(reason, "经办人不能为空，且不能含竖线、制表符等特殊字符。");
    return true;
}
bool LibrarySystem::addRecord(const string& recordNo, const string& cardNo, BusinessType type,
                              const string& date, const string& operatorName, string& message) {
    string no = trim(recordNo), card = trim(cardNo), day = trim(date), handler = trim(operatorName);
    if (!validIdentifier(no)) return fail(message, "记录号须为1-20位字母、数字、下划线或短横线。");
    if (findRecord(no) != nullptr) return fail(message, "记录号 " + no + " 已存在。");
    string reason;
    if (!validRecordFields(no, card, type, day, handler, reason)) return fail(message, reason);
    records_.push_back({no, card, type, day, handler});
    return true;
}
bool LibrarySystem::updateRecord(const string& recordNo, const string& newCardNo, BusinessType newType,
                                 const string& newDate, const string& newOperator, string& message) {
    string target = trim(recordNo);
    for (Record& record : records_) {
        if (record.recordNo != target) continue;
        Record next{target, trim(newCardNo), newType, trim(newDate), trim(newOperator)}; string reason;
        if (!validRecordFields(target, next.cardNo, next.type, next.date, next.operatorName, reason)) {
            return fail(message, "修改失败：" + reason);
        }
        record = next;
        return done(message, "办证记录修改成功：" + target + "（这里的修改只更正记录表，不改变读者当前状态）。");
    }
    return fail(message, "修改失败：未找到记录号 " + target + "。");
}
bool LibrarySystem::deleteRecord(const string& recordNo, string& message) {
    string target = trim(recordNo);
    for (size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].recordNo == target) {
            records_.erase(records_.begin() + static_cast<ptrdiff_t>(i));
            return done(message, "记录删除成功：" + target + "（只删除记录表内容，不改变读者当前状态）。");
        }
    }
    return fail(message, "删除失败：未找到记录号 " + target + "。");
}
vector<Record> LibrarySystem::searchRecords(const string& keyword) const {
    string key = toLowerAscii(trim(keyword)); vector<Record> result;
    for (const Record& record : records_) {
        if (containsKeyword(record.recordNo, key) || containsKeyword(record.cardNo, key) ||
            containsKeyword(toText(record.type), key) || containsKeyword(record.operatorName, key) ||
            containsKeyword(record.date, key)) result.push_back(record);
    }
    return result;
}
string LibrarySystem::nextRecordNo(const string& today) const {
    if (!isValidDate(today)) return "";
    string prefix = "J";
    for (char ch : today) {
        if (ch != '-') prefix += ch;
    }
    for (int sequence = 1; sequence <= 9999; ++sequence) {
        string tail = sequence < 10 ? "00" : (sequence < 100 ? "0" : "");
        string candidate = prefix + tail + to_string(sequence);
        if (findRecord(candidate) == nullptr) return candidate;
    }
    return "";
}
bool LibrarySystem::isExpired(const Reader& reader, const string& today) {
    Date until, now;
    return parseDate(reader.validUntil, until) && parseDate(today, now) &&
           (until.year != now.year ? until.year < now.year
            : until.month != now.month ? until.month < now.month : until.day < now.day);
}
EffectiveStatus LibrarySystem::effectiveStatus(const Reader& reader, const string& today) {
    if (reader.status == CardStatus::Cancelled) return EffectiveStatus::Cancelled;
    if (reader.status == CardStatus::Lost) return EffectiveStatus::Lost;
    return isExpired(reader, today) ? EffectiveStatus::Expired : EffectiveStatus::Normal;
}
bool LibrarySystem::issueCard(const string& cardNo, const string& name, const string& deptId,
                              int validYears, const string& today, const string& operatorName,
                              string& outRecordNo, string& message) {
    outRecordNo.clear(); string card = trim(cardNo), readerName = trim(name), dept = trim(deptId);
    string bizDate = trim(today), handler = trim(operatorName);
    if (!isValidDate(bizDate)) return fail(message, "办证失败：业务日期无效，应为 YYYY-MM-DD。");
    if (validYears < 1 || validYears > 10) return fail(message, "办证失败：有效期年限须为1到10年的整数。");
    if (!validDisplayText(handler, 60)) return fail(message, "办证失败：经办人不能为空。");
    string recordNo = nextRecordNo(bizDate);
    if (recordNo.empty()) return fail(message, "办证失败：当天记录号已用完，或业务日期无效。");
    string validUntil = addYears(bizDate, validYears);
    Reader reader{card, readerName, dept, bizDate, validUntil, CardStatus::Normal}; string reason;
    if (!addReader(reader, reason)) return fail(message, "办证失败：" + reason);
    if (!addRecord(recordNo, card, BusinessType::Issue, bizDate, handler, reason)) {
        readers_.pop_back();  // 记录没写成功，就撤回刚加入的读者，避免留下半条业务数据。
        return fail(message, "办证失败：" + reason);
    }
    outRecordNo = recordNo;
    return done(message, "办证成功：证号 " + card + "，有效期至 " + validUntil + "，记录号 " + recordNo + "。");
}
bool LibrarySystem::changeCard(BusinessType type, const string& cardNo, const string& today,
                               const string& operatorName, string& outRecordNo, string& message) {
    string verb = type == BusinessType::Lost ? "挂失" : (type == BusinessType::Restore ? "解挂" : "注销");
    auto reject = [&](const string& why) { return fail(message, verb + "失败：" + why); }; outRecordNo.clear();
    string card = trim(cardNo), bizDate = trim(today), handler = trim(operatorName);
    if (!isValidDate(bizDate)) return reject("业务日期无效。");
    if (!validDisplayText(handler, 60)) return reject("经办人不能为空。");
    Reader* reader = mutableReader(card);
    if (reader == nullptr) return reject("未找到证号 " + card + "。");
    if (reader->status == CardStatus::Cancelled) {
        if (type == BusinessType::Lost) return reject("该证已经注销。");
        if (type == BusinessType::Restore) return reject("该证已经注销，不能解挂。");
        return reject("该证已经注销，不能重复注销。");
    }
    if (type == BusinessType::Lost) {
        if (reader->status == CardStatus::Lost) return reject("该证已经处于挂失状态，不用重复办理。");
        if (isExpired(*reader, bizDate)) return reject("该证已过有效期（有效期至 " + reader->validUntil + "）。");
    } else if (type == BusinessType::Restore && reader->status != CardStatus::Lost) {
        return reject("该证当前不是挂失状态。");
    }
    string recordNo = nextRecordNo(bizDate);
    if (recordNo.empty()) return reject("当天记录号已用完。");
    string reason;
    if (!addRecord(recordNo, card, type, bizDate, handler, reason)) return reject(reason);
    reader->status = type == BusinessType::Lost ? CardStatus::Lost
                     : (type == BusinessType::Restore ? CardStatus::Normal : CardStatus::Cancelled);
    outRecordNo = recordNo;
    if (type == BusinessType::Lost) return done(message, "挂失成功：证号 " + card + " 当前状态为挂失，记录号 " + recordNo + "。");
    if (type == BusinessType::Cancel) return done(message, "注销成功：证号 " + card + " 当前状态为注销，记录号 " + recordNo + "。");
    if (isExpired(*reader, bizDate)) {
        return done(message, "解挂成功：证号 " + card + " 已恢复为正常状态，但证件已超过有效期，不能作为有效证使用。记录号 " + recordNo + "。");
    }
    return done(message, "解挂成功：证号 " + card + " 已恢复正常，记录号 " + recordNo + "。");
}
bool LibrarySystem::reportLost(const string& cardNo, const string& today, const string& operatorName,
                               string& outRecordNo, string& message) {
    return changeCard(BusinessType::Lost, cardNo, today, operatorName, outRecordNo, message);
}
bool LibrarySystem::restoreCard(const string& cardNo, const string& today, const string& operatorName,
                                string& outRecordNo, string& message) {
    return changeCard(BusinessType::Restore, cardNo, today, operatorName, outRecordNo, message);
}
bool LibrarySystem::cancelCard(const string& cardNo, const string& today, const string& operatorName,
                               string& outRecordNo, string& message) {
    return changeCard(BusinessType::Cancel, cardNo, today, operatorName, outRecordNo, message);
}
vector<Reader> LibrarySystem::readersByStatus(EffectiveStatus status, const string& today) const {
    vector<Reader> result;
    for (const Reader& reader : readers_) {
        if (effectiveStatus(reader, today) == status) result.push_back(reader);
    }
    return result;
}
vector<DepartmentCount> LibrarySystem::countActiveByDepartment(const string& today) const {
    vector<DepartmentCount> result;
    for (const Department& dept : departments_) {
        int count = 0;
        for (const Reader& reader : readers_) {
            if (reader.deptId == dept.id && effectiveStatus(reader, today) == EffectiveStatus::Normal) ++count;
        }
        result.push_back({dept.id, dept.name, count});
    }
    return result;
}
#ifndef READER_PASS_LIBRARY_ONLY
struct InputClosed {};
class ConsoleInput {
public:
    ConsoleInput() {
        const char* flag = getenv("READER_ECHO_INPUT"); echoInput_ = flag != nullptr && string(flag) == "1";
    }
    string readLine(const string& prompt) {
        cout << prompt << flush; string line;
        if (!getline(cin, line)) {
            cout << "\n"; throw InputClosed{};
        }
        line = trim(line);
        if (echoInput_) cout << line << "\n";
        return line;
    }
private:
    bool echoInput_ = false;
};
ConsoleInput g_input;
namespace {
string input(const string& prompt) {
    return g_input.readLine(prompt);
}
int textWidth(const string& text) {
    int width = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) width += ch < 0x80 ? 1 : 2;
    }
    return width;
}
void printTable(const vector<string>& headers, const vector<vector<string>>& rows) {
    vector<int> widths(headers.size(), 0);
    for (size_t c = 0; c < headers.size(); ++c) widths[c] = textWidth(headers[c]);
    for (const auto& row : rows) {
        for (size_t c = 0; c < headers.size() && c < row.size(); ++c) {
            widths[c] = max(widths[c], textWidth(row[c]));
        }
    }
    string border = "+";
    for (int width : widths) border += string(static_cast<size_t>(width + 2), '-') + "+";
    cout << border << "\n|";
    for (size_t c = 0; c < headers.size(); ++c) {
        int spaces = widths[c] - textWidth(headers[c]); cout << " " << headers[c] << string(max(spaces, 0), ' ') << " |";
    }
    cout << "\n" << border << "\n";
    for (const auto& row : rows) {
        cout << "|";
        for (size_t c = 0; c < headers.size(); ++c) {
            string cell = c < row.size() ? row[c] : "";
            cout << " " << cell << string(max(widths[c] - textWidth(cell), 0), ' ') << " |";
        }
        cout << "\n";
    }
    cout << border << "\n";
}
bool confirm(const string& prompt) {
    string answer = input(prompt);
    return answer == "y" || answer == "Y";
}
bool parseInt(const string& text, int& value) {
    if (text.empty()) return false;
    string digits = text[0] == '+' ? text.substr(1) : text;
    if (digits.empty()) return false;
    auto result = from_chars(digits.data(), digits.data() + digits.size(), value);
    return result.ec == errc() && result.ptr == digits.data() + digits.size();
}
void autoSave(LibrarySystem& system, const string& dataDir) {
    string message; system.saveTo(dataDir, message); cout << "【自动保存】" << message << "\n";
}
void finish(LibrarySystem& system, const string& dataDir, bool ok, const string& message) {
    cout << message << "\n";
    if (ok) autoSave(system, dataDir);
}
string departmentLabel(const LibrarySystem& system, const string& deptId) {
    const Department* dept = system.findDepartment(deptId);
    return dept == nullptr ? deptId : dept->id + " " + dept->name;
}
void printDepartmentTable(const vector<Department>& list) {
    if (list.empty()) {
        cout << "暂无院系数据。\n"; return;
    }
    vector<vector<string>> rows;
    for (const Department& d : list) rows.push_back({d.id, d.name});
    printTable({"院系号", "院系名"}, rows);
}
void printReaderTable(const LibrarySystem& system, const vector<Reader>& list, const string& today) {
    if (list.empty()) {
        cout << "暂无符合条件的读者。\n"; return;
    }
    vector<vector<string>> rows;
    for (const Reader& r : list) {
        rows.push_back({r.cardNo, r.name, departmentLabel(system, r.deptId), r.issueDate,
                        r.validUntil, toText(LibrarySystem::effectiveStatus(r, today))});
    }
    printTable({"证号", "姓名", "院系", "办证日期", "有效期至", "当前状态"}, rows);
}
void printRecordTable(const vector<Record>& list) {
    if (list.empty()) {
        cout << "暂无符合条件的办证记录。\n"; return;
    }
    vector<vector<string>> rows;
    for (const Record& r : list) rows.push_back({r.recordNo, r.cardNo, toText(r.type), r.date, r.operatorName});
    printTable({"记录号", "证号", "业务类型", "日期", "经办人"}, rows);
}
void printMenu() {
    cout << "\n---------------------------- 功能菜单 ----------------------------\n"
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
    cout << "原记录：证号 " << r.cardNo << "，姓名 " << r.name << "，院系 " << r.deptId
         << "，办证日期 " << r.issueDate << "，有效期至 " << r.validUntil
         << "，状态 " << toText(r.status) << "。\n";
}
void doIssue(LibrarySystem& system, const string& today, const string& dataDir) {
    cout << "\n【办证】办证日期取业务日期 " << today << "，新证初始状态为正常。\n";
    if (system.departments().empty()) {
        cout << "当前没有院系，请先到“院系表管理”添加院系。\n"; return;
    }
    cout << "可选院系：";
    for (size_t i = 0; i < system.departments().size(); ++i) {
        if (i > 0) cout << "；";
        cout << system.departments()[i].id << " " << system.departments()[i].name;
    }
    cout << "\n"; string card = input("证号："), name = input("姓名："), dept = input("院系号：");
    string yearText = input("有效期年限（1-10年，直接回车默认4年）："); int years = 4;
    if (!yearText.empty() && !parseInt(yearText, years)) {
        cout << "办证失败：年限请输入1到10的整数。\n"; return;
    }
    string handler = input("经办人："), recordNo, message;
    bool ok = system.issueCard(card, name, dept, years, today, handler, recordNo, message); cout << message << "\n";
    if (ok) {
        const Reader* r = system.findReader(trim(card)); cout << "读者表已同步新增，记录表新增一条“办证”记录。\n";
        if (r != nullptr) echoKeep(*r);
        autoSave(system, dataDir);
    }
}
void doChange(LibrarySystem& system, const string& action, const string& today, const string& dataDir) {
    if (action == "2") cout << "\n【挂失】只有状态正常且未过期的读者证可以挂失。\n";
    else if (action == "3") cout << "\n【解挂】挂失的读者证找回后可以恢复为正常状态。\n";
    else cout << "\n【注销】注销后不能恢复，也不能再办挂失或解挂。\n";
    string card = input("证号："), handler = input("经办人：");
    if (action == "4" && !confirm("确认注销读者证 " + card + " 吗？(y/N)：")) {
        cout << "已取消注销。\n"; return;
    }
    string recordNo, message;
    bool ok = action == "2" ? system.reportLost(card, today, handler, recordNo, message)
              : (action == "3" ? system.restoreCard(card, today, handler, recordNo, message)
                               : system.cancelCard(card, today, handler, recordNo, message));
    finish(system, dataDir, ok, message);
}
bool typeByCode(const string& code, BusinessType& type) {
    static const BusinessType types[] = {BusinessType::Issue, BusinessType::Lost,
                                         BusinessType::Restore, BusinessType::Cancel};
    if (code.size() != 1 || code[0] < '1' || code[0] > '4') return false;
    type = types[code[0] - '1'];
    return true;
}
void doQueryByStatus(const LibrarySystem& system, const string& today) {
    cout << "\n【按状态查询读者名单】（业务日期：" << today << "）\n"; string choice = input("选择状态：1正常有效  2已过期  3挂失  4注销  0取消：");
    if (choice == "0") return;
    if (choice < "1" || choice > "4" || choice.size() != 1) {
        cout << "无效的状态编号。\n"; return;
    }
    EffectiveStatus status; status = static_cast<EffectiveStatus>(choice[0] - '1');
    vector<Reader> list = system.readersByStatus(status, today);
    cout << "状态“" << toText(status) << "”共 " << list.size() << " 人。\n"; printReaderTable(system, list, today);
}
void doStatistics(const LibrarySystem& system, const string& today) {
    cout << "\n【按院系统计持证人数】统计口径：状态正常且未过期（业务日期：" << today << "）\n";
    vector<DepartmentCount> counts = system.countActiveByDepartment(today);
    if (counts.empty()) {
        cout << "暂无院系数据，无法统计。\n"; return;
    }
    vector<vector<string>> rows; int total = 0;
    for (const DepartmentCount& item : counts) {
        rows.push_back({item.deptId, item.deptName, to_string(item.activeCount)}); total += item.activeCount;
    }
    printTable({"院系号", "院系名", "有效持证人数"}, rows); cout << "各院系有效持证人数合计：" << total << " 人。\n";
}
void doCheckValidity(const LibrarySystem& system, const string& today) {
    cout << "\n【有效期校验】（业务日期：" << today << "）\n"; string card = input("请输入要校验的证号："); const Reader* r = system.findReader(card);
    if (r == nullptr) {
        cout << "未找到证号 " << card << "。\n"; return;
    }
    EffectiveStatus state = LibrarySystem::effectiveStatus(*r, today);
    cout << "证号：" << r->cardNo << "    姓名：" << r->name << "\n"; cout << "院系：" << departmentLabel(system, r->deptId) << "\n";
    cout << "办证日期：" << r->issueDate << "    有效期至：" << r->validUntil
         << "    保存状态：" << toText(r->status) << "\n";
    if (state == EffectiveStatus::Normal) cout << "校验结果：当前状态正常，读者证在有效期内。\n";
    else if (state == EffectiveStatus::Expired) cout << "校验结果：已过期（业务日期晚于有效期截止日），不能作为有效证使用。\n";
    else if (state == EffectiveStatus::Lost) cout << "校验结果：已挂失，不能作为有效证使用。\n";
    else cout << "校验结果：已注销，不能作为有效证使用。\n";
}
void showDepartments(const LibrarySystem& system) {
    cout << "\n【院系表】共 " << system.departments().size() << " 条\n"; printDepartmentTable(system.departments());
}
void showReaders(const LibrarySystem& system, const vector<Reader>& list, const string& today) {
    cout << "\n【读者表】共 " << list.size() << " 条（当前状态按 " << today << " 计算）\n"; printReaderTable(system, list, today);
}
void showRecords(const vector<Record>& list) {
    cout << "\n【办证记录表】共 " << list.size() << " 条\n"; printRecordTable(list);
}
void manageDepartments(LibrarySystem& system, const string& dataDir) {
    while (true) {
        cout << "\n--- 院系表管理 ---\n"
             << "1.新增院系  2.查询院系  3.修改院系名  4.删除院系  5.显示全部  0.返回主菜单\n";
        string choice = input("请选择："); string message; bool ok = false;
        if (choice == "0") return;
        else if (choice == "1") {
            string id = input("新院系号（如 D04）："), name = input("院系名："); ok = system.addDepartment(id, name, message);
            finish(system, dataDir, ok, message);
        } else if (choice == "2") {
            string keyword = input("关键字（院系号或院系名，直接回车查全部）："); vector<Department> list = system.searchDepartments(keyword);
            cout << "查询到 " << list.size() << " 条院系记录。\n"; printDepartmentTable(list);
        } else if (choice == "3") {
            string id = input("要修改的院系号："); const Department* d = system.findDepartment(id);
            if (d == nullptr) {
                cout << "修改失败：未找到院系号 " << id << "。\n";
                continue;
            }
            cout << "原院系名：" << d->name << "\n"; string name = input("新院系名："); ok = system.updateDepartment(id, name, message);
            finish(system, dataDir, ok, message);
        } else if (choice == "4") {
            string id = input("要删除的院系号：");
            if (system.findDepartment(id) == nullptr) {
                cout << "删除失败：未找到院系号 " << id << "。\n";
                continue;
            }
            if (!confirm("确认删除院系 " + id + " 吗？(y/N)：")) {
                cout << "已取消删除。\n";
                continue;
            }
            ok = system.deleteDepartment(id, message); finish(system, dataDir, ok, message);
        } else if (choice == "5") showDepartments(system);
        else cout << "无效的选择，请重新输入。\n";
    }
}
void manageReaders(LibrarySystem& system, const string& today, const string& dataDir) {
    while (true) {
        cout << "\n--- 读者表管理（新增读者会同步生成一条“办证”记录）---\n"
             << "1.按关键字查询  2.修改读者信息  3.删除读者  4.显示全部读者  5.新增读者（同时办证）  0.返回主菜单\n";
        string choice = input("请选择：");
        if (choice == "0") return;
        if (choice == "1") {
            string keyword = input("关键字（证号、姓名、院系号或院系名，直接回车查全部）："); vector<Reader> list = system.searchReaders(keyword);
            cout << "查询到 " << list.size() << " 条读者记录。\n"; printReaderTable(system, list, today);
        } else if (choice == "2") {
            string card = input("要修改的证号："); const Reader* r = system.findReader(card);
            if (r == nullptr) {
                cout << "修改失败：未找到证号 " << card << "。\n";
                continue;
            }
            echoKeep(*r); cout << "提示：以下每项直接回车表示保持原值；证件状态请用挂失、解挂、注销办理。\n";
            string name = input("新姓名（回车不变）："), dept = input("新院系号（回车不变）："); string issue = input("新办证日期 YYYY-MM-DD（回车不变）：");
            string until = input("新有效期截止日 YYYY-MM-DD（回车不变）：");
            if (name.empty()) name = r->name;
            if (dept.empty()) dept = r->deptId;
            if (issue.empty()) issue = r->issueDate;
            if (until.empty()) until = r->validUntil;
            string message; bool ok = system.updateReader(card, name, dept, issue, until, message); cout << message << "\n";
            if (ok) {
                const Reader* now = system.findReader(card); echoKeep(*now);
                cout << "该证当前显示状态：" << toText(system.effectiveStatus(*now, today)) << "。\n"; autoSave(system, dataDir);
            }
        } else if (choice == "3") {
            string card = input("要删除的证号：");
            if (system.findReader(card) == nullptr) {
                cout << "删除失败：未找到证号 " << card << "。\n";
                continue;
            }
            if (!confirm("确认删除读者 " + card + " 吗？(y/N)：")) {
                cout << "已取消删除。\n";
                continue;
            }
            string message; bool ok = system.deleteReader(card, message); finish(system, dataDir, ok, message);
        } else if (choice == "4") showReaders(system, system.readers(), today);
        else if (choice == "5") doIssue(system, today, dataDir);
        else cout << "无效的选择，请重新输入。\n";
    }
}
void manageRecords(LibrarySystem& system, const string& today, const string& dataDir) {
    while (true) {
        cout << "\n--- 办证记录表管理（仅更正历史记录，不改变读者当前状态）---\n"
             << "1.按关键字查询  2.手工新增记录  3.修改记录  4.删除记录  5.显示全部记录  0.返回主菜单\n";
        string choice = input("请选择：");
        if (choice == "0") return;
        if (choice == "1") {
            string keyword = input("关键字（记录号、证号、业务类型、日期、经办人，直接回车查全部）："); vector<Record> list = system.searchRecords(keyword);
            cout << "查询到 " << list.size() << " 条办证记录。\n"; printRecordTable(list);
        } else if (choice == "2") {
            cout << "提示：日常办证、挂失、解挂、注销会自动生成记录；这里只用于补录或更正历史数据。\n"; string no = input("记录号（直接回车自动生成）：");
            if (no.empty()) no = system.nextRecordNo(today);
            string card = input("证号："); string typeText = input("业务类型（1办证 2挂失 3解挂 4注销）："); BusinessType type;
            if (!typeByCode(typeText, type)) {
                cout << "新增失败：业务类型编号无效。\n";
                continue;
            }
            string date = input("业务日期 YYYY-MM-DD（直接回车取 " + today + "）：");
            if (date.empty()) date = today;
            string handler = input("经办人："), message;
            if (system.addRecord(no, card, type, date, handler, message)) {
                finish(system, dataDir, true, "记录新增成功：" + no + "（只写入办证记录表，读者当前状态不变）。");
            } else cout << "新增失败：" << message << "\n";
        } else if (choice == "3") {
            string no = input("要修改的记录号："); const Record* rec = system.findRecord(no);
            if (rec == nullptr) {
                cout << "修改失败：未找到记录号 " << no << "。\n";
                continue;
            }
            cout << "原记录：证号 " << rec->cardNo << "，类型 " << toText(rec->type)
                 << "，日期 " << rec->date << "，经办人 " << rec->operatorName << "。\n";
            cout << "提示：每项直接回车表示保持原值；此修改不会改变读者当前状态。\n"; string card = input("新证号（回车不变）：");
            string typeText = input("新业务类型（1办证 2挂失 3解挂 4注销，回车不变）："); string date = input("新业务日期 YYYY-MM-DD（回车不变）：");
            string handler = input("新经办人（回车不变）："); BusinessType type = rec->type;
            if (!typeText.empty() && !typeByCode(typeText, type)) {
                cout << "修改失败：业务类型编号无效。\n";
                continue;
            }
            if (card.empty()) card = rec->cardNo;
            if (date.empty()) date = rec->date;
            if (handler.empty()) handler = rec->operatorName;
            string message; bool ok = system.updateRecord(no, card, type, date, handler, message); cout << message << "\n";
            if (ok) {
                const Record* now = system.findRecord(no);
                cout << "修改后记录：" << now->recordNo << " " << now->cardNo << " " << toText(now->type)
                     << " " << now->date << " " << now->operatorName << "。\n";
                autoSave(system, dataDir);
            }
        } else if (choice == "4") {
            string no = input("要删除的记录号：");
            if (system.findRecord(no) == nullptr) {
                cout << "删除失败：未找到记录号 " << no << "。\n";
                continue;
            }
            if (!confirm("确认删除办证记录 " + no + " 吗？(y/N)：")) {
                cout << "已取消删除。\n";
                continue;
            }
            string message; bool ok = system.deleteRecord(no, message); finish(system, dataDir, ok, message);
        } else if (choice == "5") showRecords(system.records());
        else cout << "无效的选择，请重新输入。\n";
    }
}
void printUsage(const char* program) {
    cout << "读者证办理管理系统（C++17 控制台程序）\n"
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
    SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8);
#endif
    string dataDir = "data", override;
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        }
        if (arg == "--data" && i + 1 < argc) dataDir = argv[++i];
        else if (arg == "--today" && i + 1 < argc) {
            override = argv[++i];
            if (!isValidDate(override)) {
                cout << "参数错误：--today 必须是有效的 YYYY-MM-DD 日期。\n";
                return 1;
            }
        } else {
            cout << "参数错误：" << arg << "\n"; printUsage(argv[0]);
            return 1;
        }
    }
    const string today = override.empty() ? currentDate() : override; LibrarySystem system; string message; cout << "\n";
    if (!system.loadFrom(dataDir, message)) {
        cout << message << "\n请检查数据目录，或先放入三个数据文件再启动。\n";
        return 1;
    }
    cout << "============================================================\n"
         << "                 读者证办理管理系统\n"
         << "============================================================\n"
         << "业务日期（系统日期）：" << today << "\n" << message << "\n";
    printMenu();
    try {
        while (true) {
            string choice = input("\n请选择功能（0显示菜单）：");
            if (choice == "0") printMenu();
            else if (choice == "1") doIssue(system, today, dataDir);
            else if (choice == "2" || choice == "3" || choice == "4") doChange(system, choice, today, dataDir);
            else if (choice == "5") doQueryByStatus(system, today);
            else if (choice == "6") doStatistics(system, today);
            else if (choice == "7") doCheckValidity(system, today);
            else if (choice == "8") manageDepartments(system, dataDir);
            else if (choice == "9") manageReaders(system, today, dataDir);
            else if (choice == "10") manageRecords(system, today, dataDir);
            else if (choice == "11") {
                showDepartments(system); showReaders(system, system.readers(), today); showRecords(system.records());
            } else if (choice == "12") {
                string saved;
                if (system.saveTo(dataDir, saved)) {
                    cout << saved << "\n";
                    break;
                }
                cout << saved << "\n";
            } else cout << "无效的选择，请输入菜单中的编号。\n";
        }
    } catch (const InputClosed&) {
        cout << "\n输入已结束，自动保存数据……\n"; string saved;
        if (!system.saveTo(dataDir, saved)) {
            cout << saved << "\n";
            return 1;
        }
        cout << saved << "\n";
    }
    cout << "感谢使用，再见。\n";
    return 0;
}
#endif
