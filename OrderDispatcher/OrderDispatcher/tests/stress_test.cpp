// Randomised stress test for the heap in dispatcher.cpp.
// Performs many random insert / extract / update / cancel operations and
// checks the heap invariant after EVERY step, then drains the heap and checks
// that orders come out in non-decreasing (class, deadline, arrival) order.
//
// Build & run:  g++ -std=c++11 -O2 -o stress tests/stress_test.cpp && ./stress
#define main dispatcher_main      // reuse the class without running the menu
#include "../dispatcher.cpp"
#undef main

static bool keyLE(const Order &a, const Order &b) {      // a <= b ?
    if (a.pclass != b.pclass) return a.pclass < b.pclass;
    if (a.due    != b.due)    return a.due    < b.due;
    return a.seq <= b.seq;
}

int main() {
    srand(12345);
    OrderHeap h;
    long ops = 0, failures = 0;
    for (int step = 0; step < 200000; step++) {
        int r = rand() % 4;
        int id = 1 + rand() % 40;                  // small ID range -> many duplicates
        Order o;
        if (r == 0) {                              // insert
            memset(&o, 0, sizeof o);
            o.id = id; o.pclass = 1 + rand() % 3; o.due = rand() % 100;
            snprintf(o.customer, NAME_LEN, "c%d", id);
            snprintf(o.restaurant, NAME_LEN, "r%d", id);
            h.insert(o);
        } else if (r == 1) {                       // extract-min
            h.extractMin(o);
        } else if (r == 2) {                       // update-key
            h.update(id, 1 + rand() % 3, rand() % 100);
        } else {                                   // cancel
            h.cancel(id, o);
        }
        ops++;
        if (!h.verify()) { failures++; printf("INVARIANT BROKEN at step %d\n", step); break; }
    }
    // drain and check global order
    Order prev, cur;
    bool first = true, sorted = true;
    while (h.extractMin(cur)) {
        if (!first && !keyLE(prev, cur)) sorted = false;
        prev = cur; first = false;
    }
    printf("operations run     : %ld\n", ops);
    printf("invariant failures : %ld\n", failures);
    printf("drain order sorted : %s\n", sorted ? "YES" : "NO");
    return (failures == 0 && sorted) ? 0 : 1;
}
