@echo off
cd /d "%~dp0"

set "MINGW=C:\Users\Dell\Desktop\SFML\mingw64"
set "SFML=C:\Users\Dell\Desktop\SFML\SFML-3.1.0"
set "PATH=%MINGW%\bin;%PATH%"

if /i "%~1"=="test" goto testy

if not exist assets\arial.ttf (
    mkdir assets 2>nul
    copy "%WINDIR%\Fonts\arial.ttf" assets\ >nul
)

echo Kompilacja...
g++ -std=c++17 -O2 -I"%SFML%\include" main.cpp game.cpp widok.cpp model.cpp wyniki.cpp -o PowerBreaker.exe -L"%SFML%\lib" -lsfml-graphics -lsfml-window -lsfml-system
if errorlevel 1 goto blad

copy /y "%SFML%\bin\*.dll" . >nul
for %%f in (libstdc++-6 libgcc_s_seh-1 libwinpthread-1) do copy /y "%MINGW%\bin\%%f.dll" . >nul

PowerBreaker.exe
exit /b

:testy
echo Kompilacja testow...
g++ -std=c++17 -O2 testy.cpp model.cpp wyniki.cpp -o testy.exe
if errorlevel 1 goto blad
testy.exe
pause
exit /b

:blad
echo Blad kompilacji.
pause
exit /b 1
