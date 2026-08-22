# What Why and When

## Computer Program

Is a sequence of instruction in computer to perform certain actions in specified order.

## Programming

The act of writing program is programming

## Running Program

When computer performing some instruction of program, we say it's executing or running the program.

Computer will not begin the program unless it's told to do it.

## Hardware

Program is executed in the hardware, example of software

- CPU
- Memory
- Storage Devices

## Software

Is a program on system to be executed by the hardware.

## Machine Language

Computer CPU can't understand programming language, computer only understand Machine Language.

Example of machine language is `10110000 01100001`

## Assembly Language

Machine language are ideal for CPU, but difficult for human to understand.

Assembly Language is a programming language that can be read more easily than machine language.

Some example of Assembly instruction `mov al, 0x61`

Since CPU doesn't understand assembly language, assembly program must be translated into machine language first.

Translation is done by assembler

## Low Level Language

Machine Language and Assembly Language are considered low level languages. Low level languages usually not portable since it's tied to it's platform.

Writing low level language need detailed knowledge to it's platform itself.

## High Level Language

Example of high level language is C++, Java, Python, etc.

Like assembly, high level language need to be translated to machine language first.

There's two common way to do it, compiling and interpreting.

Compiling is done by compiler, compiler is a program that reads source code of one language and translate it into another language. C++ compiler translate C++ code into machine language.

```
+---------------------+  Compiled by   +------------+  Produces   +------------+
| High-level language | -------------> |  Compiler  | ----------> | Executable |
|    source code      |                |            |             |            |
+---------------------+                +------------+             +------------+


+------------+     Run on      +------------+   Produces   +------------------+
| Executable | --------------> |  Hardware  | -----------> |  Program results |
+------------+                 +------------+              +------------------+
```

Interpreting is done by Intepreter, it's a program that directly executes instruction without compiling it first, intepreter is more flexible than compiler but more slower because the process need to be done everytime the program is run.

```
+--------------------------+
| High-level language code |
+--------------------------+
             |
             | interpreted by
             v
      .-------------.
      | Interpreter |
      '-------------'
             |
             | runs on
             v
      .-------------.
      |  Hardware   |
      '-------------'
             |
             | produces
             v
   +-------------------+
   |  Program results  |
   +-------------------+
```

## The benefits of high level languages

High level languages allow programmers to write program without knowing much about the platform it runs on.

So it can make a cross platform apps.

```
              +--------------------------+
              | High-level language code |
              +--------------------------+
                           |
        +------------------+------------------+
        |                  |                  |
        v                  v                  v
   .---------.       .-----------.       .----------.
   | Compiler|       | Compiler  |       | Compiler |
   |for x86  |       |for PowerPC|       |for MIPS  |
   |hardware |       | hardware  |       | hardware |
   '---------'       '-----------'       '----------'
        |                  |                  |
        v                  v                  v
   +---------+       +-----------+       +----------+
   |   x86   |       |  PowerPC  |       |   MIPS   |
   |exec'able|       | exec'able |       |exec'able |
   +---------+       +-----------+       +----------+
```

High level languages also easier to read, write and learn.

## Source

https://www.learncpp.com/cpp-tutorial/introduction-to-programming-languages/