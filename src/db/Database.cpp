#include "StdAfx.h"
#include "Database.h"
#include "Common.h"

// 编码转换简写
static string W2U(const wstring& s) { return Util::W2U(s); }
static wstring U2W(const string& s) { return Util::U2W(s); }

Database& Database::Instance()
{
    static Database inst;
    return inst;
}

bool Database::Open(const wstring& dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (db_) return true;
    int rc = sqlite3_open16(dbPath.c_str(), &db_);
    if (rc != SQLITE_OK) {
        Close();
        return false;
    }
    return true;
}

void Database::Close()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (db_) {
        sqlite3_close(db_);
        db_ = NULL;
    }
}

bool Database::Exec(const string& sql)
{
    char* err = NULL;
    int rc = sqlite3_exec(db_, sql.c_str(), NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        if (err) sqlite3_free(err);
        return false;
    }
    return true;
}

bool Database::InitSchema()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!db_) return false;

    // 员工表
    if (!Exec("CREATE TABLE IF NOT EXISTS employee ("
              "emp_no TEXT PRIMARY KEY, name TEXT, dept TEXT, position TEXT, "
              "phone TEXT, face_registered INTEGER DEFAULT 0, create_time TEXT);")) return false;

    // 人脸样本表：embed 以 float32 blob 存储
    if (!Exec("CREATE TABLE IF NOT EXISTS face_sample ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, emp_no TEXT, "
              "dim INTEGER, embed BLOB, create_time TEXT);")) return false;

    // 考勤表
    if (!Exec("CREATE TABLE IF NOT EXISTS attendance ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, emp_no TEXT, name TEXT, dept TEXT, "
              "date TEXT, time TEXT, status TEXT);")) return false;

    // 种子数据（仅在空表时插入）
    sqlite3_stmt* stmt = NULL;
    sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM employee;", -1, &stmt, NULL);
    int count = 0;
    if (stmt && sqlite3_step(stmt) == SQLITE_ROW) count = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);

    if (count == 0) {
        struct Seed { const char* no; const char* name; const char* dept; const char* pos; const char* phone; };
        Seed seeds[] = {
            {"T2024018", "李娜", "研发部", "软件工程师", "13800138018"},
            {"T2024021", "王强", "市场部", "市场专员",   "13800138021"},
            {"T2024035", "赵敏", "人事部", "人事专员",   "13800138035"},
            {"T2024042", "赵杰", "财务部", "会计",       "13800138042"},
            {"T2024050", "刘洋", "运营部", "运营专员",   "13800138050"},
            {"T2024031", "张伟", "研发部", "技术总监",   "13800138031"},
        };
        for (const auto& s : seeds) {
            string sql = "INSERT INTO employee(emp_no,name,dept,position,phone,create_time) VALUES('";
            sql += s.no; sql += "','"; sql += s.name; sql += "','"; sql += s.dept;
            sql += "','"; sql += s.pos; sql += "','"; sql += s.phone;
            sql += "',datetime('now'));";
            Exec(sql);
        }
    }
    return true;
}

bool Database::InsertEmployee(const Employee& e)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "INSERT OR REPLACE INTO employee(emp_no,name,dept,position,phone,create_time) VALUES(?,?,?,?,?,?);";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    string no = W2U(e.emp_no), nm = W2U(e.name), dp = W2U(e.dept), ps = W2U(e.position), ph = W2U(e.phone), ct = W2U(e.create_time);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, nm.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, dp.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, ps.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, ph.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, ct.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::UpdateEmployee(const Employee& e)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "UPDATE employee SET name=?,dept=?,position=?,phone=? WHERE emp_no=?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    string nm = W2U(e.name), dp = W2U(e.dept), ps = W2U(e.position), ph = W2U(e.phone), no = W2U(e.emp_no);
    sqlite3_bind_text(stmt, 1, nm.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, dp.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, ps.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, ph.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, no.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::DeleteEmployee(const wstring& empNo)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "DELETE FROM employee WHERE emp_no=?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    string no = W2U(empNo);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    // 同时删除人脸样本
    sqlite3_stmt* s2 = NULL;
    sqlite3_prepare_v2(db_, "DELETE FROM face_sample WHERE emp_no=?;", -1, &s2, NULL);
    sqlite3_bind_text(s2, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(s2);
    sqlite3_finalize(s2);
    return ok;
}

vector<Employee> Database::GetAllEmployees()
{
    vector<Employee> out;
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    if (sqlite3_prepare_v2(db_, "SELECT emp_no,name,dept,position,phone,face_registered,create_time FROM employee ORDER BY emp_no;", -1, &stmt, NULL) != SQLITE_OK) return out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Employee e;
        const unsigned char* p = NULL;
        p = sqlite3_column_text(stmt, 0); e.emp_no = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 1); e.name = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 2); e.dept = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 3); e.position = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 4); e.phone = p ? U2W((const char*)p) : L"";
        e.face_registered = sqlite3_column_int(stmt, 5) != 0;
        p = sqlite3_column_text(stmt, 6); e.create_time = p ? U2W((const char*)p) : L"";
        out.push_back(e);
    }
    sqlite3_finalize(stmt);
    return out;
}

