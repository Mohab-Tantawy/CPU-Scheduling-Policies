CC373 - Lab 6: CPU Scheduling
Files
`main.cpp`: C++ implementation of the scheduling algorithms.
`Makefile`: builds the program and creates an executable named `lab6`.
Compile
Open a terminal in this folder and run:
```bash
make
```
You can also compile manually:
```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o lab6
```
Run
The program reads input from standard input:
```bash
./lab6 < input.txt
```
The first line must be `trace` or `stats`. The second line contains the policy numbers, for example:
```text
trace
1,2-3,3,4,5,6,7,8-1
20
3
A,0,5
B,2,3
C,4,2
```
Policy numbers:
FCFS
RR (write the quantum after a dash, e.g. `2-4`)
SPN
SRT
HRRN
FB-1
FB-2i
Aging (write the quantum after a dash, e.g. `8-1`)
Important note
The supplied PDF explains the input and the meaning of the trace symbols, but it does not include the example input/output text files mentioned in the instructions. Therefore, the output layout in this implementation is a clear basic layout, not a verified match for the automatic grader's exact spacing and headings. Also compare the feedback and Aging behavior with your instructor's examples before submission.