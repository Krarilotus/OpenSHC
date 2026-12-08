struct K {
    int a[16];
    int x;
    int leaf(int i);                         // ordinary member, defined below in this file
    int hleaf(int i) { return a[i] + 1; }    // defined in the class body, as a header would
    int run(int i);
    int hrun(int i);
    int hrun_forced(int i);
};

int K::leaf(int i) { return a[i]; }

int K::run(int i) { return leaf(i) + x; }

int K::hrun(int i) { return hleaf(i) + x; }

#pragma inline_depth(0)
int K::hrun_forced(int i) { return hleaf(i) + x; }