bool Database::GetEmployee(const wstring& empNo, Employee& out)
{
    auto all = GetAllEmployees();
    for (const auto& e : all) if (e.emp_no == empNo) { out = e; return true; }
    return false;
}

int Database::GetEmployeeCount()
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM employee;", -1, &stmt, NULL);
    int c = 0;
    if (stmt && sqlite3_step(stmt) == SQLITE_ROW) c = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return c;
}

bool Database::SaveFaceSample(const wstring& empNo, const vector<float>& embed)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "INSERT INTO face_sample(emp_no,dim,embed,create_time) VALUES(?,?,?,datetime('now'));";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    string no = W2U(empNo);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, (int)embed.size());
    sqlite3_bind_blob(stmt, 3, embed.data(), (int)(embed.size() * sizeof(float)), SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    if (ok) {
        sqlite3_stmt* s2 = NULL;
        sqlite3_prepare_v2(db_, "UPDATE employee SET face_registered=1 WHERE emp_no=?;", -1, &s2, NULL);
        sqlite3_bind_text(s2, 1, no.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(s2);
        sqlite3_finalize(s2);
    }
    return ok;
}

vector<FaceSample> Database::GetFaceSamples(const wstring& empNo)
{
    vector<FaceSample> out;
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "SELECT emp_no,dim,embed,create_time FROM face_sample WHERE emp_no=?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return out;
    string no = W2U(empNo);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        FaceSample s;
        const unsigned char* p = sqlite3_column_text(stmt, 0);
        s.emp_no = p ? U2W((const char*)p) : L"";
        int dim = sqlite3_column_int(stmt, 1);
        const void* blob = sqlite3_column_blob(stmt, 2);
        if (blob && dim > 0) {
            const float* f = (const float*)blob;
            s.embed.assign(f, f + dim);
        }
        p = sqlite3_column_text(stmt, 3);
        s.create_time = p ? U2W((const char*)p) : L"";
        out.push_back(s);
    }
    sqlite3_finalize(stmt);
    return out;
}

vector<FaceSample> Database::GetAllFaceSamples()
{
    vector<FaceSample> out;
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "SELECT emp_no,dim,embed,create_time FROM face_sample;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        FaceSample s;
        const unsigned char* p = sqlite3_column_text(stmt, 0);
        s.emp_no = p ? U2W((const char*)p) : L"";
        int dim = sqlite3_column_int(stmt, 1);
        const void* blob = sqlite3_column_blob(stmt, 2);
        if (blob && dim > 0) {
            const float* f = (const float*)blob;
            s.embed.assign(f, f + dim);
        }
        p = sqlite3_column_text(stmt, 3);
        s.create_time = p ? U2W((const char*)p) : L"";
        out.push_back(s);
    }
    sqlite3_finalize(stmt);
    return out;
}

int Database::GetSampleCount(const wstring& empNo)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM face_sample WHERE emp_no=?;", -1, &stmt, NULL);
    string no = W2U(empNo);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    int c = 0;
    if (stmt && sqlite3_step(stmt) == SQLITE_ROW) c = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return c;
}

bool Database::HasFaceRegistered(const wstring& empNo)
{
    return GetSampleCount(empNo) > 0;
}

