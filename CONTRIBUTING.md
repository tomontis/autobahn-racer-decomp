# Contributing

Corrections are welcome, whether you write code or not. There is no promise of a quick answer.

## What helps

- **Names:** a function, variable or type whose name doesn't fit what it does. Say how you know.
- **Comments and documents:** anything wrong, unclear or missing.
- **Plainer code:** source that gives the same bytes with fewer empty loops, dummy declarations or stand-in types.
- **Build reports:** another edition of the compilers or of the game, or another Linux than Ubuntu.

You don't need to build anything to report a mistake: open an issue with the file, the function's address (`orig 0x...` in the comment above it) and what is wrong.

Bug fixes for the game, new features and ports don't belong here. The source stays as the game shipped, bugs included; a comment that explains a bug is welcome.

## The one rule for code

**Both programs must stay identical.** After a change to `matching/`, run:

```bash
python3 tools/matching/linkbuild.py ar.bin d3d.vd
python3 tools/matching/wholefile.py
python3 tools/matching/unlinked.py
python3 tools/status/build_status.py
```

Each must end with exit code 0, and the second must print `IDENTICAL` twice. [BUILDING.md](BUILDING.md) explains the set-up and has an example of finding, changing and comparing a function.

Even a new name can change the result: the old compiler orders some variables by their names. Build after every rename, and change the name in `matching/symbols.tsv`, `matching/symbols_vd.tsv`
and `matching/targets.tsv` too.

If you can't build because you don't have the compilers or the game, say so in the pull request.

## What must not be added

- files of the game, or anything taken from them, such as images, sounds, models and the DirectX logo;
- compilers, libraries or source code from Microsoft;
- leaked or otherwise confidential source code, or code from another decompilation;
- private data, such as your name in a file path.

## Being honest about certainty

If something is a guess, write that it is one. A plain name based on the address is better than an invented one.

## AI tools

This project was made with an AI model, and contributions made with one are welcome. Say so in the pull request, check the result yourself, and follow the same rules: what counts is
the comparison with the original, not who or what wrote the code.

## Licence

By contributing you agree that your work is published under this project's MIT licence ([LICENSE](LICENSE)).
