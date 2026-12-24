# pkeX specification
## Revision 0.3 (December 2026)
The **p**urple**k**2 **eX**tensions (pkeX, *pee-kex*) system is an interface designed to let the purplek2 kernel load modules and manage their relations between them.

# Goal
The main goal of this interface is to give the necessary information to the kernel to load code, external from the kernel executable, at the kernel-level and to manage eventual dependencies between other modules.
The interface must also consider any calls between two drivers, which is the only way a dependency relation is established. 

In all fairness, this is **NOT** the next big thing. I am not planning for a universal interface to, for example, let the same module file to be loaded by all kernels (see [ADI](https://github.com/project-adi)).

# Components
The main components for this interface are the pkeX module files (pkeXs, *pee-kexes*) and the module manager.

## pkeX files
pkeX files are the data that contain the code that enables software extensions or device drivers.
They are ELF shared objects (`e_type = DYN`) of which kernel (and other modules, if any) function addresses should be calculated. The ELF header and file is preceded by a custom header consisting of pkeX-specific data of variable length.

pkeX file's names should terminate with the extension `pkex` or `pkx`.

## Module manager
The module manager is a kernel-level component that is responsible for choosing the means for loading modules, (eg. bootloader parameters, somewhere on the disk within (a) specific directory path(s)).

It is also responsible for managing any module's dependencies: avoiding unloading a module which other loaded modules are relying on.

The manager is responsible for finding, through the dependency list, which modules should be loaded too to satisfy the dependencies.

### Module load/unload

The manager, after loading the ELF in memory, calls the module entry function, which must be named `enter_module`. This function, ideally, uses known kernel interfaces to, for example, add new devices, add exception handlers, etc.

The module's ELF must have available a function to undo all changes it has applied, eg. unregister handlers, remove devices, etc. through the `exit_module` function.

```c
void enter_module() {
    // loading procedure
}

// internal/public functions

void exit_module() {
    // unloading procedure
}
```

The module manager must garantee that these two functions are available before starting the module loading procedure. If they are not present/found, the manager must not load the module.

# pkeX file format
A pkeX file, excluding the ELF-related header and data, is composed of a fixed-size header a variable length section, split into two tables.

## pkeX header
The header contains the basic information about the module needed by the manager. It is found at the start of the file.

- **Magic**: a signature for the module format. This MUST be equal to the string `PEXT`. If not, this is an invalid file.
- **Version**: Identifies the pkeX specification version compatibility. Higher 8 bits identify the major version, lower 8 for the minor.
- **Name**: This is an offset into the String table (see [String Table](#)) that tells the name of this driver.
- 8 bits of padding.
- **String Table Offset**: Offset into the file for the String table (see [String Table](#string-table) below). Not to be confused with ELF's string table.
- **Dependencies Table Offset**: Offset into the file for the Dependencies table (see [Dependencies Table](#) below).
- **ELF Offset**: Offset into the file for the start of the ELF file to be executed. The interface must use the ELF header to check the target architecture of the module (i.e. rely on the kernel's ELF loader)

![pkeX header fields](res/pkex.header.png)

## String table

The string table is a 16-bit aligned section, at least 16 bits large. It starts and ends with a `NUL` character (`\0`). It contains zero-terminated character sequences. The strings are referenced throughout the header via offsets into this section.

![pkeX string table](res/pkex.strtab.png)

## Dependency Table

This table tells which other modules this one depends on. It's made of 8-bit entries, each giving an offset into the string table for the name of the required module. The table is terminated with an entry of value 0. In the case of dependencies being present, eventual function calls to those modules must be considered on relocation.
There can be no dependencies, in which case the table only contains the null entry.

![pkeX dependency entry](res/pkex.dtab.png)

# pkeX symbols

## Exports

This interface considers the use case of modules calling other modules' public functions.
Not all functions from a module are public.
The function names to be made available to other modules must be added to an ELF section named `.pkexport`.
You can use the `PKXPORT` macro available in `include/pkex.h` as follows:
> code for module `foo.pkx`
```c
int foo(char* bar);
PKXPORT(foo);
```
### `.pkxport` section
This ELF section contains null-terminated strings referring to the functions other modules can use.

## Imports
Exporting symbols implies there will be other modules that should call them. The `extern` declaration of the function must be included.

> code for module `bar.pkex`
```c
extern int foo(char* bar);
PKIMPORT("foo", foo);       // import from module foo function foo(bar)
```

### `.pkimport` section
This ELF section contains null-terminated strings, which tell the name of the module and the name of the function needed to be imported, separated by a comma (from the example above, `foo,foo`).

Through this import, a dependency relation is established. Module `bar` now requires `foo` to be loaded first.
