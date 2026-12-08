# serve - A simple http server written in C

**USE AT YOUR OWN RISK**

## REQUIREMENT
- A unix-like system. (In fact it is only tested on Fedora 44, so please check it yourself.)
- A C compiler
- The directory in which this program is run MUST NOT contain files or folders named `c3515iya25l035lo870ashgj721` or `guhagjagugbnngvagahagaaaahg19aiowrt`. (This may be optimized later.)

## USAGE
Using gcc for example,
```bash
gcc -o nob nob.c
./nob
```
Modify [nob.c](./nob.c) to customize the compile command.

## DESCRIPTION
If run in a folder with a regular file index.html, it sends this html file via the port to the connected client; if run in a folder without it, it serves as a simple file explorer.
