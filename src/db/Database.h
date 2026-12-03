#pragma once
#include "StdAfx.h"
#include "Models.h"
#include "sqlite3.h"

// 数据库单例
class Database
{
public:
    static Database& Instance();

    bool Open(const wstring& dbPath);
    void Close();

    // 初始化表 + 种子数据
    bool InitSchema();

    // ---- 员工 ----
    bool InsertEmployee(const Employee& e);
    bool UpdateEmployee(const Employee& e);
    bool DeleteEmployee(const wstring& empNo);
    vector<Employee> GetAllEmployees();
    bool GetEmployee(const wstring& empNo, Employee& out);
    int  GetEmployeeCount();

    // ---- 人脸样本 ----
    bool SaveFaceSample(const wstring& empNo, const vector<float>& embed);
    vector<FaceSample> GetFaceSamples(const wstring& empNo);
    vector<FaceSample> GetAllFaceSamples();
    int  GetSampleCount(const wstring& empNo);
    bool HasFaceRegistered(const wstring& empNo);

    // ---- 考勤 ----
    bool InsertAttendance(const Attendance& a);
    vector<Attendance> GetAttendanceByDate(const wstring& date);
    vector<Attendance> GetAllAttendance();
    bool HasCheckedToday(const wstring& empNo, const wstring& date);

    // ---- 统计 ----
    int  GetCheckedCountToday(const wstring& date);
    int  GetLateCountToday(const wstring& date);
    int  GetAbsentCountToday(const wstring& date);
    vector<DeptStat> GetDeptStats(const wstring& date);

private:
    Database() : db_(NULL) {}
    ~Database() { Close(); }
    Database(const Database&);
    Database& operator=(const Database&);

    bool Exec(const string& sql);

    sqlite3* db_;
    std::mutex mutex_;
};
