# ASCI ESCAPE BIT TOOL
<img width="634" height="274" alt="image" src="https://github.com/user-attachments/assets/96f7d964-b645-4507-a831-9cdc41a0f878" />


## Install
#### Dependencies
```bash
gcc
make #(optional)
```
#### Installation
```
git clone https://github.com/trocprgm/BitSweeper.git
cd BitSweeper
make 
```
#### Installing without make
```
gcc main.c -o bitsweeper.o
```
#### debug modes
```bash
make debug #the most fun
make log #opens error log
make x #executes after build
```

## Usage
**MEMORY UNSAFE PROGRAM**

If you do weird stuff, the program will do weird stuff. 

```bash
./bitsweeper.o
#executes binary
make x
#recompiles and executes
```

| Controls | |
| --- | --- | 
| hjkl | move | 
| arrow keys | move | 
| hjkl or arrow keys | move |
| 0123456789abcdef | insert bit/hex/dec | 
| & \| ^ > < | select operator mode |
| q | quit program |
