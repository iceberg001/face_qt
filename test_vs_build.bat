@echo off
setlocal EnableExtensions
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
set "https_proxy="
set "http_proxy="
set "no_proxy="
msbuild "H:\mygithub\face_qt\build_vs\FaceAttendanceQt.sln" /p:Configuration=Release /p:Platform=x64 /m
