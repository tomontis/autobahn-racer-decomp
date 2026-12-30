// An object of ar.bin that leaves nothing in the program: the original's Rich header counts 49 objects built by Visual
// C++ 6.0 SP4's C++ compiler, ours 48 without this file. Its name and contents are unknown: its code, if it had any,
// was all dropped by /OPT:REF, and it has no data (ar.bin's .data and .rdata are at the original's addresses without
// it). Linked last on the command line (tools/matching/linkbuild.py DATA), it gives the original's Rich header byte for
// byte and the PE header at the original's 0xF8 (LINK's zero padding after the Rich footer follows its object tables);
// placed first it would move the code. analysis/link6_layout.md, "Headers and the Rich header".
