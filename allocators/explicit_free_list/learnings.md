# Learnings

## 1: Alignment Simplifies and Gives Free Metadata Bits

Allows us to encode flags inside size fields. Using bitmasks instead of booleans is simpler and more memory efficient.

## 2: Linkage and symbol visibility actually matter

pragma once lets us not reimport header files even across multiple imports. C and C++ interoperate by going #ifdef \_\_cplusplus, extern C doesn't mangle the function name.

C++ allows for the same name, compiler name mangles foo into something like \_Z3fooi. C doesn't mangle names. So the linker will expect a different function name.

## 3: Static meaning

Static at file scope is internal linkage, like a private variable but for that file only instead of a class.

Inside a function is static storage duration, i.e it's not stack allocated and doesn't die if the function stack dies.

Inside a class, static means it's shared across multiple instances of that class.
