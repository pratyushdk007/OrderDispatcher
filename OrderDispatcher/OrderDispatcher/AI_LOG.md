# AI Usage Log

**Project:** Smart Food-Delivery Order Dispatcher (indexed binary min-heap in C++)
**Course:** 1BAI303 Data Structures and Applications - Capstone AAT
**Team:** Pratyush DK (1DS25AI073), Sai Pratham T (1DS25AI088)

---

## 1. Tools used

| Tool | Used for |
|---|---|
| Claude (Anthropic) in the claude.ai chat | Proposing the application and data structure, drafting `dispatcher.cpp`, the tests, the README, this log, and the prompt used to generate the presentation |
| A second AI slide tool | Generating the PPT from the prompt in `PPT_PROMPT.md` (the prompt was written by Claude) |

---

## 2. Log of AI use

| # | Tool | Key prompt (summary) | What the AI produced | Problems found and fixed |
|---|---|---|---|---|
| 1 | Claude | The team uploaded the assignment sheet and asked Claude to complete the deliverables for a group of two (Pratyush DK 1DS25AI073, Pratham 1DS25AI088), and to write a detailed prompt for the PPT instead of building the slides. | Chose the application (food-delivery order dispatcher) and the data structure (indexed binary min-heap). Drafted `dispatcher.cpp` with a hand-written heap: insert, extract-min, peek, search by ID, update-key, cancel, three traversals and a self-check. Drafted the test scripts, `README.md`, this log and `PPT_PROMPT.md`. | - |
| 2 | Claude | Same session: Claude checked its own work by compiling with `-Wall -Wextra -pedantic`, running the scripted demo and edge-case inputs, running a 200,000-operation randomised stress test, and running both scripts under AddressSanitizer and UBSan. | All checks passed: 0 heap-invariant failures, no sanitizer errors. | The peek and dispatch tables printed a meaningless index `0` under a blank column header; fixed so the column is blank. The first edge-case input script had lines out of step with the prompts (a test-script mistake, not a program bug); rewritten and re-checked. |

---

## 3. Division of work

| Part | Done by |
|---|---|
| Assignment brief, team details, choice of deliverables (PPT through a separate AI prompt) | Team |
| Application choice, heap design, C++ source, test scripts, README, log, PPT prompt (first drafts) | Claude |
| Compile and test checks listed above | Claude |
| Review of the code, building and running the program, live demo, presentation and viva explanations | Team (each member) |

---

## 4. Statement

The core data structure (`OrderHeap`: array-based heap, `pos[]` index table, and every operation on them) is written in the project source itself; no STL container or library collection is used for it. AI was used as an assistant, and each team member is responsible for explaining the code in the viva.
