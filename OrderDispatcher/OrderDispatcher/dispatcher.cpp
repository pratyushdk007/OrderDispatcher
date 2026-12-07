/*
 * ============================================================================
 *  SMART FOOD-DELIVERY ORDER DISPATCHER
 *  ----------------------------------------------------------------------------
 *  Course          : 1BAI303 - Data Structures and Applications (Capstone AAT)
 *  Data structure  : INDEXED BINARY MIN-HEAP (priority queue), written by hand
 *  Team            : Pratyush DK (1DS25AI073), Sai Pratham T (1DS25AI088)
 *
 *  PROBLEM
 *    A delivery platform (Swiggy / Zomato style) receives orders continuously.
 *    The dispatcher must always hand the MOST URGENT pending order to the next
 *    free rider:
 *        1. lower priority class first   (1 = PRIME, 2 = STANDARD, 3 = ECONOMY)
 *        2. then the earliest dispatch deadline
 *        3. then the order that arrived first (FIFO tie-break)
 *    Customers can also upgrade, re-time or cancel an order while it waits.
 *
 *  HOW THE DATA STRUCTURE DOES THE REAL WORK
 *    heap[]  : array-based complete binary tree, parent of i = (i-1)/2,
 *              children of i = 2i+1 and 2i+2.  heap[0] is always the most
 *              urgent order.
 *    pos[]   : "index" table, pos[orderID] = position of that order inside
 *              heap[] (or -1).  This is what makes search, update-priority and
 *              cancel O(1) to locate + O(log n) to repair, instead of O(n).
 *
 *  Every operation (insert, extract-min, peek, update-key, delete, search,
 *  traversal) is implemented below by hand.  No STL containers are used; only
 *  <cstdio>, <cstring> and <cstdlib> for I/O and string helpers.
 *
 *  BUILD :  g++ -std=c++11 -Wall -Wextra -o dispatcher dispatcher.cpp
 *  RUN   :  ./dispatcher            (add --echo to print typed input, handy
 *                                    when feeding a script through stdin)
 * ============================================================================
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---------------------------------------------------------------- constants
#define MAX_ORDERS 12      // heap capacity (kept small so "FULL" is easy to demo)
#define MAX_ID     9999    // valid order IDs: 1 .. MAX_ID
#define NAME_LEN   21      // 20 characters + '\0'
#define LINE_LEN   128     // input line buffer

enum { PRIME = 1, STANDARD = 2, ECONOMY = 3 };

static bool gEcho = false;  // when true, typed input is echoed (for scripted demos)

static const char *className(int c) {
    switch (c) {
        case PRIME:    return "PRIME";
        case STANDARD: return "STANDARD";
        case ECONOMY:  return "ECONOMY";
    }
    return "?";
}

// -------------------------------------------------------------- record type
struct Order {
    int  id;                     // unique order number (1..MAX_ID)
    char customer[NAME_LEN];
    char restaurant[NAME_LEN];
    int  pclass;                 // 1 = PRIME, 2 = STANDARD, 3 = ECONOMY
    int  placedAt;               // simulation clock when the order arrived
    int  due;                    // absolute clock time by which it must be dispatched
    int  seq;                    // arrival counter, used as FIFO tie-break
};

enum InsertResult { INS_OK, INS_FULL, INS_DUPLICATE, INS_BAD_ID };

// ------------------------------------------------------------ table printing
static void printTableHeader(const char *firstCol) {
    printf("  %-5s %-6s %-20s %-20s %-9s %-7s %-6s\n",
           firstCol, "ID", "Customer", "Restaurant", "Class", "Placed", "Due");
    printf("  ----- ------ -------------------- -------------------- "
           "--------- ------- ------\n");
}

// first < 0 leaves the first column blank (used for single-order views)
static void printRow(int first, const Order &o) {
    if (first >= 0) printf("  %-5d", first);
    else            printf("  %-5s", "");
    printf(" #%-5d %-20s %-20s %-9s t=%-5d t=%-4d\n",
           o.id, o.customer, o.restaurant,
           className(o.pclass), o.placedAt, o.due);
}

// ============================================================================
//  THE DATA STRUCTURE : indexed binary min-heap
// ============================================================================
class OrderHeap {
private:
    Order heap[MAX_ORDERS];     // the complete binary tree stored as an array
    int   size;                 // number of orders currently in the heap
    int   pos[MAX_ID + 1];      // pos[id] = index of order 'id' in heap[], or -1
    int   nextSeq;              // next arrival number

    // Ordering rule: does 'a' have to be dispatched BEFORE 'b'?
    static bool before(const Order &a, const Order &b) {
        if (a.pclass != b.pclass) return a.pclass < b.pclass;   // class first
        if (a.due    != b.due)    return a.due    < b.due;      // then deadline
        return a.seq < b.seq;                                   // then arrival
    }

    // Swap two heap slots AND keep the pos[] index table in sync.
    void swapAt(int i, int j) {
        Order tmp = heap[i];
        heap[i]   = heap[j];
        heap[j]   = tmp;
        pos[heap[i].id] = i;
        pos[heap[j].id] = j;
    }

    // Move heap[i] UP until its parent is more urgent.             O(log n)
    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!before(heap[i], heap[parent])) break;
            swapAt(i, parent);
            i = parent;
        }
    }

    // Move heap[i] DOWN until both children are less urgent.        O(log n)
    void siftDown(int i) {
        for (;;) {
            int l = 2 * i + 1, r = 2 * i + 2, best = i;
            if (l < size && before(heap[l], heap[best])) best = l;
            if (r < size && before(heap[r], heap[best])) best = r;
            if (best == i) break;
            swapAt(i, best);
            i = best;
        }
    }

    // Delete the element at index i: overwrite it with the LAST element, then
    // repair the heap in whichever direction is needed.             O(log n)
    void removeAt(int i, Order &out) {
        out = heap[i];
        pos[out.id] = -1;
        size--;
        if (i == size) return;               // removed the last slot, nothing to fix
        heap[i] = heap[size];
        pos[heap[i].id] = i;
        int movedId = heap[i].id;
        siftUp(i);                           // may need to rise ...
        siftDown(pos[movedId]);              // ... or sink (only one of them acts)
    }

    // Right-first recursive print -> tree appears rotated 90 degrees.
    void printSideways(int i, int depth) const {
        if (i >= size) return;
        printSideways(2 * i + 2, depth + 1);                 // right child (top)
        printf("  %*s#%d(P%d,t=%d)\n", depth * 7, "",
               heap[i].id, heap[i].pclass, heap[i].due);
        printSideways(2 * i + 1, depth + 1);                 // left child (bottom)
    }

public:
    OrderHeap() {
        size = 0;
        nextSeq = 1;
        for (int i = 0; i <= MAX_ID; i++) pos[i] = -1;
    }

    // ---- state queries (all O(1)) ----
    bool isEmpty() const { return size == 0; }
    bool isFull()  const { return size == MAX_ORDERS; }
    int  count()   const { return size; }
    bool contains(int id) const { return id >= 1 && id <= MAX_ID && pos[id] != -1; }

    // ---- INSERT a new order                                       O(log n) ----
    InsertResult insert(const Order &o) {
        if (o.id < 1 || o.id > MAX_ID) return INS_BAD_ID;
        if (isFull())                  return INS_FULL;
        if (contains(o.id))            return INS_DUPLICATE;
        heap[size]     = o;
        heap[size].seq = nextSeq++;
        pos[o.id]      = size;
        size++;
        siftUp(size - 1);                    // new leaf may be more urgent than parents
        return INS_OK;
    }

    // ---- PEEK at the most urgent order                               O(1) ----
    bool peek(Order &out) const {
        if (isEmpty()) return false;
        out = heap[0];
        return true;
    }

    // ---- EXTRACT-MIN : remove and return the most urgent order    O(log n) ----
    bool extractMin(Order &out) {
        if (isEmpty()) return false;
        removeAt(0, out);
        return true;
    }

    // ---- SEARCH by ID using the pos[] index table                    O(1) ----
    bool find(int id, Order &out, int &index) const {
        if (!contains(id)) return false;
        index = pos[id];
        out   = heap[index];
        return true;
    }

    // ---- UPDATE-KEY : change class and/or deadline of a waiting order -------
    //      locate O(1) via pos[], repair O(log n)
    bool update(int id, int newClass, int newDue) {
        if (!contains(id)) return false;
        int i = pos[id];
        heap[i].pclass = newClass;
        heap[i].due    = newDue;
        siftUp(i);                           // key may have improved ...
        siftDown(pos[id]);                   // ... or got worse
        return true;
    }

    // ---- CANCEL (delete an arbitrary order)                       O(log n) ----
    bool cancel(int id, Order &out) {
        if (!contains(id)) return false;
        removeAt(pos[id], out);
        return true;
    }

    // ---- TRAVERSAL 1 : raw array order (level-order of the tree)     O(n) ----
    void printArray() const {
        printTableHeader("Idx");
        for (int i = 0; i < size; i++) printRow(i, heap[i]);
    }

    // ---- TRAVERSAL 2 : tree picture                                  O(n) ----
    void printTree() const {
        printf("  (root at the left; at each node the upper child is the RIGHT child)\n");
        printf("  node label = #orderID(P<class>,t=<deadline>)\n\n");
        printSideways(0, 0);
    }

    // ---- TRAVERSAL 3 : full dispatch sequence, NON-destructive  O(n log n) ----
    //      works on a copy of the heap so the real queue is untouched
    void printInDispatchOrder() const {
        OrderHeap copy = *this;
        printTableHeader("Rank");
        Order o;
        int rank = 1;
        while (copy.extractMin(o)) printRow(rank++, o);
    }

    // ---- report orders whose deadline has already passed             O(n) ----
    int printOverdue(int clockMin) const {
        int n = 0;
        for (int i = 0; i < size; i++) {
            if (heap[i].due < clockMin) {
                printf("    #%d (%s, %s) overdue by %d min\n", heap[i].id,
                       heap[i].customer, className(heap[i].pclass),
                       clockMin - heap[i].due);
                n++;
            }
        }
        return n;
    }

    // ---- self-check used by menu option 11 and by the tests          O(n) ----
    //      (1) every parent is at least as urgent as its children
    //      (2) pos[] and heap[] agree with each other
    bool verify() const {
        for (int i = 0; i < size; i++) {
            if (i > 0 && before(heap[i], heap[(i - 1) / 2])) return false;
            if (pos[heap[i].id] != i) return false;
        }
        int indexed = 0;
        for (int id = 1; id <= MAX_ID; id++)
            if (pos[id] != -1) indexed++;
        return indexed == size;
    }
};

// ============================================================================
//  ROBUST INPUT HELPERS  (invalid-input edge cases are handled here)
// ============================================================================

// Reads one line.  Returns 1 = ok, 0 = end of input, -1 = line too long.
static int readLine(char *buf, int n) {
    if (!fgets(buf, n, stdin)) return 0;
    int status = 1;
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r') buf[--len] = '\0';
    } else if (!feof(stdin)) {               // line did not fit: throw the rest away
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
        status = -1;
    }
    if (gEcho) printf("%s%s\n", buf, status < 0 ? "..." : "");
    return status;
}

static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) s[--len] = '\0';
    return s;
}

// Keeps asking until the user types a whole number in [lo, hi].
static int readInt(const char *prompt, int lo, int hi) {
    char line[LINE_LEN];
    for (;;) {
        printf("%s [%d-%d]: ", prompt, lo, hi);
        fflush(stdout);
        int st = readLine(line, LINE_LEN);
        if (st == 0) { printf("\n[INPUT CLOSED] Exiting.\n"); exit(0); }
        if (st < 0)  { printf("  [INVALID] Input too long. Try again.\n"); continue; }
        char *s = trim(line);
        char *end;
        long v = strtol(s, &end, 10);
        if (*s == '\0' || *end != '\0') {
            printf("  [INVALID] Please enter a whole number.\n");
            continue;
        }
        if (v < lo || v > hi) {
            printf("  [INVALID] Value must be between %d and %d.\n", lo, hi);
            continue;
        }
        return (int)v;
    }
}

// Keeps asking until the user types a non-empty text that fits in maxLen.
static void readText(const char *prompt, char *dest, int maxLen) {
    char line[LINE_LEN];
    for (;;) {
        printf("%s: ", prompt);
        fflush(stdout);
        int st = readLine(line, LINE_LEN);
        if (st == 0) { printf("\n[INPUT CLOSED] Exiting.\n"); exit(0); }
        if (st < 0)  { printf("  [INVALID] Input too long. Try again.\n"); continue; }
        char *s = trim(line);
        if (*s == '\0') {
            printf("  [INVALID] This field cannot be empty.\n");
            continue;
        }
        if ((int)strlen(s) >= maxLen) {
            printf("  [INVALID] Maximum %d characters.\n", maxLen - 1);
            continue;
        }
        snprintf(dest, maxLen, "%s", s);
        return;
    }
}

// ============================================================================
//  MENU ACTIONS
// ============================================================================

static void doPlaceOrder(OrderHeap &h, int clockMin) {
    if (h.isFull()) {
        printf("  [FULL] Dispatcher is at capacity (%d orders). "
               "Dispatch or cancel one first.\n", MAX_ORDERS);
        return;
    }
    Order o;
    memset(&o, 0, sizeof o);
    o.id = readInt("  Order ID", 1, MAX_ID);
    if (h.contains(o.id)) {
        printf("  [DUPLICATE] Order #%d is already pending. IDs must be unique.\n", o.id);
        return;
    }
    readText("  Customer name", o.customer, NAME_LEN);
    readText("  Restaurant", o.restaurant, NAME_LEN);
    printf("  Priority classes: 1 = PRIME, 2 = STANDARD, 3 = ECONOMY\n");
    o.pclass = readInt("  Priority class", 1, 3);
    int mins = readInt("  Dispatch within (minutes from now)", 5, 180);
    o.placedAt = clockMin;
    o.due      = clockMin + mins;

    switch (h.insert(o)) {
        case INS_OK:
            printf("  [OK] Order #%d queued. Must be dispatched by t=%d.\n", o.id, o.due);
            break;
        case INS_FULL:      printf("  [FULL] Dispatcher is at capacity.\n"); break;
        case INS_DUPLICATE: printf("  [DUPLICATE] Order #%d already exists.\n", o.id); break;
        case INS_BAD_ID:    printf("  [INVALID] Order ID out of range.\n"); break;
    }
}

static void doDispatch(OrderHeap &h, int clockMin) {
    Order o;
    if (!h.extractMin(o)) {
        printf("  [EMPTY] No pending orders to dispatch.\n");
        return;
    }
    printf("  Dispatching the most urgent order to the next free rider:\n");
    printTableHeader("");
    printRow(-1, o);
    if (clockMin > o.due)
        printf("  Status: LATE by %d min.\n", clockMin - o.due);
    else
        printf("  Status: on time (%d min to spare).\n", o.due - clockMin);
}

static void doPeek(const OrderHeap &h) {
    Order o;
    if (!h.peek(o)) {
        printf("  [EMPTY] No pending orders.\n");
        return;
    }
    printf("  Next order to be dispatched (not removed):\n");
    printTableHeader("");
    printRow(-1, o);
}

static void doFind(const OrderHeap &h) {
    if (h.isEmpty()) {
        printf("  [EMPTY] No pending orders.\n");
        return;
    }
    int id = readInt("  Order ID to search", 1, MAX_ID);
    Order o;
    int idx;
    if (!h.find(id, o, idx)) {
        printf("  [NOT FOUND] Order #%d is not pending.\n", id);
        return;
    }
    printTableHeader("Idx");
    printRow(idx, o);
    if (idx == 0) printf("  This order is the root: it will be dispatched next.\n");
    else          printf("  Stored at heap index %d; its parent is at index %d.\n",
                         idx, (idx - 1) / 2);
}

static void doUpdate(OrderHeap &h, int clockMin) {
    if (h.isEmpty()) {
        printf("  [EMPTY] No pending orders to modify.\n");
        return;
    }
    int id = readInt("  Order ID to modify", 1, MAX_ID);
    Order o;
    int idx;
    if (!h.find(id, o, idx)) {
        printf("  [NOT FOUND] Order #%d is not pending.\n", id);
        return;
    }
    printf("  Current details:\n");
    printTableHeader("Idx");
    printRow(idx, o);
    printf("  Priority classes: 1 = PRIME, 2 = STANDARD, 3 = ECONOMY\n");
    int newClass = readInt("  New priority class", 1, 3);
    int mins     = readInt("  New deadline (minutes from now)", 5, 180);
    h.update(id, newClass, clockMin + mins);
    h.find(id, o, idx);
    printf("  [OK] Order #%d updated; it now sits at heap index %d.\n", id, idx);
}

static void doCancel(OrderHeap &h) {
    if (h.isEmpty()) {
        printf("  [EMPTY] No pending orders to cancel.\n");
        return;
    }
    int id = readInt("  Order ID to cancel", 1, MAX_ID);
    Order o;
    if (!h.cancel(id, o)) {
        printf("  [NOT FOUND] Order #%d is not pending.\n", id);
        return;
    }
    printf("  [OK] Cancelled order #%d (%s, %s).\n", o.id, o.customer, o.restaurant);
}

static void doShowPending(const OrderHeap &h) {
    if (h.isEmpty()) {
        printf("  [EMPTY] No pending orders.\n");
        return;
    }
    printf("  --- Heap as stored in the array ---\n");
    h.printArray();
    printf("\n  --- Heap as a tree ---\n");
    h.printTree();
}

static void doShowSequence(const OrderHeap &h) {
    if (h.isEmpty()) {
        printf("  [EMPTY] No pending orders.\n");
        return;
    }
    printf("  Order in which the orders WOULD be dispatched (queue unchanged):\n");
    h.printInDispatchOrder();
}

static void doAdvanceClock(const OrderHeap &h, int &clockMin) {
    int mins = readInt("  Advance clock by (minutes)", 1, 240);
    clockMin += mins;
    printf("  [OK] Clock is now t=%d.\n", clockMin);
    // Deadlines are stored as ABSOLUTE times, so the heap order stays valid
    // when the clock moves. Only the overdue report has to be recomputed.
    int late = h.printOverdue(clockMin);
    if (late == 0) printf("  No pending order is overdue.\n");
    else           printf("  %d pending order(s) overdue.\n", late);
}

struct Sample { int id; const char *cust; const char *rest; int cls; int mins; };

static const Sample SAMPLES[] = {
    {1001, "Aarav",  "MTR",              STANDARD, 40},
    {1002, "Diya",   "Truffles",         PRIME,    30},
    {1003, "Kiran",  "Meghana Foods",    ECONOMY,  60},
    {1004, "Meera",  "CTR",              STANDARD, 25},
    {1005, "Rohan",  "Vidyarthi Bhavan", PRIME,    45},
    {1006, "Sneha",  "Empire",           ECONOMY,  20},
    {1007, "Varun",  "Corner House",     STANDARD, 35},
    {1008, "Ananya", "Third Wave",       PRIME,    20},
    {1009, "Karthik","Toit",             STANDARD, 50},
    {1010, "Isha",   "Nagarjuna",        ECONOMY,  90}
};

static void doLoadSamples(OrderHeap &h, int clockMin) {
    int added = 0, skipped = 0;
    int total = (int)(sizeof SAMPLES / sizeof SAMPLES[0]);
    for (int i = 0; i < total; i++) {
        Order o;
        memset(&o, 0, sizeof o);
        o.id = SAMPLES[i].id;
        snprintf(o.customer,   NAME_LEN, "%s", SAMPLES[i].cust);
        snprintf(o.restaurant, NAME_LEN, "%s", SAMPLES[i].rest);
        o.pclass   = SAMPLES[i].cls;
        o.placedAt = clockMin;
        o.due      = clockMin + SAMPLES[i].mins;
        if (h.insert(o) == INS_OK) added++;
        else                       skipped++;
    }
    printf("  [OK] Sample data: %d order(s) added, %d skipped "
           "(duplicate ID or dispatcher full).\n", added, skipped);
}

static void doVerify(const OrderHeap &h) {
    if (h.verify())
        printf("  [PASS] Min-heap property holds and pos[] index is consistent.\n");
    else
        printf("  [FAIL] Heap invariant violated!\n");
}

// ============================================================================
//  MAIN : menu loop
// ============================================================================
static void showMenu() {
    printf("\n  1. Place a new order               (insert)\n");
    printf("  2. Dispatch next order             (extract-min)\n");
    printf("  3. Peek at next order              (peek)\n");
    printf("  4. Find an order by ID             (search via index table)\n");
    printf("  5. Change class / deadline         (update-key)\n");
    printf("  6. Cancel an order                 (delete arbitrary element)\n");
    printf("  7. Show pending orders             (array + tree view)\n");
    printf("  8. Show full dispatch sequence     (non-destructive heap-sort)\n");
    printf("  9. Advance the clock\n");
    printf(" 10. Load sample orders\n");
    printf(" 11. Verify heap property            (self-check)\n");
    printf("  0. Exit\n");
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--echo") == 0) gEcho = true;

    OrderHeap dispatcher;
    int clockMin = 0;

    for (;;) {
        printf("\n==========================================================\n");
        printf("  ORDER DISPATCHER  |  clock t=%d min  |  pending %d/%d\n",
               clockMin, dispatcher.count(), MAX_ORDERS);
        printf("==========================================================");
        showMenu();
        int choice = readInt("Choose an option", 0, 11);
        printf("\n");
        switch (choice) {
            case 1:  doPlaceOrder(dispatcher, clockMin);   break;
            case 2:  doDispatch(dispatcher, clockMin);     break;
            case 3:  doPeek(dispatcher);                   break;
            case 4:  doFind(dispatcher);                   break;
            case 5:  doUpdate(dispatcher, clockMin);       break;
            case 6:  doCancel(dispatcher);                 break;
            case 7:  doShowPending(dispatcher);            break;
            case 8:  doShowSequence(dispatcher);           break;
            case 9:  doAdvanceClock(dispatcher, clockMin); break;
            case 10: doLoadSamples(dispatcher, clockMin);  break;
            case 11: doVerify(dispatcher);                 break;
            case 0:
                printf("  Goodbye! %d order(s) were still pending.\n", dispatcher.count());
                return 0;
        }
    }
}
