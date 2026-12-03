#pragma once
#include "StdAfx.h"

// 员工
struct Employee
{
    wstring emp_no;      // 工号
    wstring name;        // 姓名
    wstring dept;        // 部门
    wstring position;    // 岗位
    wstring phone;       // 手机号
    bool    face_registered = false;
    wstring create_time;
};

// 考勤记录
struct Attendance
{
    int     id = 0;
    wstring emp_no;
    wstring name;
    wstring dept;
    wstring date;        // yyyy-MM-dd
    wstring time;        // HH:mm:ss
    wstring status;      // 正常 / 迟到 / 早退 / 缺勤
};

// 人脸样本
struct FaceSample
{
    wstring emp_no;
    vector<float> embed;
    wstring create_time;
};

// 部门统计
struct DeptStat
{
    wstring dept;
    int total = 0;
    int present = 0;
};
