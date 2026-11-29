@echo off
g++ frontend.cpp backend.cpp -o LibraryManagement.exe
if errorlevel 1 pause & exit /b
LibraryManagement.exe
