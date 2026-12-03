# -*- coding: utf-8 -*-
"""生成 VS2022 工程 (.sln / .vcxproj)，供 VS 直接打开、F5 调试。

工程文件全部输出到 build_vs/ 目录，源码、资源、bin 仍引用上一级目录。
用法: python generate_vs_project.py
"""
import os
import subprocess
import sys
import uuid

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, "src")
OUT = os.path.join(ROOT, "build_vs")          # sln / vcxproj 的输出目录
GEN_REL = "generated"                         # moc 生成目录，相对 OUT
GEN_DIR = os.path.join(OUT, GEN_REL)
os.makedirs(GEN_DIR, exist_ok=True)

# 工程文件在 build_vs 子目录里，源码/资源都在上一级，统一加 "..\\"
UP = "..\\"

def P(p):
    """相对 ROOT 的 windows 路径 -> 相对 vcxproj 所在目录(build_vs) 的路径"""
    return UP + p

QT_ROOT = "E:\\Qt\\5.15.2\\msvc2019_64"
SDK_INC = [
    "3dparty\\sqlite",
    "3dparty\\face_sdk\\include",
]
SRC_INC = ["src", "src\\core", "src\\db", "src\\face", "src\\ui", "src\\ui\\dialogs"]

# 所有 .cpp，按目录分组（路径相对 ROOT）
cpp_groups = {
    "src": ["src\\main.cpp"],
    "src\\core": ["src\\core\\AppManager.cpp", "src\\core\\Common.cpp"],
    "src\\db": ["src\\db\\Database.cpp"],
    "src\\face": ["src\\face\\CameraCapture.cpp", "src\\face\\FaceEngine.cpp"],
    "src\\ui": [
        "src\\ui\\ChartWidget.cpp", "src\\ui\\ClockPage.cpp", "src\\ui\\EmployeePage.cpp",
        "src\\ui\\EnrollPage.cpp", "src\\ui\\MainWindow.cpp", "src\\ui\\NavButton.cpp",
        "src\\ui\\NodeManager.cpp", "src\\ui\\ReportPage.cpp", "src\\ui\\SettingPage.cpp",
        "src\\ui\\SwitchButton.cpp", "src\\ui\\Theme.cpp", "src\\ui\\VideoWidget.cpp",
    ],
    "src\\ui\\dialogs": [
        "src\\ui\\dialogs\\AttendanceDetailDialog.cpp", "src\\ui\\dialogs\\DateFilterDialog.cpp",
        "src\\ui\\dialogs\\DeptFilterDialog.cpp", "src\\ui\\dialogs\\EmployeeAddDialog.cpp",
    ],
    "3dparty\\sqlite": ["3dparty\\sqlite\\sqlite3.c"],
}
all_cpp = [p for group in cpp_groups.values() for p in group]

# 含 Q_OBJECT 的头文件 -> moc 输出
moc_headers = []
for dirpath, _, files in os.walk(SRC):
    for f in files:
        if f.endswith(".h"):
            full = os.path.join(dirpath, f)
            with open(full, encoding="utf-8", errors="ignore") as fp:
                if "Q_OBJECT" in fp.read():
                    rel = os.path.relpath(full, ROOT).replace("/", "\\")
                    moc_headers.append(rel)
moc_headers.sort()

def moc_out(h):
    # src/ui/ClockPage.h -> moc_ClockPage.cpp（输出到 build_vs/generated）
    d, name = os.path.split(h)
    return "moc_" + os.path.splitext(name)[0] + ".cpp"

