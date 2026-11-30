Step-by-Step Memory Maps
Scope and method
The four programs in programs/ are stack_example.c, heap_example.c, aliasing_example.c, and crash_example.c. The descriptions below are based on the uploaded source, the provided Makefile, and normal execution of locally compiled Linux binaries without Valgrind. They distinguish source-level object lifetimes from the particular memory addresses printed in one run.

The Makefile specifies gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g. Running make all compiled the stack and heap examples but stopped at aliasing_example.c because GCC treated several -Wuse-after-free warnings as errors. crash_example then compiled successfully when built separately with make crash_example. To observe the intentional aliasing bug without changing its source, I separately compiled it with -Wno-error=use-after-free in addition to the Makefile's other options. This allows the warnings but does not fix the bug. These observations are compiler/environment-dependent. The uploaded prebuilt executables are macOS ARM64 binaries; the run results here come from newly compiled Linux executables.

Memory maps below are conceptual, not exact platform-dependent frame layouts. Stack addresses and heap addresses vary with compilation, execution, architecture, and address-space layout randomization. A pointer variable and the allocated object it points to are separate objects with separate lifetimes.
1. stack_example.c — recursion and stack frames
Key functions and variables
- main() prints a heading and calls walk_stack(0, 3).
- Each walk_stack(depth, max_depth) invocation has its own parameters and local int marker = depth * 10.
- Each walk_stack invocation calls dump_frame("enter", depth), then recursively calls the next depth when depth < max_depth, then calls dump_frame("exit", depth).
- Every dump_frame(label, depth) invocation has its own parameters, int local_int = 100 + depth, char local_buf[16], and int *p_local = &local_int.
- local_buf[0] becomes 'A' + depth and local_buf[1] becomes \0. The remaining bytes of the buffer are not initialized by this code.
- p_local is a local pointer variable. Its value is the address of local_int; p_local is not another integer object or heap allocation.
Timeline and conceptual memory map
Point A — main enters and calls walk_stack(0, 3)
Active call stack (newest frame at top)
+--------------------------+
| walk_stack(depth=0)      |
| max_depth=3; marker=0    |
+--------------------------+
| main()                   |
+--------------------------+
Heap: no dynamic allocations
Point B — walk_stack(0, 3) calls dump_frame("enter", 0)
+------------------------------------------+
| dump_frame("enter", 0)                  |
| local_int = 100                          |
| local_buf = ['A','\0', uninitialized...] |
| p_local -----> local_int (same frame)    |
+------------------------------------------+
| walk_stack(0, 3): marker = 0             |
+------------------------------------------+
| main()                                   |
+------------------------------------------+
Heap: none
dump_frame prints the values and addresses, then returns. Its local_int, local_buf, and p_local lifetimes end at that return. The outer walk_stack(0, 3) frame remains active.

Point C — recursive calls build up to depth 3

After the short dump_frame("enter", depth) call at each level has returned, the recursive calls make this stack of simultaneously active walk_stack frames:
+---------------------------------+
| walk_stack(3,3): marker = 30     |
+---------------------------------+
| walk_stack(2,3): marker = 20     |
+---------------------------------+
| walk_stack(1,3): marker = 10     |
+---------------------------------+
| walk_stack(0,3): marker = 0      |
+---------------------------------+
| main()                          |
+---------------------------------+
Heap: none
During dump_frame("enter", 3), a short-lived dump_frame frame is temporarily added on top. It has local_int=103, local_buf[0]='D', and p_local=&local_int. The four dump_frame frames do not all remain active at once. Each entry call returns before the next recursive walk_stack call begins.

Point D — recursion unwinds

At depth 3, depth < max_depth is false, so there is no call to depth 4. The program calls dump_frame("exit", 3), prints marker=30, and returns from walk_stack(3,3). Next, depth 2 calls its own new dump_frame("exit", 2), prints marker=20, and returns. This continues through depths 1 and 0.

The order of entry and exit reports is:
enter 0 -> enter 1 -> enter 2 -> enter 3
exit  3 -> exit  2 -> exit  1 -> exit  0
The corresponding local values are:
Depth	walk_stack marker	dump_frame local_int	local_buf[0]
0	0	100	A
1	10	101	B
2	20	102	C
3	30	103	D


Output observations and corrections
In one Linux run, &local_int and p_local printed the same address at every individual dump_frame call, as expected from p_local = &local_int. The &marker addresses differed across simultaneously active recursive levels. The addresses used for each separate dump_frame call were reused as prior dump_frame calls returned.

Do not misread matching addresses as simultaneous variables. Entry and exit calls to dump_frame are different invocations with fresh local-variable lifetimes, even when they print identical addresses. A local variable does not survive a function return just because its former stack slot is reused. walk_stack's marker variables at depths 0–3 are distinct, simultaneously live variables during the deepest call. No malloc() or free() occurs in this program, and no local address escapes its lifetime.
2. heap_example.c — nested allocations and a deliberate leak
Key functions and variables
Person contains a char *name pointer and an int age. The function person_new(name, age) allocates a Person object, counts the characters in the source name, allocates len + 1 bytes for a new name buffer, copies the string including its terminating \0, sets the age, then returns the pointer to the allocated Person.

