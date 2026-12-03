@echo off
setlocal EnableExtensions

set "VCROOT=C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/MSVC/14.44.35207"
set "SDKROOT=C:/Program Files (x86)/Windows Kits/10"
set "SDKVER=10.0.26100.0"
set "SDKINCLUDE=%SDKROOT%/Include/%SDKVER%"
set "SDKLIB=%SDKROOT%/Lib/%SDKVER%"
set "SDKBIN=%SDKROOT%/bin/%SDKVER%/x64"
set "QTBIN=E:/Qt/5.15.2/msvc2019_64/bin"

set "PATH=%QTBIN%;%VCROOT%/bin/Hostx64/x64;%SDKBIN%;%PATH%"
set "INCLUDE=%VCROOT%/include;%VCROOT%/atlmfc/include;%SDKINCLUDE%/ucrt;%SDKINCLUDE%/shared;%SDKINCLUDE%/um;%SDKINCLUDE%/winrt;%SDKINCLUDE%/cppwinrt"
set "LIB=%VCROOT%/lib/x64;%VCROOT%/atlmfc/lib/x64;%SDKLIB%/ucrt/x64;%SDKLIB%/um/x64;%SDKLIB%/winrt/x64"

windeployqt --release --no-compiler-runtime --no-translations "H:\mygithub\face_qt\bin\FaceAttendanceQt.exe"
