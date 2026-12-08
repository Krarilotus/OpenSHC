struct K {
    int a[16];
    int x;
    int hleaf(int i);
    int hrun(int i);
};
inline int K::hleaf(int i) { return a[i] + 1; }   // inline, defined after the class as a header would
int K::hrun(int i) { return hleaf(i) + x; }
