# Smart Food-Delivery Order Dispatcher
### An indexed binary min-heap (priority queue) written from scratch in C++

**Course:** 1BAI303 Data Structures and Applications - III Semester, 2026-27 (DSA by Prof AK)
**Assessment:** Capstone AAT - *Code a Data Structure into a Real-Life Application* (CO5)
**Department:** AIML, Dayananda Sagar College of Engineering

---

## 1. The problem

A food-delivery platform (Swiggy / Zomato style) receives orders all the time, but riders become free one at a time. Whenever a rider is free, the dispatcher must decide **which waiting order goes out next**. A plain first-come-first-served queue gets this wrong: a PRIME customer whose deadline is 20 minutes away can be stuck behind a cheap ECONOMY order that arrived earlier.

The dispatcher in this project always picks the most urgent order using three rules, in this order:

1. **Priority class** - 1 = PRIME, 2 = STANDARD, 3 = ECONOMY (lower number goes first)
2. **Earliest dispatch deadline** - the order that must leave sooner goes first
3. **Arrival order** - if still tied, the order that arrived first goes first (FIFO)

While an order waits, the customer or platform can also **upgrade / re-time** it, **cancel** it, or **look it up by ID**, so the structure must support more than "add" and "remove the front".

Example with the built-in sample data: orders arrive as #1001, #1002, ..., #1010. A FIFO queue would dispatch PRIME order **#1008** (deadline t=20) **8th**. The heap dispatches it **1st**.

---

## 2. Why this data structure (and why not another)

**Chosen: indexed binary min-heap** - a complete binary tree stored in an array (`heap[]`) plus an index table (`pos[]`) that remembers where every order currently sits.

| Alternative | Insert | Get most urgent | Why it was rejected |
|---|---|---|---|
| Plain queue (FIFO) | O(1) | O(1) | Ignores urgency - the PRIME order waits behind older ECONOMY orders. Wrong behaviour. |
| Unsorted array / linked list | O(1) | O(n) scan | Every dispatch scans all orders. |
| Sorted array | O(n) shifting | O(1) | Every insert shifts elements. |
| Sorted linked list | O(n) walk | O(1) | Every insert walks the list. |
| Binary search tree | O(log n) avg, **O(n) worst** | O(log n) | Degenerates when keys arrive in sorted order; needs rotations (AVL/Red-Black) to stay balanced - much more code. |
| Hash table | O(1) | O(n) | No ordering at all - cannot find the minimum. |
| **Min-heap (chosen)** | **O(log n)** | **O(1)** (peek) / O(log n) (remove) | Guaranteed O(log n), no pointers, no rebalancing, minimum is always at index 0. |

**Why "indexed"?** A normal heap can only find the minimum quickly. Searching by order ID, changing one order's priority, or cancelling one order would cost O(n) just to *find* it. The extra `pos[]` array (`pos[orderID]` = index inside `heap[]`) makes the lookup O(1), so update and cancel cost only the O(log n) repair. The price is one extra array of 10,000 integers.

---

## 3. How the data is stored

Array representation of a complete binary tree: parent of `i` is `(i-1)/2`; children are `2i+1` and `2i+2`.

State after menu option **10 (Load sample orders)**:

```mermaid
graph TD
  n0["[0] #1008<br/>P1, t=20"] --> n1["[1] #1002<br/>P1, t=30"]
  n0 --> n2["[2] #1007<br/>P2, t=35"]
  n1 --> n3["[3] #1005<br/>P1, t=45"]
  n1 --> n4["[4] #1004<br/>P2, t=25"]
  n2 --> n5["[5] #1003<br/>P3, t=60"]
  n2 --> n6["[6] #1006<br/>P3, t=20"]
  n3 --> n7["[7] #1001<br/>P2, t=40"]
  n3 --> n8["[8] #1009<br/>P2, t=50"]
  n4 --> n9["[9] #1010<br/>P3, t=90"]
```

```
index :   0     1     2     3     4     5     6     7     8     9
heap[]: 1008  1002  1007  1005  1004  1003  1006  1001  1009  1010   <- order IDs

pos[]  : pos[1008]=0  pos[1002]=1  pos[1007]=2  pos[1005]=3  pos[1004]=4
         pos[1003]=5  pos[1006]=6  pos[1001]=7  pos[1009]=8  pos[1010]=9
         every other ID -> -1  (meaning "not pending")
```

