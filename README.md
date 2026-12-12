# University Room Finder
Windows prerequisites: Git, CMake, Visual Studio Build Tools with Desktop development with C++, and VS Code C/C++ + CMake Tools extensions.
In PowerShell, install vcpkg once:
```
git clone https://github.com/microsoft/vcpkg C:\vcpkg
& C:\vcpkg\bootstrap-vcpkg.bat
```
Open this project folder in VS Code and run in its PowerShell terminal:
```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows -A x64
cmake --build build --config Release
.\build\Release\RoomFinder.exe
```
Open http://localhost:8080 in your browser. Run from the project root so frontend files resolve. No Live Server needed. Ctrl+C stops server. First configure requires internet for dependencies.

Demo: register student 1 and 2. Set First Available, reserve capacity 15 for student 1 (room 101). Subscribe student 2 to room 101. Cancel the reservation using student 1; student 2 receives an alert. Set Best Fit and reserve capacity 15; room 201 is selected.

Singleton, Strategy and Observer are retained from original code. Data is in memory, resets on restart. Local classroom demo only: no authentication or database; all student records visible. Server binds to loopback only. Windows build has not been verified in the authoring environment.

## Final checks
With all rooms available, capacity 10 selects room 101 using First Available and room 201 using Best Fit. Cancel between tests. Try duplicate IDs, capacity 60, and cancellation by another student. These are expected results, not recorded test results.