# 预处理：用 moc.exe 预先生成所有 moc_*.cpp，避免 VS IDE 依赖 CustomBuild
MOC_EXE = os.path.join(QT_ROOT, "bin", "moc.exe")
for h in moc_headers:
    out = os.path.join(GEN_DIR, moc_out(h))
    src = os.path.join(ROOT, h)
    subprocess.check_call([MOC_EXE, src, "-o", out],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
print("moc 预生成完成:", len(moc_headers), "个文件")

GUID = "{" + str(uuid.uuid5(uuid.NAMESPACE_DNS, "face_qt_vcxproj")).upper() + "}"

def inc_dirs(config):
    dirs = [P(d) for d in SRC_INC + SDK_INC] + [
        os.path.join(QT_ROOT, "include").replace("/", "\\"),
        os.path.join(QT_ROOT, "include", "QtCore").replace("/", "\\"),
        os.path.join(QT_ROOT, "include", "QtGui").replace("/", "\\"),
        os.path.join(QT_ROOT, "include", "QtWidgets").replace("/", "\\"),
    ]
    return ";".join(dirs + ["$(IncludePath)"])

def lib_dirs():
    qtlib = os.path.join(QT_ROOT, "lib").replace("/", "\\")
    return qtlib + ";" + P("3dparty\\face_sdk\\lib") + ";$(LibraryPath)"

def libs(config):
    suffix = "d" if config == "Debug" else ""
    entry = "qtmaind.lib" if suffix else "qtmain.lib"
    qt = ["Qt5Core%s.lib" % suffix, "Qt5Gui%s.lib" % suffix, "Qt5Widgets%s.lib" % suffix,
          entry]
    native = ["facedetect.lib", "comctl32.lib", "gdi32.lib", "gdiplus.lib", "user32.lib",
              "ole32.lib", "oleaut32.lib", "uuid.lib", "shell32.lib", "strmiids.lib"]
    return ";".join(qt + native + ["%(AdditionalDependencies)"])

def defines(config):
    d = ["UNICODE", "_UNICODE", "WIN32", "_WINDOWS", "_CRT_SECURE_NO_WARNINGS", "NOMINMAX"]
    if config == "Debug":
        d.append("_DEBUG")
    else:
        d.append("NDEBUG")
    return ";".join(d)

# ---------------- vcxproj ----------------
lines = []
lines.append('<?xml version="1.0" encoding="utf-8"?>')
lines.append('<Project DefaultTargets="Build" ToolsVersion="17.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
lines.append('  <ItemGroup Label="ProjectConfigurations">')
for cfg in ["Debug", "Release"]:
    lines.append('    <ProjectConfiguration Include="%s|x64">' % cfg)
    lines.append('      <Configuration>%s</Configuration>' % cfg)
    lines.append('      <Platform>x64</Platform>')
    lines.append('    </ProjectConfiguration>')
lines.append('  </ItemGroup>')
lines.append('  <PropertyGroup Label="Globals">')
lines.append('    <ProjectGuid>%s</ProjectGuid>' % GUID)
lines.append('    <Keyword>Win32Proj</Keyword>')
lines.append('    <RootNamespace>FaceAttendanceQt</RootNamespace>')
lines.append('    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>')
lines.append('  </PropertyGroup>')
lines.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />')
for cfg in ["Debug", "Release"]:
    lines.append('  <PropertyGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s|x64\'" Label="Configuration">' % cfg)
    lines.append('    <ConfigurationType>Application</ConfigurationType>')
    lines.append('    <UseDebugLibraries>%s</UseDebugLibraries>' % ("true" if cfg == "Debug" else "false"))
    lines.append('    <PlatformToolset>v143</PlatformToolset>')
    lines.append('    <CharacterSet>Unicode</CharacterSet>')
    lines.append('    <WholeProgramOptimization>false</WholeProgramOptimization>')
    lines.append('  </PropertyGroup>')
lines.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />')
lines.append('  <ImportGroup Label="ExtensionSettings" />')
lines.append('  <ImportGroup Label="PropertySheets">')
lines.append('    <Import Project="$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props" Condition="exists(\'$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props\')" Label="LocalAppDataPlatform" />')
lines.append('  </ImportGroup>')
lines.append('  <PropertyGroup Label="UserMacros" />')

# 各配置全局属性：工程文件在 build_vs，bin 在上一级
for cfg in ["Debug", "Release"]:
    lines.append('  <PropertyGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s|x64\'">' % cfg)
    lines.append('    <OutDir>$(ProjectDir)..\\bin\\</OutDir>')
    lines.append('    <IntDir>$(ProjectDir)obj\\$(Configuration)\\</IntDir>')
    lines.append('    <TargetName>FaceAttendanceQt</TargetName>')
    lines.append('    <LocalDebuggerWorkingDirectory>$(ProjectDir)..\\bin\\</LocalDebuggerWorkingDirectory>')
    lines.append('  </PropertyGroup>')

# ItemDefinitionGroup: 编译 & 链接
postbuild = ('echo Deploying resources... '
             '&amp; xcopy /Y /E /I /Q "$(ProjectDir)..\\skin" "$(TargetDir)skin" &gt;nul '
             '&amp; xcopy /Y /Q "$(ProjectDir)..\\app.ico" "$(TargetDir)" &gt;nul '
             '&amp; xcopy /Y /Q "$(ProjectDir)..\\3dparty\\face_sdk\\bin\\*.dll" "$(TargetDir)" &gt;nul '
             '&amp; if not exist "$(TargetDir)models" mkdir "$(TargetDir)models" '
             '&amp; xcopy /Y /Q "$(ProjectDir)..\\3dparty\\face_sdk\\models\\*.gguf" "$(TargetDir)models" &gt;nul')
for cfg in ["Debug", "Release"]:
    lines.append('  <ItemDefinitionGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s|x64\'">' % cfg)
    lines.append('    <ClCompile>')
    lines.append('      <WarningLevel>Level3</WarningLevel>')
    lines.append('      <SDLCheck>true</SDLCheck>')
    lines.append('      <PreprocessorDefinitions>%s;%%(PreprocessorDefinitions)</PreprocessorDefinitions>' % defines(cfg))
    lines.append('      <AdditionalIncludeDirectories>%s</AdditionalIncludeDirectories>' % inc_dirs(cfg))
    lines.append('      <LanguageStandard>stdcpp14</LanguageStandard>')
    lines.append('      <AdditionalOptions>/utf-8 /MP</AdditionalOptions>')
    if cfg == "Debug":
        lines.append('      <Optimization>Disabled</Optimization>')
        lines.append('      <RuntimeLibrary>MultiThreadedDebugDLL</RuntimeLibrary>')
    else:
        lines.append('      <Optimization>MaxSpeed</Optimization>')
        lines.append('      <RuntimeLibrary>MultiThreadedDLL</RuntimeLibrary>')
    lines.append('    </ClCompile>')
    lines.append('    <Link>')
    lines.append('      <SubSystem>Windows</SubSystem>')
    lines.append('      <GenerateDebugInformation>true</GenerateDebugInformation>')
    lines.append('      <AdditionalLibraryDirectories>%s</AdditionalLibraryDirectories>' % lib_dirs())
    lines.append('      <AdditionalDependencies>%s</AdditionalDependencies>' % libs(cfg))
    lines.append('    </Link>')
    lines.append('    <PostBuildEvent>')
    lines.append('      <Command>%s</Command>' % postbuild)
    lines.append('    </PostBuildEvent>')
    lines.append('  </ItemDefinitionGroup>')

# 源文件
lines.append('  <ItemGroup>')
for p in all_cpp:
    lines.append('    <ClCompile Include="%s" />' % P(p))
for h in moc_headers:
    lines.append('    <ClCompile Include="%s\\%s">' % (GEN_REL, moc_out(h)))
    lines.append('      <PrecompiledHeader>NotUsing</PrecompiledHeader>')
    lines.append('    </ClCompile>')
lines.append('  </ItemGroup>')

# 头文件（moc 已在生成阶段预处理，这里不需要任何 CustomBuild 规则）
lines.append('  <ItemGroup>')
all_headers = []
for dirpath, _, files in os.walk(SRC):
    for f in files:
        if f.endswith(".h"):
            all_headers.append(os.path.relpath(os.path.join(dirpath, f), ROOT).replace("/", "\\"))
all_headers.sort()
for h in all_headers:
    lines.append('    <ClInclude Include="%s" />' % P(h))
lines.append('  </ItemGroup>')

# 资源
lines.append('  <ItemGroup>')
lines.append('    <ResourceCompile Include="%s" />' % P("app.rc"))
lines.append('  </ItemGroup>')

lines.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />')
lines.append('  <ImportGroup Label="ExtensionTargets" />')
lines.append('</Project>')

with open(os.path.join(OUT, "FaceAttendanceQt.vcxproj"), "w", encoding="utf-8") as fp:
    fp.write("\n".join(lines))

# ---------------- filters ----------------
flines = []
flines.append('<?xml version="1.0" encoding="utf-8"?>')
flines.append('<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
flines.append('  <ItemGroup>')
for g in cpp_groups:
    flines.append('    <Filter Include="%s">' % g)
    uid = str(uuid.uuid5(uuid.NAMESPACE_DNS, "filter_" + g)).upper()
    flines.append('      <UniqueIdentifier>{%s}</UniqueIdentifier>' % uid)
    flines.append('    </Filter>')
flines.append('    <Filter Include="GeneratedFiles">')
flines.append('      <UniqueIdentifier>{%s}</UniqueIdentifier>' % str(uuid.uuid5(uuid.NAMESPACE_DNS, "filter_gen")).upper())
flines.append('    </Filter>')
flines.append('  </ItemGroup>')
flines.append('  <ItemGroup>')
for g, ps in cpp_groups.items():
    for p in ps:
        flines.append('    <ClCompile Include="%s"><Filter>%s</Filter></ClCompile>' % (P(p), g))
for h in moc_headers:
    flines.append('    <ClCompile Include="%s\\%s"><Filter>GeneratedFiles</Filter></ClCompile>' % (GEN_REL, moc_out(h)))
flines.append('  </ItemGroup>')
flines.append('  <ItemGroup>')
for h in all_headers:
    flines.append('    <ClInclude Include="%s" />' % P(h))
flines.append('  </ItemGroup>')
flines.append('  <ItemGroup>')
flines.append('    <ResourceCompile Include="%s" />' % P("app.rc"))
flines.append('  </ItemGroup>')
flines.append('</Project>')
with open(os.path.join(OUT, "FaceAttendanceQt.vcxproj.filters"), "w", encoding="utf-8") as fp:
    fp.write("\n".join(flines))

# ---------------- sln ----------------
slines = []
slines.append('Microsoft Visual Studio Solution File, Format Version 12.00')
slines.append('# Visual Studio Version 17')
slines.append('VisualStudioVersion = 17.0.31903.59')
slines.append('MinimumVisualStudioVersion = 10.0.40219.1')
slines.append('Project("{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}") = "FaceAttendanceQt", "FaceAttendanceQt.vcxproj", "%s"' % GUID)
slines.append('EndProject')
slines.append('Global')
slines.append('\tGlobalSection(SolutionConfigurationPlatforms) = preSolution')
slines.append('\t\tDebug|x64 = Debug|x64')
slines.append('\t\tRelease|x64 = Release|x64')
slines.append('\tEndGlobalSection')
slines.append('\tGlobalSection(ProjectConfigurationPlatforms) = postSolution')
for cfg in ["Debug", "Release"]:
    slines.append('\t\t%s.%s|x64.ActiveCfg = %s|x64' % (GUID, cfg, cfg))
    slines.append('\t\t%s.%s|x64.Build.0 = %s|x64' % (GUID, cfg, cfg))
slines.append('\tEndGlobalSection')
slines.append('\tGlobalSection(SolutionProperties) = preSolution')
slines.append('\t\tHideSolutionNode = FALSE')
slines.append('\tEndGlobalSection')
slines.append('EndGlobal')
# newline="" 禁止 Python 自动把 \n 转成 \r\n，避免产生 \r\r\n 导致 VS 无法解析
with open(os.path.join(OUT, "FaceAttendanceQt.sln"), "w", encoding="utf-8", newline="") as fp:
    fp.write("\r\n".join(slines) + "\r\n")

print("已生成:")
print("  ", os.path.join(OUT, "FaceAttendanceQt.sln"))
print("  ", os.path.join(OUT, "FaceAttendanceQt.vcxproj"))
print("   moc 头文件:", len(moc_headers), " 源文件:", len(all_cpp))
