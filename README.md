# CSC325 Project 07: Virtual Memory Simulator

This project simulates paged virtual memory with page tables, RAM frames, disk swap space, and FIFO page replacement.

## What it does

- Loads process definitions and their page tables
- Loads RAM and disk state from input files
- Processes virtual memory read and write instructions
- Detects protection faults
- Detects page hits and page faults
- Allocates free frames when available
- Evicts frames using FIFO when RAM is full
- Writes dirty pages back to disk on eviction when needed
- Logs each instruction result to `LOG.txt`
- Writes final RAM, disk, and per-process page tables to new output files

## Output artifacts

- `LOG.txt`
- `RAM.new`
- `Disk.new`
- `pageTable_<pid>.new`

## Inputs

- `-input <file>`
- `-ram <file>`
- `-disk <file>`
- `-debug`

## File

- `proj07.cpp`

## Concepts used

- page tables
- present, modified, and access bits
- address translation
- page replacement
- disk swap behavior