Heap rule (the *invariant*): every order is **at least as urgent as its two children**. It does *not* mean the array is fully sorted - only that the root is the most urgent.

Each order is a record: `id, customer, restaurant, pclass, placedAt, due, seq`. Deadlines are stored as **absolute clock times** (`due = placedAt + minutes`) so the heap stays valid when the simulated clock advances (a "minutes remaining" key would change every tick and silently break the invariant).

---

## 4. Operations and time complexity

*n = number of pending orders, M = size of the ID range (9,999).*

| Menu | Operation | How it works | Time |
|---|---|---|---|
| 1 | **Insert** (place order) | put the new order in the first free slot, `siftUp` | O(log n) worst, O(1) best |
| 2 | **Extract-min** (dispatch) | take root, move last element to root, `siftDown` | O(log n) |
| 3 | **Peek** | return `heap[0]` | O(1) |
| 4 | **Search by ID** | read `pos[id]`, then `heap[pos[id]]` | O(1) |
| 5 | **Update-key** (change class / deadline) | locate via `pos[]`, change key, `siftUp` then `siftDown` | O(1) + O(log n) = O(log n) |
| 6 | **Cancel** (delete any order) | replace it with the last element, repair up or down | O(log n) |
| 7 | Show array + tree | level-order scan + recursive print | O(n) |
| 8 | Show full dispatch sequence | copy the heap, extract-min n times (original untouched) | O(n log n) |
| 9 | Advance clock + overdue report | scan all pending orders | O(n) |
| 11 | Verify heap property (self-check) | check every parent/child pair and `pos[]` | O(n + M) |
| - | `isEmpty`, `isFull`, `count`, `contains` | compare / read a counter or `pos[]` | O(1) |

**Space:** O(n) for the heap array (capacity 12) + O(M) for the `pos[]` index.

Why O(log n)? A complete binary tree with n nodes has height `floor(log2 n)`, and `siftUp` / `siftDown` move one element along a single root-to-leaf path.

---

## 5. Edge cases handled

| Situation | Where | What the program does |
|---|---|---|
| **Empty** dispatcher | dispatch, peek, search, update, cancel, show | prints `[EMPTY] ...` and returns to the menu - no crash |
| **Full** dispatcher (12 orders) | place order | `[FULL] Dispatcher is at capacity ...` - checked *before* asking for details |
| **Not found** | search, update, cancel | `[NOT FOUND] Order #<id> is not pending.` |
| **Duplicate** order ID | place order | `[DUPLICATE] ...` - IDs must be unique among pending orders (an ID can be reused after the order is dispatched or cancelled) |
| **Invalid input** - letters, `12abc`, empty line, out-of-range number, over-long text, very long line (>127 chars), end of input | every prompt | `[INVALID] ...` and the question is asked again; end of input exits cleanly |
| Heap-order after every change | all modifying operations | menu option 11 and the stress test check the invariant |

---

## 6. Build, run and test

```bash
# build (any g++ with C++11)
g++ -std=c++11 -Wall -Wextra -o dispatcher dispatcher.cpp

# run interactively
./dispatcher

# run a script and see the typed input echoed (used for the demo transcripts)
./dispatcher --echo < tests/demo_input.txt

# run every test
bash tests/run_tests.sh
```

Tests (`tests/`):

* `demo_input.txt` / `demo_expected.txt` - normal workflow, compared line by line.
* `edge_input.txt` / `edge_expected.txt` - empty, full, duplicate, not found and every kind of invalid input.
* `stress_test.cpp` - 200,000 random insert / extract / update / cancel operations on the real `OrderHeap` class; the heap invariant and `pos[]` consistency are checked **after every operation**, then the heap is drained and the output order is checked to be sorted. Result: 0 failures.
* The program was also run under AddressSanitizer + UndefinedBehaviorSanitizer with both scripts: no errors.

---

## 7. Sample run

Produced by `./dispatcher --echo < tests/demo_input.txt` (menu text removed to keep it short; the full transcript is in `tests/demo_expected.txt`).

