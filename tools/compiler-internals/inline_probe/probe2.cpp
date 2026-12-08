struct K {
    int a[16];
    int x;
    int hleaf(int i) { return a[i] + 1; }      // class body: every use below gets inlined
    int unused(int i) { return a[i] + 2; }     // class body: never used
    int hrun(int i);
};
int K::hrun(int i) { return hleaf(i) + x; }
