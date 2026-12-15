# CS 3650: Computer Systems

<div align="center">
  <img src="assets/banner.png" width="500" style="background-color: white;">
  <br><br>
  <h2>Computer Systems</h2>
  <p><strong>4 Credit Hours | Khoury College of Computer Science</strong></p>
  <img src="https://img.shields.io/badge/C-A8B9CC?logo=c&logoColor=black" alt="C">
  <img src="https://img.shields.io/badge/x86--64_Assembly-555555" alt="x86-64 Assembly">
  <img src="https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black" alt="Linux">
</div>

## 📚 Course Overview

**CS 3650** introduces the basic design of computing systems, computer operating systems, and assembly language using a RISC architecture. Describes caches and virtual memory. Covers the interface between assembly language and high-level languages, including call frames and pointers. Covers the use of system calls and systems programming to show the interaction with the operating system. Covers the basic structures of an operating system, including application interfaces, processes, threads, synchronization, interprocess communication, deadlock, memory management, file systems, and input/output control.

## 📋 Course Details

| Category                    | Information |
| :-------------------------- | :---------- |
| **Semester**                | Fall 2026 |
| **Instructor**              | Prof. Alden Jackson |
| **Grade Earned**            | [In progress](GRADES.md) |
| **Languages / Tools**       | C, x86-64 Assembly, GCC, Make, GDB, Valgrind, Linux |
| **Textbooks**               | [Dive into Systems](https://diveintosystems.org/), [OSTEP](https://pages.cs.wisc.edu/~remzi/OSTEP/) |
| **Course Website**          | [khoury-cs3650.github.io](https://khoury-cs3650.github.io/) |

## ✨ Highlights

- [**P1 — Shell**](Projects/P1-shell) (with Brandon Zau): a Unix shell in C with `;` sequencing, `<`/`>` redirection, pipelines of any length, and `cd`, `prev` and `source` built-ins.
- [**A06 — Memory Allocator**](Homeworks/A06-mem-alloc) (with Brandon Zau): `malloc`/`calloc`/`free` on top of `mmap`, with a sorted first-fit free list, block splitting and coalescing.
- [**A02 — Calculator in Assembly**](Homeworks/A02-asm-calc): an x86-64 assembly program that parses and evaluates `a op b` with `scanf`/`printf`, plus a [line-by-line walkthrough](Notes/calculator-walkthrough.md).
- [**A04 — Data Structures in C**](Homeworks/A04-data-structs): a growable string vector and a shell tokenizer, both reused in the shell.
- [**E05 — POSIX File I/O**](Labs/E05-posix-file-io): building `sort < file | tail > out` by hand with `pipe`, `fork` and `dup2`.

## 🏛️ Repository Structure

| Folder | Contents |
| :----- | :------- |
| [`Syllabus/`](Syllabus) | Syllabus summary, grading weights, textbooks |
| [`Lectures/`](Lectures) | Links to each week's lecture page and slides on the course website |
| [`Notes/`](Notes) | My own notes |
| [`Homeworks/`](Homeworks) | Programming assignments A01–A06 |
| [`Labs/`](Labs) | Homework exercises E01–E05 |
| [`Projects/`](Projects) | Projects (P1 shell; McMini extra credit; P2 file system is added after its deadline) |
| [`Quizzes/`](Quizzes) | Quiz list and topics |
| [`Exams/`](Exams) | My cheat sheets for Exam 1 and Exam 2 |
| [`tools/`](tools) | `make_grades.py`, which renders [GRADES.md](GRADES.md) from [grades.csv](grades.csv) |

Each code folder keeps the course's starter `README.md` and adds a `NOTES.md` describing what I built.
The code was developed in separate course repositories and imported here with its full commit history.

## 📝 Assignments

| Item | Topic | Score |
| :--- | :---- | :---- |
| [A01 — Setting Up](Homeworks/A01-setting-up) | Linux terminal, editors, gcc | [20/20](GRADES.md) |
| [A02 — Calculator in Assembly](Homeworks/A02-asm-calc) | x86-64 assembly, scanf/printf | [67.5/70](GRADES.md) |
| [A03 — Functions and Loops in Assembly](Homeworks/A03-asm-fcns) | Calling convention, loops | [100/100](GRADES.md) |
| [A04 — Data Structures in C](Homeworks/A04-data-structs) | Vector, tokenizer, valgrind | [100/100](GRADES.md) |
| [A06 — Memory Allocator](Homeworks/A06-mem-alloc) | malloc/free with mmap | [100/100](GRADES.md) |
| [E01 — x86-64 Assembly](Labs/E01-x86-64) | First assembly programs | [36/36](GRADES.md) |
| [E02 — GDB](Labs/E02-gdb) | Debugging assembly with GDB | [1/1](GRADES.md) |
| [E03 — C Data Structures](Labs/E03-c-data-struct) | Linked lists, valgrind | [1/1](GRADES.md) |
| [E05 — POSIX File I/O](Labs/E05-posix-file-io) | File descriptors, pipes, dup2 | [1/1](GRADES.md) |
| [P1 — Shell](Projects/P1-shell) | fork/exec, redirection, pipes | [98/100](GRADES.md) |
| [EC — McMini Principles CTF](Projects/EC-mcmini) | Concurrency bugs, model checking with McMini | 1275/1275 automated; principles pending |
| P2 — File System | FUSE file system | In progress |
| [Quizzes 1–3](Quizzes) | Assembly, functions, systems topics | [GRADES.md](GRADES.md) |
| [Exam 1](Exams/Exam1) · [Exam 2](Exams/Exam2) | Midterms | [GRADES.md](GRADES.md) |

## ⏰ Late Days

From the Canvas slip-day entries (A1–A4, A6, P1) and submission history.

| Assignment                       | Late Days Used |
| :------------------------------- | :------------- |
| Assignments 1, 2, 3, 4, 6        | 0 |
| Project 1: Shell                 | 0 |
| Exercise 3 - C Data Structures   | 1 (exercise; not counted as a slip day on Canvas) |
| **Total slip days (Canvas)**     | **0** |

---

<div align="center">
  <p><em>© Vignesh Saravanakumar 2026 | Northeastern University</em></p>
</div>
