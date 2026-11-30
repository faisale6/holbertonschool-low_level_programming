Valgrind Analysis — AI Memory Visualizer and Valgrind Tracer


Procedure

The four programs were rebuilt as Linux executables with the supplied Makefile using make -C programs -B <program>, then checked individually with:
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./programs/<program>
I compared the warning locations and allocation/free traces with the C source and the stack/heap lifetimes described in Task 1's analysis/memory_maps.md. The values and error counts below are from the actual recorded runs, not predictions. The --track-origins=yes option helps with uninitialized-value problems; none were reported in these runs.

Summary
Program	Observed Memcheck result	Heap at exit	Error summary
stack_example	No invalid accesses or reported leaks	0 bytes / 0 blocks	0 errors / 0 contexts
heap_example	Definitely lost allocation: Alice's name	6 bytes / 1 block	1 error / 1 context
aliasing_example	Two invalid reads and one invalid write; use-after-free	0 bytes / 0 blocks	3 errors / 3 contexts
crash_example	Invalid write through NULL, then SIGSEGV	1,024 bytes / 1 block still reachable	1 error / 1 context


Total: Five Valgrind-reported errors over the four separate executions. No use of uninitialized values was reported.

1. stack_example.c — safe automatic-variable lifetimes
Observed output: total heap usage: 1 allocs, 1 frees, 1,024 bytes allocated; in use at exit: 0 bytes in 0 blocks; All heap blocks were freed; ERROR SUMMARY: 0 errors from 0 contexts.

main() calls walk_stack(0, 3). Each recursive walk_stack invocation has its own marker, depth and max_depth, while each call to dump_frame() has its own local_int, local_buf[16], and p_local. p_local holds &local_int, and this address is used while local_int is alive. The dump_frame invocation returns before its local variables can be used by a subsequent invocation. Recursion preserves distinct active walk_stack frames until they unwind.

Classification: No detected invalid read, invalid write, uninitialized-value use or memory leak. The one allocation/free pair in the Valgrind summary is consistent with standard-library output buffering; the source contains no malloc() call. A printed stack address is not itself a leak or evidence of a dangling-pointer access.

2. heap_example.c — definitely lost memory from lost ownership
Observed output: total heap usage: 5 allocs, 4 frees, 1,066 bytes allocated; in use at exit: 6 bytes in 1 blocks; definitely lost: 6 bytes in 1 blocks; ERROR SUMMARY: 1 errors from 1 contexts.

Diagnostic source trace: malloc → person_new (heap_example.c:21) → main (heap_example.c:51).

Object: The separate six-byte heap allocation holding the NUL-terminated string "Alice" (five letters plus \0). person_new() allocates a Person structure at line 14 and its name buffer at line 21. These are two independent allocations; freeing one does not automatically free the other.

Lifetime/ownership mistake: person_free_partial(alice) at line 69 calls free(p) at line 41, releasing Alice's Person structure, without first freeing p->name. Losing access to the name pointer makes that live heap allocation unreachable. This is a definitely lost memory leak due to lost ownership, not a use-after-free. Bob's name and structure are correctly freed separately at lines 66–67.

Verification: The trace leads to line 21, which allocates the name buffer, and line 51, which creates Alice. The observed six bytes fit the name "Alice", not the Person structure. No invalid access or uninitialized-value warning appeared in this run.

3. aliasing_example.c — invalid accesses through a dangling alias
Observed output: total heap usage: 2 allocs, 2 frees, 1,044 bytes allocated; in use at exit: 0 bytes in 0 blocks; ERROR SUMMARY: 3 errors from 3 contexts.

make_numbers(5) allocates 20 bytes for five four-byte integers at line 12, initializing each array element. In main(), a = make_numbers(n) at line 30 receives the block and b = a at line 34 copies the same address: a and b alias one allocation, not two. free(a) at line 38 ends the lifetime of the array. It does not change b to NULL, so b is dangling.
Location	Actual diagnostic	Access / object	Why invalid
aliasing_example.c:42	Invalid read of size 4	b[2]; offset 8 within the former 20-byte array	Reads an element after free(a)
aliasing_example.c:44	Invalid write of size 4	b[3] = 1234; offset 12	Writes into the freed allocation
aliasing_example.c:45	Invalid read of size 4	Reads b[3] for printf; offset 12	Reads the freed allocation again


All three reports trace back to allocation at make_numbers (aliasing_example.c:12) and free at main (aliasing_example.c:38). They are three use-after-free accesses. Although the process printed reading b[2]=22 and wrote b[3]=1234, those outputs do not make the accesses legal: using a freed allocation has undefined behaviour. There is no memory leak in this run, since the block was freed; correctness of deallocation and correctness of subsequent access are different questions.

4. crash_example.c — NULL dereference and abnormal termination
Observed output: Invalid write of size 4 at main (crash_example.c:32); Address 0x0 is not stack'd, malloc'd or (recently) free'd; Process terminating with ... signal 11 (SIGSEGV); ERROR SUMMARY: 1 errors from 1 contexts.

Object and cause: main() sets n = 0 (line 25). allocate_numbers(n) immediately returns NULL at lines 9–10, before reaching malloc. Therefore nums is null after line 30. Line 32, nums[0] = 42, attempts to write an int through the NULL pointer. No valid integer object exists at address 0x0; this is an invalid write / NULL-pointer dereference, not use-after-free and not use of an uninitialized pointer.

Heap interpretation: Valgrind also reported in use at exit: 1,024 bytes in 1 blocks, specifically still reachable, with 0 bytes definitely lost. The allocation trace points into _IO_file_doallocate / puts from line 27; it is a C-library output buffer. The crash interrupted ordinary cleanup. Still reachable is not the same classification as definitely lost, and allocate_numbers(0) did not allocate an integer array in this execution.

The instruction at line 32 crashes before the later printf and free(nums) execute. The process exited through SIGSEGV, as independently shown by the terminal's Segmentation fault message.

5. AI interpretation reviewed and corrected
Incorrect initial AI explanation (example of an interpretation rejected on review): “crash_example leaks 1,024 bytes because it did not call free(nums).”

Correction: The recorded Memcheck loss summary says still reachable: 1,024 bytes, definitely lost: 0 bytes. The stack trace places that block in C-library output buffering (_IO_file_doallocate reached from puts), not in allocate_numbers. Since n = 0, the integer-array allocation is never reached and nums is NULL. The primary source-code defect is the invalid NULL-pointer write at line 32. The abnormal termination explains why the output buffer remains reachable at process exit. The original claim incorrectly attributed a library buffer to the application and mislabeled “still reachable” as a definite leak.

A second misconception checked against aliasing_example: an AI interpretation that b[2] is valid because it printed 22 is also false. The actual Valgrind trace reports Invalid read of size 4 at line 42, from a 20-byte block previously freed at line 38. Output that appears correct does not establish a valid object lifetime.

6. Conclusion
The runs distinguish four memory-lifetime situations: stack locals accessed during their valid lifetimes (stack_example); a separately allocated field becoming unreachable when its owning structure is freed (heap_example); accesses through a second pointer after the shared allocation is freed (aliasing_example); and a write through NULL when no requested heap allocation occurred (crash_example). The specific warning types, source lines, allocation traces, and leak classifications were cross-checked against the supplied C files and Task 1 memory-map model. No program changes were required for this analysis.