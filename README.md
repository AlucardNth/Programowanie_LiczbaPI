Instrukcja:

1.
mkdir x64\Release
cl /O2 /std:c++17 /EHsc /Fe:x64\Release\Program.exe main.cpp

2.
.\x64\Release\Program.exe 100000000 4

3.
python benchmark.py


