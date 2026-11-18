@echo off

setlocal

set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
set "DEPS=%~dp0..\..\deps"
set "BOOST=%DEPS%\packages"
set "BV=vc141-mt-s-x64-1_72.lib"

if not exist "%VCVARS%" (
    echo KLAIDA: nerastas vcvars64.bat. Pataisykite kelia siame faile.
    exit /b 1
)

if not exist "%DEPS%\lbs-v3\bin\x64\Release\v143\static\libbitcoin-system.lib" (
    echo KLAIDA: libbitcoin-system.lib nerasta. Pirma sukompiliuokite bibliotekaa.
    exit /b 1
)

call "%VCVARS%" >nul

if not exist build\obj mkdir build\obj

cl /std:c++14 /O2 /EHsc /W4 /MT /nologo ^
   /D BC_STATIC /D BOOST_ALL_NO_LIB /D WITH_ICU ^
   /D WIN32_LEAN_AND_MEAN /D NOMINMAX /D _WIN32_WINNT=0x0600 ^
   /I. ^
   /I"%DEPS%\lbs-v3\include" ^
   /I"%BOOST%\boost.1.72.0.0\lib\native\include" ^
   /Fe:build\merkle.exe ^
   /Fo:build\obj\ ^
   src\impl\merkle\merkle.cpp src\app\main\main.cpp ^
   /link ^
   /LIBPATH:"%DEPS%\lbs-v3\bin\x64\Release\v143\static" ^
   /LIBPATH:"%DEPS%\boost-link" ^
   /LIBPATH:"%BOOST%\boost_atomic-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_chrono-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_date_time-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_filesystem-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_iostreams-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_locale-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_log-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_log_setup-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_program_options-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_regex-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_system-vc141.1.72.0.0\lib\native" ^
   /LIBPATH:"%BOOST%\boost_thread-vc141.1.72.0.0\lib\native" ^
   libbitcoin-system.lib ^
   secp256k1-x64-v141-mt-s-0_1_0_19.static.lib ^
   libboost_atomic-%BV% ^
   libboost_chrono-%BV% ^
   libboost_date_time-%BV% ^
   libboost_filesystem-%BV% ^
   libboost_iostreams-%BV% ^
   libboost_locale-%BV% ^
   libboost_log-%BV% ^
   libboost_log_setup-%BV% ^
   libboost_program_options-%BV% ^
   libboost_regex-%BV% ^
   libboost_system-%BV% ^
   libboost_thread-%BV% ^
   bcrypt.lib ws2_32.lib advapi32.lib

if errorlevel 1 (
    echo KLAIDA: kompiliavimas nepavyko.
    exit /b 1
)

echo Sukompiliuota: build\merkle.exe
endlocal