<details>
<summary>Click to expand the sample run</summary>

```text
Choose an option [0-11]: 10

  [OK] Sample data: 10 order(s) added, 0 skipped (duplicate ID or dispatcher full).

Choose an option [0-11]: 7

  --- Heap as stored in the array ---
  Idx   ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
  0     #1008  Ananya               Third Wave           PRIME     t=0     t=20  
  1     #1002  Diya                 Truffles             PRIME     t=0     t=30  
  2     #1007  Varun                Corner House         STANDARD  t=0     t=35  
  3     #1005  Rohan                Vidyarthi Bhavan     PRIME     t=0     t=45  
  4     #1004  Meera                CTR                  STANDARD  t=0     t=25  
  5     #1003  Kiran                Meghana Foods        ECONOMY   t=0     t=60  
  6     #1006  Sneha                Empire               ECONOMY   t=0     t=20  
  7     #1001  Aarav                MTR                  STANDARD  t=0     t=40  
  8     #1009  Karthik              Toit                 STANDARD  t=0     t=50  
  9     #1010  Isha                 Nagarjuna            ECONOMY   t=0     t=90  

  --- Heap as a tree ---
  (root at the left; at each node the upper child is the RIGHT child)
  node label = #orderID(P<class>,t=<deadline>)

                #1006(P3,t=20)
         #1007(P2,t=35)
                #1003(P3,t=60)
  #1008(P1,t=20)
                #1004(P2,t=25)
                       #1010(P3,t=90)
         #1002(P1,t=30)
                       #1009(P2,t=50)
                #1005(P1,t=45)
                       #1001(P2,t=40)

Choose an option [0-11]: 8

  Order in which the orders WOULD be dispatched (queue unchanged):
  Rank  ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
  1     #1008  Ananya               Third Wave           PRIME     t=0     t=20  
  2     #1002  Diya                 Truffles             PRIME     t=0     t=30  
  3     #1005  Rohan                Vidyarthi Bhavan     PRIME     t=0     t=45  
  4     #1004  Meera                CTR                  STANDARD  t=0     t=25  
  5     #1007  Varun                Corner House         STANDARD  t=0     t=35  
  6     #1001  Aarav                MTR                  STANDARD  t=0     t=40  
  7     #1009  Karthik              Toit                 STANDARD  t=0     t=50  
  8     #1006  Sneha                Empire               ECONOMY   t=0     t=20  
  9     #1003  Kiran                Meghana Foods        ECONOMY   t=0     t=60  
  10    #1010  Isha                 Nagarjuna            ECONOMY   t=0     t=90  

Choose an option [0-11]: 3

  Next order to be dispatched (not removed):
        ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
        #1008  Ananya               Third Wave           PRIME     t=0     t=20  

Choose an option [0-11]: 4

  Order ID to search [1-9999]: 1005
  Idx   ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
  3     #1005  Rohan                Vidyarthi Bhavan     PRIME     t=0     t=45  
  Stored at heap index 3; its parent is at index 1.

Choose an option [0-11]: 2

  Dispatching the most urgent order to the next free rider:
        ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
        #1008  Ananya               Third Wave           PRIME     t=0     t=20  
  Status: on time (20 min to spare).

Choose an option [0-11]: 2

  Dispatching the most urgent order to the next free rider:
        ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
        #1002  Diya                 Truffles             PRIME     t=0     t=30  
  Status: on time (30 min to spare).

Choose an option [0-11]: 5

  Order ID to modify [1-9999]: 1006
  Current details:
  Idx   ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
  6     #1006  Sneha                Empire               ECONOMY   t=0     t=20  
  Priority classes: 1 = PRIME, 2 = STANDARD, 3 = ECONOMY
  New priority class [1-3]: 1
  New deadline (minutes from now) [5-180]: 10
  [OK] Order #1006 updated; it now sits at heap index 0.

Choose an option [0-11]: 6

  Order ID to cancel [1-9999]: 1010
  [OK] Cancelled order #1010 (Isha, Nagarjuna).

Choose an option [0-11]: 7

  --- Heap as stored in the array ---
  Idx   ID     Customer             Restaurant           Class     Placed  Due   
  ----- ------ -------------------- -------------------- --------- ------- ------
  0     #1006  Sneha                Empire               PRIME     t=0     t=10  
  1     #1004  Meera                CTR                  STANDARD  t=0     t=25  
  2     #1005  Rohan                Vidyarthi Bhavan     PRIME     t=0     t=45  
  3     #1001  Aarav                MTR                  STANDARD  t=0     t=40  
  4     #1009  Karthik              Toit                 STANDARD  t=0     t=50  
  5     #1003  Kiran                Meghana Foods        ECONOMY   t=0     t=60  
  6     #1007  Varun                Corner House         STANDARD  t=0     t=35  

  --- Heap as a tree ---
  (root at the left; at each node the upper child is the RIGHT child)
  node label = #orderID(P<class>,t=<deadline>)

                #1007(P2,t=35)
         #1005(P1,t=45)
                #1003(P3,t=60)
  #1006(P1,t=10)
                #1009(P2,t=50)
         #1004(P2,t=25)
                #1001(P2,t=40)

Choose an option [0-11]: 9

  Advance clock by (minutes) [1-240]: 50
  [OK] Clock is now t=50.
    #1006 (Sneha, PRIME) overdue by 40 min
    #1004 (Meera, STANDARD) overdue by 25 min
    #1005 (Rohan, PRIME) overdue by 5 min
    #1001 (Aarav, STANDARD) overdue by 10 min
    #1007 (Varun, STANDARD) overdue by 15 min
  5 pending order(s) overdue.

Choose an option [0-11]: 11

  [PASS] Min-heap property holds and pos[] index is consistent.

Choose an option [0-11]: 0

  Goodbye! 7 order(s) were still pending.
```