person_free_partial(p) checks for a null pointer and calls free(p) only. It does not free p->name. This is deliberately incomplete cleanup.
Timeline and memory maps
Point A — main begins
Stack: main frame
  alice = NULL
  bob   = NULL
Heap: no Person allocations yet
Point B — alice = person_new("Alice", 30)

During this call there is a person_new frame with parameters name and age, local size_t i, size_t len, and local pointer Person *p. The name parameter points to the existing string literal "Alice"; that literal is not newly heap-allocated by person_new.
1. malloc(sizeof(Person)) allocates a new Person object, call it Person A.
2. Counting "Alice" produces len=5.
3. malloc(len + 1) allocates Name A, a six-byte buffer.
4. The function writes "Alice\0" into Name A, sets Person A.name to Name A and Person A.age=30.
5. The function returns the address of Person A, which is assigned to main's alice. Its local pointer p and other local variables cease to exist, but both heap allocations remain live.
Stack: main
  alice ----------------------+
  bob = NULL                 |
                             v
Heap:                    +--------------------+
                         | Person A           |
                         | name -----------+  |
                         | age = 30        |  |
                         +-----------------|--+
                                           v
                                    +-------------+
                                    | "Alice\0"    |
                                    | 6 bytes     |
                                    +-------------+
Point C — bob = person_new("Bob", 41)

A new person_new call creates Person B and Name B (four bytes for "Bob\0"). The resulting state is:
Stack: main                  Heap
  alice ------------------> Person A {age=30, name --+--> "Alice\0"}
  bob --------------------> Person B {age=41, name --+--> "Bob\0"}
alice and bob are pointers to different Person allocations. The name fields point to different character buffers. There are four successful heap allocations in total. The exact byte size of a Person depends on platform layout and alignment; malloc(sizeof(Person)) requests the correct size automatically.

Point D — cleanup of Bob
free(bob->name);
free(bob);
First Name B is released; next Person B is released. The local variable bob still exists in main, but its previous target has been freed, so it must not be dereferenced. These two frees properly release Bob's two allocations.

Point E — partial cleanup of Alice
person_free_partial(alice);
Inside person_free_partial, its local parameter p refers to Person A. free(p) releases Person A only. main's alice still exists as a pointer variable, but the allocated Person it referred to has ended its lifetime. Name A remains allocated. Since the only stored pointer to Name A was inside the now-freed Person A, there is no valid remaining way in this program to free Name A.
Stack: main
  alice --> [former Person A allocation: FREED]
  bob   --> [former Person B allocation: FREED]

Heap allocation state:
  Person A: FREED
  Name A:   STILL ALLOCATED, unreachable  <-- MEMORY LEAK
  Person B: FREED
  Name B:   FREED
Output observations and corrections
Normal execution printed two different Person pointers and two different name-buffer pointers, with ages 30 and 41, then returned successfully. It did not itself report a leak. A program can terminate normally while having leaked memory. The leak is established by following the source's allocations and frees, not by relying on a visible error message.

On an allocation-failure path, person_new frees the newly allocated Person if name-buffer allocation fails. In main, however, if one call succeeds and the other fails, person_free_partial still releases only each successfully created Person, not its name buffer; a successfully created name buffer can leak on this error path as well.

The correct ownership concept is that freeing a struct does not recursively free a separate heap allocation referenced by one of its pointer fields. A complete cleanup routine would need to release the owned name buffer before the struct, with appropriate safeguards.
3. aliasing_example.c — shared pointer values and use-after-free
Key functions and variables
main begins with int *a = NULL, int *b = NULL, and int n = 5. make_numbers(n) uses a local pointer arr to allocate space for five int objects and fills them in a loop using arr[i] = i * 11. It returns the allocation's address to main.
Timeline and memory maps
Point A — before allocation
Stack: main
  a = NULL
  b = NULL
  n = 5
Heap: no allocated int array yet
Point B — after a = make_numbers(5)

make_numbers temporarily has parameters/local variables n=5, i (loop counter) and arr. On success, malloc(5 * sizeof(int)) provides an array allocation. The loop produces [0, 11, 22, 33, 44]. When the function returns, its locals end their lifetimes, but the array remains live and a receives its address.
Stack: main                        Heap
  a ---------------------------> int[5] = [0,11,22,33,44]
  b = NULL
  n = 5
Point C — alias assignment, b = a
Stack: main                       Heap
  a ---------------------+----> [0,11,22,33,44]
  b ---------------------+
a and b are two separate local pointer variables containing the same pointer value. No new allocation occurs when b = a. They are aliases for the same five-element allocation. Thus a[2] and b[2] are both 22 before the allocation is freed.

Point D — free(a)

free(a) ends the lifetime of the entire allocated array. It does not set either pointer variable to NULL, and it does not free the local pointer variables themselves.
Stack: main                       Heap
  a --X--> formerly allocated array (FREED)
  b --X--> same formerly allocated array (FREED)

No valid allocated array remains for a or b to access.
Both pointers are dangling in the conceptual ownership map. The source attempts to print b after the free; in strict C terms a pointer value to an object after its lifetime ends is indeterminate, so that printed value should not be treated as a guaranteed, portable address.