bool Database::InsertAttendance(const Attendance& a)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "INSERT INTO attendance(emp_no,name,dept,date,time,status) VALUES(?,?,?,?,?,?);";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    string no = W2U(a.emp_no), nm = W2U(a.name), dp = W2U(a.dept), dt = W2U(a.date), tm = W2U(a.time), st = W2U(a.status);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, nm.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, dp.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, dt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, tm.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, st.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

vector<Attendance> Database::GetAttendanceByDate(const wstring& date)
{
    vector<Attendance> out;
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "SELECT id,emp_no,name,dept,date,time,status FROM attendance WHERE date=? ORDER BY time;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return out;
    string dt = W2U(date);
    sqlite3_bind_text(stmt, 1, dt.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Attendance a;
        a.id = sqlite3_column_int(stmt, 0);
        const unsigned char* p = NULL;
        p = sqlite3_column_text(stmt, 1); a.emp_no = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 2); a.name = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 3); a.dept = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 4); a.date = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 5); a.time = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 6); a.status = p ? U2W((const char*)p) : L"";
        out.push_back(a);
    }
    sqlite3_finalize(stmt);
    return out;
}

vector<Attendance> Database::GetAllAttendance()
{
    vector<Attendance> out;
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    if (sqlite3_prepare_v2(db_, "SELECT id,emp_no,name,dept,date,time,status FROM attendance ORDER BY date,time;", -1, &stmt, NULL) != SQLITE_OK) return out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Attendance a;
        a.id = sqlite3_column_int(stmt, 0);
        const unsigned char* p = NULL;
        p = sqlite3_column_text(stmt, 1); a.emp_no = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 2); a.name = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 3); a.dept = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 4); a.date = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 5); a.time = p ? U2W((const char*)p) : L"";
        p = sqlite3_column_text(stmt, 6); a.status = p ? U2W((const char*)p) : L"";
        out.push_back(a);
    }
    sqlite3_finalize(stmt);
    return out;
}

bool Database::HasCheckedToday(const wstring& empNo, const wstring& date)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM attendance WHERE emp_no=? AND date=?;", -1, &stmt, NULL);
    string no = W2U(empNo), dt = W2U(date);
    sqlite3_bind_text(stmt, 1, no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, dt.c_str(), -1, SQLITE_TRANSIENT);
    int c = 0;
    if (stmt && sqlite3_step(stmt) == SQLITE_ROW) c = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return c > 0;
}

int Database::GetCheckedCountToday(const wstring& date)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    sqlite3_prepare_v2(db_, "SELECT COUNT(DISTINCT emp_no) FROM attendance WHERE date=?;", -1, &stmt, NULL);
    string dt = W2U(date);
    sqlite3_bind_text(stmt, 1, dt.c_str(), -1, SQLITE_TRANSIENT);
    int c = 0;
    if (stmt && sqlite3_step(stmt) == SQLITE_ROW) c = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return c;
}

int Database::GetLateCountToday(const wstring& date)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM attendance WHERE date=? AND status='迟到';", -1, &stmt, NULL);
    string dt = W2U(date);
    sqlite3_bind_text(stmt, 1, dt.c_str(), -1, SQLITE_TRANSIENT);
    int c = 0;
    if (stmt && sqlite3_step(stmt) == SQLITE_ROW) c = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return c;
}

int Database::GetAbsentCountToday(const wstring& date)
{
    int total = GetEmployeeCount();
    return total - GetCheckedCountToday(date);
}

vector<DeptStat> Database::GetDeptStats(const wstring& date)
{
    vector<DeptStat> out;
    std::lock_guard<std::mutex> lock(mutex_);
    sqlite3_stmt* stmt = NULL;
    const char* sql = "SELECT e.dept, COUNT(e.emp_no), "
                      "(SELECT COUNT(*) FROM attendance a WHERE a.dept=e.dept AND a.date=?) "
                      "FROM employee e GROUP BY e.dept ORDER BY e.dept;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK) return out;
    string dt = W2U(date);
    sqlite3_bind_text(stmt, 1, dt.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        DeptStat d;
        const unsigned char* p = sqlite3_column_text(stmt, 0);
        d.dept = p ? U2W((const char*)p) : L"";
        d.total = sqlite3_column_int(stmt, 1);
        d.present = sqlite3_column_int(stmt, 2);
        out.push_back(d);
    }
    sqlite3_finalize(stmt);
    return out;
}