</details>

What to notice: the dispatch order (#1008 then #1002) follows class -> deadline; after **update-key**, order #1006 jumps from heap index 6 to the root (index 0) because it became PRIME with the nearest deadline; **cancel** of #1010 leaves the heap valid (checked by option 11).

---

## 8. Screenshots

> Add real screenshots of your own run in a `screenshots/` folder with these names.

| # | File | What it shows |
|---|---|---|
| 1 | `screenshots/01_load_and_tree.png` | Option 10 then option 7 - array table and tree view |
| 2 | `screenshots/02_dispatch_sequence.png` | Option 8 - the full dispatch order |
| 3 | `screenshots/03_update_key.png` | Option 5 - order moves to index 0 |
| 4 | `screenshots/04_edge_cases.png` | Empty / duplicate / not found / full / invalid input messages |
| 5 | `screenshots/05_tests_pass.png` | `bash tests/run_tests.sh` ending with `ALL TESTS PASSED` |

---

## 9. Repository layout

```
dispatcher.cpp        the whole program: OrderHeap class + menu
README.md             this file
AI_LOG.md             AI usage log
tests/
  run_tests.sh        build + run all tests
  demo_input.txt      scripted normal workflow
  demo_expected.txt   expected output of the above
  edge_input.txt      scripted edge cases
  edge_expected.txt   expected output of the above
  stress_test.cpp     200,000-operation randomised test
.gitignore
```

---

## 10. Limitations and future work

* Capacity is a compile-time constant (`MAX_ORDERS = 12`, kept small so the "full" case is easy to demonstrate); a growable array would remove the limit.
* Priority is strictly class-first. A weighted score (class + deadline + distance) could be used in a real system - only the `before()` function would change.
* Orders live in memory only; saving to a file would make the queue survive a restart.
* The clock is simulated; a real system would read the system time.

---

## 11. Team

<!-- Edit the roles so they match who really did what - every member must be able to explain every line in the viva. -->

| Name | USN | Role |
|---|---|---|
| Pratyush DK | 1DS25AI073 | Heap core (`siftUp`, `siftDown`, `insert`, `extractMin`, `removeAt`), complexity analysis, stress test |
| Sai Pratham T | 1DS25AI088 | Menu and input validation, search / update-key / cancel / traversals, test scripts, README and PPT |

## 12. AI usage

Claude was used as a pair programmer. See [AI_LOG.md](AI_LOG.md) for the tool used, the prompts, and what the team changed and checked itself.