Point E — invalid reads and writes
printf("  reading b[2]=%d\n", b[2]);
b[3] = 1234;
printf("  wrote b[3]=%d\n", b[3]);
All three accesses are use-after-free and cause undefined behaviour. The array has not been reallocated for b; aliases do not own independent copies. The program has no double-free and no surviving allocation from this array at this point, but it does have invalid accesses.
Output observations and corrections
The normal Linux run (using the noted warning override solely to permit compilation) printed the same address for a and b, printed a[2]=22 b[2]=22 while the array was valid, then printed a different, arbitrary value for b[2] after free(a). It also appeared to write and read b[3]=1234 and exited with status 0. None of those post-free results are reliable or evidence of safety: undefined behaviour may print plausible or implausible numbers, corrupt data, or crash.

The correct safe approach would be to avoid all accesses through aliases after the shared allocation is freed. Setting only a = NULL would not automatically set b = NULL or make b safe. Pointers that alias one allocation require coordinated lifetime management.
4. crash_example.c — NULL dereference
Key functions and variables
main declares int *nums = NULL and int n = 0. It calls allocate_numbers(n). allocate_numbers declares local int *arr = NULL and int i = 0, then checks if (n <= 0) return NULL; before any malloc() call.
Timeline and memory maps
Point A — main starts
Stack: main
  nums = NULL
  n = 0
Heap: no allocations
Point B — allocate_numbers(0) enters
Stack (newest frame first)
  allocate_numbers:
    n = 0
    arr = NULL
    i = 0
  main:
    nums = NULL
    n = 0
Heap: none
Because n <= 0 is true, this call returns NULL immediately. The local allocate_numbers variables end their lifetimes, no array is allocated, and main assigns the returned null pointer to nums.

Point C — immediately before invalid access
Stack: main
  nums = NULL
  n = 0
Heap: none

Next source line: nums[0] = 42;
The expression nums[0] is equivalent to *(nums + 0), and nums is NULL. This attempts to write through a null pointer and causes undefined behaviour. On the observed Linux run the process terminated with a segmentation fault (exit status 139), before printing nums[0] or reaching free(nums).
Output observations and corrections
With output unbuffered so the prior messages are visible, the run printed:
crash_example: deterministic NULL dereference (segmentation fault)
  requesting n=0
Then it terminated with a segmentation fault. Although this program is designed to produce such a failure and did so in the observed environment, the C language itself classifies null-pointer dereferencing as undefined behaviour, not a guaranteed specific signal or exit code. There is no heap allocation and no memory leak on this observed path. The bug is attempting to use nums without checking the returned pointer before dereferencing it.
Cross-program comparison
Program	Stack lifetime/event	Heap lifetime/event	Pointer relationship	Main issue
stack_example	Recursive walk_stack frames coexist; separate dump_frame calls begin/end in turn	No dynamic allocation	p_local points to current call's local_int	Distinguishing reused addresses from still-live variables
heap_example	Local factory pointers end when functions return	Two Person objects and two name buffers allocated; one name buffer not freed	alice/`bob` refer to structs; each struct has its own name pointer	Memory leak from partial cleanup
aliasing_example	Local a and b remain in main	One int[5] allocation, later freed	a and b alias the same allocation	Use-after-free through b
crash_example	allocate_numbers returns early, ending its frame	No heap allocation for n=0	nums is NULL	Null-pointer dereference


Corrections made while reviewing the memory maps
1. An address is not an object's lifetime. A stack address reused by a later call does not resurrect a prior local variable. dump_frame("enter", depth) and dump_frame("exit", depth) are separate calls, not one persistent frame.
2. A local pointer and its heap target are different objects. Returning a pointer from person_new or make_numbers ends the local pointer's lifetime, but leaves the heap allocation live.
3. free does not clear pointer variables. Freeing an allocation ends its lifetime and makes accesses through stale aliases invalid, even if the numeric address looks unchanged.
4. Aliasing does not duplicate allocations. b = a creates another pointer to the same allocation, not a second allocated array.
5. Freeing a containing struct does not free separately allocated fields. free(p) in person_free_partial leaks p->name on the successful Alice path.
6. A crash is not the only sign of undefined behaviour. aliasing_example ran to completion despite use-after-free; crash_example faulted after dereferencing NULL.
7. Compilation failures matter. The provided strict Makefile detects the aliasing bug as warnings promoted to errors with the tested GCC version. The warning override was used only to observe the intentional runtime bug, not to make the code safe.
8. Printed address/value examples are not universal. Actual addresses and values observed following undefined behaviour must not be assumed to repeat on another run.
Final conclusion
The four programs illustrate different but related aspects of C memory management: automatic local-variable lifetimes across recursive calls, dynamically allocated objects that outlive functions, pointer aliasing and invalid accesses after free, and invalid dereferencing of NULL. Safe reasoning requires tracking which object is live, which pointer refers to it, whether memory has been released, and whether an access occurs within the object's lifetime—not just reading addresses or assuming that a program's successful exit proves memory safety.