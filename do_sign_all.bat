@echo off
for /R %%f in (build32\Release\*.exe build32\Release\*.dll build32\Release\*.ime build64\Release\*.exe build64\Release\*.dll build64\Release\*.ime mzimeja*-setup.exe) do (
	echo "%%~ff" | findstr /I /C:"\CMakeFiles\" /C:"\.git\" /C:"\.vs\" >NUL
	if errorlevel 1 (
		call ..\do_sign.bat "%%~ff"
	)
)
