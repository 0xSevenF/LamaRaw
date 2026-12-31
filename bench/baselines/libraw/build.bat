@echo off
rem Builds two LibRaw baseline tools from LibRaw 0.22.3 built from source (see build_libraw.sh):
rem   bin\libraw_st_baseline.exe  - LibRaw without OpenMP (single-threaded)
rem   bin\libraw_omp_baseline.exe - LibRaw with OpenMP (-fopenmp -DLIBRAW_FORCE_OPENMP)
rem Both link LibRaw statically; the OpenMP one needs libgomp-1.dll from MSYS2 mingw64\bin.
setlocal
set PATH=C:\msys64\mingw64\bin;%PATH%
cd /d "%~dp0"
if not exist bin mkdir bin
if not exist lib\st\libraw.a call "%~dp0build_libraw.bat"
if not exist lib\omp\libraw.a call "%~dp0build_libraw.bat"
g++ -O3 -march=x86-64-v3 -DLIBRAW_NODLL -DDECODER_LABEL=\"libraw-st\" -I lib\st\include -o bin\libraw_st_baseline.exe libraw_baseline.c lib\st\libraw.a -ljpeg -lz -llcms2 -lws2_32 -static-libgcc -static-libstdc++
if errorlevel 1 (echo single-thread build failed & exit /b 1)
g++ -O3 -march=x86-64-v3 -DLIBRAW_NODLL -fopenmp -DDECODER_LABEL=\"libraw-omp\" -I lib\omp\include -o bin\libraw_omp_baseline.exe libraw_baseline.c lib\omp\libraw.a -ljpeg -lz -llcms2 -lws2_32 -static-libgcc -static-libstdc++
if errorlevel 1 (echo openmp build failed & exit /b 1)
copy /y C:\msys64\mingw64\bin\libgomp-1.dll bin\ >nul
echo built bin\libraw_st_baseline.exe and bin\libraw_omp_baseline.exe
