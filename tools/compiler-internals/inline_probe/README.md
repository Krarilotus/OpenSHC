# Inlining probes

Compile with the bundled toolchain (`MSVC1400-SP1\VC\bin\cl.exe`, with `Common7\IDE` on PATH):

    cl /nologo /c /O2      /FAs /FaO2.asm     probe.cpp     K::run has no call: the plain member is expanded (/Ob2)
    cl /nologo /c /O2 /Ob1 /FAs /FaO2_Ob1.asm probe.cpp     K::run calls K::leaf and keeps `this` in ecx across it;
                                                            K::hrun_forced saves `this` in esi around K::hleaf
    cl /nologo /c /O2 /Ob1 /FAs /Fap2.asm     probe2.cpp    no call left, K::hleaf is still emitted (COMDAT, first);
                                                            K::unused is not
    cl /nologo /c /O2 /Ob1 /FAs /Fap3.asm     probe3.cpp    the same for `inline` defined behind the class

`inline_targets.json` is the input of `../inline_scan.py scan` (function address, absolute range of the field its
body reads, a constant that must stand close by, optionally a second field).
